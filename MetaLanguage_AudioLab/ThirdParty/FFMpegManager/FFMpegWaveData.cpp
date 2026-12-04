#include "FFMpegManager.h"

#include <QFileInfo>
#include <QThread>

#include <algorithm>
#include <cstdint>
#include <limits>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
}

namespace {
QString waveError(int code)
{
    char text[AV_ERROR_MAX_STRING_SIZE] = {};
    av_strerror(code, text, sizeof(text));
    return QString::fromUtf8(text);
}
}

bool FFMpegManager::loadWavFile(const QString& fullFilePath, ST_WavRawData& rawData, QString& error)
{
    error.clear();
    rawData.LeftChannel.clear();
    rawData.RightChannel.clear();
    AVFormatContext* input = nullptr;
    AVCodecContext* decoder = nullptr;
    AVPacket* packet = nullptr;
    AVFrame* frame = nullptr;

    const bool success = [&]() -> bool {
        int rc = avformat_open_input(&input, fullFilePath.toUtf8().constData(), nullptr, nullptr);
        if (rc < 0) { error = waveError(rc); return false; }
        rc = avformat_find_stream_info(input, nullptr);
        if (rc < 0) { error = waveError(rc); return false; }
        const int index = av_find_best_stream(input, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
        if (index < 0) { error = QStringLiteral("No audio stream found"); return false; }
        const AVStream* stream = input->streams[index];
        if (!input->iformat || QString::fromUtf8(input->iformat->name) != QStringLiteral("wav") ||
            stream->codecpar->codec_id != AV_CODEC_ID_PCM_S16LE) {
            error = QStringLiteral("Expected a 16-bit PCM WAV file");
            return false;
        }
        const int channels = stream->codecpar->ch_layout.nb_channels;
        if (channels < 1 || channels > 2) {
            error = QStringLiteral("Only mono and stereo WAV files are supported");
            return false;
        }
        const QFileInfo fileInfo(fullFilePath);
        rawData.fileTag.fileName = fileInfo.fileName();
        rawData.fileTag.filePath = fileInfo.absolutePath();
        rawData.fileTag.fileType = EN_AudioFileType::wav;
        rawData.fileTag.CodecName = QStringLiteral("pcm_s16le");
        rawData.fileTag.ChannelNum = channels;
        rawData.fileTag.sampleRate = stream->codecpar->sample_rate;
        rawData.fileTag.BitBerSample = 16;
        const AVCodec* codec = avcodec_find_decoder(AV_CODEC_ID_PCM_S16LE);
        if (!codec) { error = QStringLiteral("PCM16 decoder is unavailable"); return false; }
        decoder = avcodec_alloc_context3(codec);
        if (!decoder) { error = QStringLiteral("Out of memory"); return false; }
        rc = avcodec_parameters_to_context(decoder, stream->codecpar);
        if (rc < 0) { error = waveError(rc); return false; }
        rc = avcodec_open2(decoder, codec, nullptr);
        if (rc < 0) { error = waveError(rc); return false; }
        packet = av_packet_alloc();
        frame = av_frame_alloc();
        if (!packet || !frame) { error = QStringLiteral("Out of memory"); return false; }

        auto readFrames = [&]() -> bool {
            for (;;) {
                const int status = avcodec_receive_frame(decoder, frame);
                if (status == AVERROR(EAGAIN) || status == AVERROR_EOF) return true;
                if (status < 0) { error = waveError(status); return false; }
                if (frame->format != AV_SAMPLE_FMT_S16 || frame->ch_layout.nb_channels != channels) {
                    error = QStringLiteral("Unexpected decoded sample format");
                    av_frame_unref(frame);
                    return false;
                }
                const auto* samples = reinterpret_cast<const int16_t*>(frame->data[0]);
                for (int i = 0; i < frame->nb_samples; ++i) {
                    rawData.LeftChannel.append(samples[i * channels]);
                    if (channels == 2) rawData.RightChannel.append(samples[i * channels + 1]);
                }
                av_frame_unref(frame);
            }
        };

        const int64_t total = input->pb ? avio_size(input->pb) : -1;
        int lastPercent = -1;
        while ((rc = av_read_frame(input, packet)) >= 0) {
            if (packet->stream_index == index) {
                rc = avcodec_send_packet(decoder, packet);
                if (rc >= 0 && !readFrames()) rc = AVERROR_INVALIDDATA;
            }
            av_packet_unref(packet);
            if (rc < 0) {
                if (error.isEmpty()) error = waveError(rc);
                return false;
            }
            if (total > 0 && input->pb) {
                const int64_t current = std::clamp<int64_t>(avio_tell(input->pb), 0, total);
                const int percent = static_cast<int>(current * 100 / total);
                if (percent > lastPercent) {
                    const int maximum = std::numeric_limits<int>::max();
                    emit sgn_loadRawDataState(static_cast<int>(std::min<int64_t>(current, maximum)),
                                              static_cast<int>(std::min<int64_t>(total, maximum)), false, {});
                    lastPercent = percent;
                }
            }
        }
        if (rc != AVERROR_EOF) { error = waveError(rc); return false; }
        rc = avcodec_send_packet(decoder, nullptr);
        if (rc < 0 || !readFrames()) {
            if (error.isEmpty()) error = waveError(rc);
            return false;
        }
        if (rawData.LeftChannel.isEmpty()) {
            error = QStringLiteral("WAV contains no audio samples");
            return false;
        }
        emit sgn_loadRawDataState(100, 100, false, {});
        return true;
    }();

    av_frame_free(&frame);
    av_packet_free(&packet);
    avcodec_free_context(&decoder);
    avformat_close_input(&input);
    if (!success) {
        rawData.LeftChannel.clear();
        rawData.RightChannel.clear();
        emit sgn_loadRawDataState(0, 0, true, error);
    }
    return success;
}

bool FFMpegManager::pcm16ToDouble(const ST_WavRawData& rawData,
                                  const ST_AudioFileTag& fileTag,
                                  ST_WavDoubleData& doubleData, QString& error)
{
    error.clear();
    const auto isPcm16 = [](const QVector<int>& samples) {
        return std::all_of(samples.cbegin(), samples.cend(), [](int value) {
            return value >= -32768 && value <= 32767;
        });
    };
    if (fileTag.sampleRate <= 0 || rawData.LeftChannel.isEmpty() ||
        rawData.fileTag.sampleRate != fileTag.sampleRate ||
        rawData.fileTag.ChannelNum != fileTag.ChannelNum ||
        (fileTag.ChannelNum == 2 && rawData.RightChannel.size() != rawData.LeftChannel.size()) ||
        (fileTag.ChannelNum == 1 && !rawData.RightChannel.isEmpty()) ||
        fileTag.ChannelNum < 1 || fileTag.ChannelNum > 2 ||
        !isPcm16(rawData.LeftChannel) || !isPcm16(rawData.RightChannel)) {
        error = QStringLiteral("Invalid PCM16 samples or sample rate");
        emit sgn_pcmTransferDataState(true, 0, true, error);
        return false;
    }
    doubleData.fileTag = fileTag;
    doubleData.LeftChannel.clear();
    doubleData.RightChannel.clear();
    doubleData.LeftChannel.reserve(rawData.LeftChannel.size());
    doubleData.RightChannel.reserve(rawData.RightChannel.size());

    auto convert = [this, &fileTag](const QVector<int>& source,
                                    QVector<ST_AudioPoint>& target, bool isLeft) {
        int lastPercent = -1;
        for (qsizetype i = 0; i < source.size(); ++i) {
            const int sample = source.at(i);
            ST_AudioPoint point;
            point.pTime = static_cast<double>(i) / fileTag.sampleRate;
            point.pVal = sample >= 0 ? static_cast<double>(sample) / 32767.0
                                     : static_cast<double>(sample) / 32768.0;
            target.append(point);
            const int percent = static_cast<int>((i + 1) * 100 / source.size());
            if (percent > lastPercent) {
                emit sgn_pcmTransferDataState(isLeft, percent, false, {});
                lastPercent = percent;
            }
        }
    };
    convert(rawData.LeftChannel, doubleData.LeftChannel, true);
    if (fileTag.ChannelNum == 2)
        convert(rawData.RightChannel, doubleData.RightChannel, false);
    return true;
}

bool FFMpegManager::loadWavAsDoubleAsync(const QString& fullFilePath, const ST_AudioFileTag& fileTag)
{
    if (m_loadRunning.exchange(true)) return false;
    QThread* worker = QThread::create([this, fullFilePath, fileTag] {
        ST_WavRawData rawData;
        rawData.fileTag = fileTag;
        ST_WavDoubleData doubleData;
        QString error;
        bool success = loadWavFile(fullFilePath, rawData, error);
        if (success) success = pcm16ToDouble(rawData, fileTag, doubleData, error);
        m_loadRunning = false;
        emit sgn_wavDataReady(doubleData, success, error);
    });
    QObject::connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    worker->start();
    return true;
}
