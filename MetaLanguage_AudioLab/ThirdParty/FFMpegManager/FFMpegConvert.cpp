#include "FFMpegManager.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QThread>

#include <algorithm>
#include <cstring>
#include <functional>
#include <vector>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <libswresample/swresample.h>
}

namespace {
QString errorText(int code)
{
    char text[AV_ERROR_MAX_STRING_SIZE] = {};
    av_strerror(code, text, sizeof(text));
    return QString::fromUtf8(text);
}

QString convertToWav(const QString& inputPath, const QString& outputPath,
                     const std::function<void(int)>& progress)
{
    AVFormatContext* input = nullptr;
    AVFormatContext* output = nullptr;
    AVCodecContext* decoder = nullptr;
    SwrContext* resampler = nullptr;
    AVPacket* packet = nullptr;
    AVPacket* wavPacket = nullptr;
    AVFrame* frame = nullptr;

    const QString failure = [&]() -> QString {
        int rc = avformat_open_input(&input, inputPath.toUtf8().constData(), nullptr, nullptr);
        if (rc < 0) return QStringLiteral("Open input: ") + errorText(rc);
        rc = avformat_find_stream_info(input, nullptr);
        if (rc < 0) return QStringLiteral("Read streams: ") + errorText(rc);

        const int audioIndex = av_find_best_stream(input, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
        if (audioIndex < 0) return QStringLiteral("No audio stream found");
        const AVStream* audio = input->streams[audioIndex];
        const AVCodec* codec = avcodec_find_decoder(audio->codecpar->codec_id);
        if (!codec) return QStringLiteral("Audio decoder not available");

        decoder = avcodec_alloc_context3(codec);
        if (!decoder) return QStringLiteral("Allocate decoder: out of memory");
        rc = avcodec_parameters_to_context(decoder, audio->codecpar);
        if (rc < 0) return QStringLiteral("Configure decoder: ") + errorText(rc);
        rc = avcodec_open2(decoder, codec, nullptr);
        if (rc < 0) return QStringLiteral("Open decoder: ") + errorText(rc);
        if (decoder->sample_rate <= 0 || decoder->ch_layout.nb_channels <= 0)
            return QStringLiteral("Invalid audio sample rate or channel count");
        if (decoder->ch_layout.order == AV_CHANNEL_ORDER_UNSPEC)
            av_channel_layout_default(&decoder->ch_layout, decoder->ch_layout.nb_channels);

        rc = avformat_alloc_output_context2(&output, nullptr, "wav", outputPath.toUtf8().constData());
        if (rc < 0 || !output) return QStringLiteral("Create WAV output: ") + errorText(rc);
        AVStream* wav = avformat_new_stream(output, nullptr);
        if (!wav) return QStringLiteral("Create WAV stream: out of memory");
        wav->time_base = AVRational{1, decoder->sample_rate};
        wav->codecpar->codec_type = AVMEDIA_TYPE_AUDIO;
        wav->codecpar->codec_id = AV_CODEC_ID_PCM_S16LE;
        wav->codecpar->format = AV_SAMPLE_FMT_S16;
        wav->codecpar->sample_rate = decoder->sample_rate;
        wav->codecpar->bits_per_coded_sample = 16;
        wav->codecpar->bits_per_raw_sample = 16;
        rc = av_channel_layout_copy(&wav->codecpar->ch_layout, &decoder->ch_layout);
        if (rc < 0) return QStringLiteral("Set WAV channels: ") + errorText(rc);
        wav->codecpar->bit_rate = static_cast<int64_t>(decoder->sample_rate) *
                                  decoder->ch_layout.nb_channels * 16;

        rc = swr_alloc_set_opts2(&resampler, &decoder->ch_layout, AV_SAMPLE_FMT_S16,
                                 decoder->sample_rate, &decoder->ch_layout,
                                 decoder->sample_fmt, decoder->sample_rate, 0, nullptr);
        if (rc < 0) return QStringLiteral("Create sample converter: ") + errorText(rc);
        rc = swr_init(resampler);
        if (rc < 0) return QStringLiteral("Initialize sample converter: ") + errorText(rc);

        rc = avio_open(&output->pb, outputPath.toUtf8().constData(), AVIO_FLAG_WRITE);
        if (rc < 0) return QStringLiteral("Open WAV file: ") + errorText(rc);
        rc = avformat_write_header(output, nullptr);
        if (rc < 0) return QStringLiteral("Write WAV header: ") + errorText(rc);

        packet = av_packet_alloc();
        wavPacket = av_packet_alloc();
        frame = av_frame_alloc();
        if (!packet || !wavPacket || !frame)
            return QStringLiteral("Allocate audio buffers: out of memory");

        int64_t samplePosition = 0;
        int lastProgress = -1;
        auto writeSamples = [&](const uint8_t* bytes, int count) -> int {
            if (count <= 0) return 0;
            const int size = av_samples_get_buffer_size(nullptr, decoder->ch_layout.nb_channels,
                                                        count, AV_SAMPLE_FMT_S16, 1);
            if (size < 0) return size;
            int status = av_new_packet(wavPacket, size);
            if (status < 0) return status;
            std::memcpy(wavPacket->data, bytes, size);
            wavPacket->stream_index = wav->index;
            wavPacket->pts = samplePosition;
            wavPacket->dts = samplePosition;
            wavPacket->duration = count;
            samplePosition += count;
            status = av_interleaved_write_frame(output, wavPacket);
            av_packet_unref(wavPacket);
            return status;
        };
        auto drainDecoder = [&]() -> int {
            for (;;) {
                int status = avcodec_receive_frame(decoder, frame);
                if (status == AVERROR(EAGAIN) || status == AVERROR_EOF) return 0;
                if (status < 0) return status;
                const int capacity = swr_get_out_samples(resampler, frame->nb_samples);
                if (capacity < 0) { av_frame_unref(frame); return capacity; }
                const int size = av_samples_get_buffer_size(nullptr, decoder->ch_layout.nb_channels,
                                                            capacity, AV_SAMPLE_FMT_S16, 1);
                if (size < 0) { av_frame_unref(frame); return size; }
                std::vector<uint8_t> buffer(size);
                uint8_t* planes[] = {buffer.data()};
                const int count = swr_convert(resampler, planes, capacity,
                                               const_cast<const uint8_t**>(frame->extended_data),
                                               frame->nb_samples);
                av_frame_unref(frame);
                if (count < 0) return count;
                status = writeSamples(buffer.data(), count);
                if (status < 0) return status;
            }
        };

        while ((rc = av_read_frame(input, packet)) >= 0) {
            if (packet->stream_index == audioIndex) {
                const int64_t timestamp = packet->pts != AV_NOPTS_VALUE ? packet->pts : packet->dts;
                if (timestamp != AV_NOPTS_VALUE && input->duration > 0) {
                    const int64_t elapsed = av_rescale_q(timestamp, audio->time_base,
                                                          AVRational{1, AV_TIME_BASE});
                    const int percent = std::clamp(static_cast<int>(elapsed * 100 / input->duration), 0, 99);
                    if (percent > lastProgress) { progress(percent); lastProgress = percent; }
                }
                rc = avcodec_send_packet(decoder, packet);
                if (rc >= 0) rc = drainDecoder();
            }
            av_packet_unref(packet);
            if (rc < 0) return QStringLiteral("Decode or write audio: ") + errorText(rc);
        }
        if (rc != AVERROR_EOF) return QStringLiteral("Read input: ") + errorText(rc);
        rc = avcodec_send_packet(decoder, nullptr);
        if (rc < 0) return QStringLiteral("Flush decoder: ") + errorText(rc);
        rc = drainDecoder();
        if (rc < 0) return QStringLiteral("Flush audio: ") + errorText(rc);

        for (;;) {
            const int capacity = swr_get_out_samples(resampler, 0);
            if (capacity <= 0) break;
            const int size = av_samples_get_buffer_size(nullptr, decoder->ch_layout.nb_channels,
                                                        capacity, AV_SAMPLE_FMT_S16, 1);
            if (size < 0) return QStringLiteral("Flush sample converter: ") + errorText(size);
            std::vector<uint8_t> buffer(size);
            uint8_t* planes[] = {buffer.data()};
            const int count = swr_convert(resampler, planes, capacity, nullptr, 0);
            if (count < 0) return QStringLiteral("Flush sample converter: ") + errorText(count);
            if (count == 0) break;
            rc = writeSamples(buffer.data(), count);
            if (rc < 0) return QStringLiteral("Write final samples: ") + errorText(rc);
        }
        rc = av_write_trailer(output);
        if (rc < 0) return QStringLiteral("Finalize WAV: ") + errorText(rc);
        return {};
    }();

    av_frame_free(&frame);
    av_packet_free(&wavPacket);
    av_packet_free(&packet);
    swr_free(&resampler);
    avcodec_free_context(&decoder);
    avformat_close_input(&input);
    if (output) {
        if (output->pb) avio_closep(&output->pb);
        avformat_free_context(output);
    }
    return failure;
}
}

bool FFMpegManager::transferIntoWavFormat(const ST_AudioFileTag& fileTag,
                                          const QString& targetPath, const QString& resultFile)
{
    if (m_transferRunning.exchange(true)) return false;
    const QString inputPath = QDir(fileTag.filePath).filePath(fileTag.fileName);
    if (!QFileInfo::exists(inputPath) || !QDir(targetPath).exists() ||
        QFileInfo(resultFile).absolutePath() != QDir(targetPath).absolutePath() ||
        QFileInfo(inputPath).absoluteFilePath() == QFileInfo(resultFile).absoluteFilePath()) {
        m_transferRunning = false;
        emit sgn_transferDataState(false, 0, true, QStringLiteral("Invalid input or output path"));
        return false;
    }

    QThread* worker = QThread::create([this, inputPath, resultFile] {
        const QString temporaryFile = resultFile + QStringLiteral(".part");
        QFile::remove(temporaryFile);
        emit sgn_transferDataState(false, 0, false, {});
        QString error = convertToWav(inputPath, temporaryFile, [this](int percent) {
            emit sgn_transferDataState(false, percent, false, {});
        });
        if (error.isEmpty()) {
            if (QFile::exists(resultFile) && !QFile::remove(resultFile))
                error = QStringLiteral("Cannot replace existing WAV file");
            else if (!QFile::rename(temporaryFile, resultFile))
                error = QStringLiteral("Cannot move completed WAV file into place");
        }
        if (!error.isEmpty()) {
            QFile::remove(temporaryFile);
            emit sgn_transferDataState(false, 0, true, error);
        } else {
            emit sgn_transferDataState(false, 100, false, {});
        }
        m_transferRunning = false;
        emit sgn_transferFinished(error.isEmpty(), resultFile);
    });
    QObject::connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    worker->start();
    return true;
}
