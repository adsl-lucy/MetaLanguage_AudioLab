#include "FFMpegManager.h"
#pragma execution_character_set("utf-8")

#include <QByteArray>
#include <QFileInfo>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
}

FFMpegManager* FFMpegManager::m_instance = nullptr;

FFMpegManager* FFMpegManager::instance()
{
	if (m_instance == nullptr)
	{
		m_instance = new FFMpegManager();
	}
	return m_instance;
}

FFMpegManager::FFMpegManager() :QObject(nullptr)
{

}

namespace {
    QString ffmpegError(int code)
    {
        char buffer[AV_ERROR_MAX_STRING_SIZE] = {};
        av_strerror(code, buffer, sizeof(buffer));
        return QString::fromUtf8(buffer);
    }
}

ST_AudioFileTag FFMpegManager::readAudioMetadata(const QString& filePath, bool& loadState)
{
    ST_AudioFileTag result;
    AVFormatContext* context = nullptr;
    const QByteArray utf8Path = filePath.toUtf8();

    int status = avformat_open_input(&context, utf8Path.constData(), nullptr, nullptr);
    if (status < 0) {
        result.Error = ffmpegError(status);
        loadState = false;
        return result;
    }

    status = avformat_find_stream_info(context, nullptr);
    if (status < 0) {
        result.Error = ffmpegError(status);
        avformat_close_input(&context);
        loadState = false;
        return result;
    }

    const int streamIndex = av_find_best_stream(context, AVMEDIA_TYPE_AUDIO, -1, -1, nullptr, 0);
    if (streamIndex < 0) {
        result.Error = QStringLiteral("No audio stream found");
        avformat_close_input(&context);
        loadState = false;
        return result;
    }

    const QFileInfo fileInfo(filePath);
	result.fileName = fileInfo.fileName();
    result.filePath = fileInfo.absolutePath();

    const AVStream* stream = context->streams[streamIndex];
    const AVCodecParameters* parameters = stream->codecpar;

    if (context->iformat && context->iformat->name)
    {
		QString formatName = QString::fromUtf8(context->iformat->name);
        result.fileType = AudioProtocol::AudioFileSuffixToType(formatName);
    }
        
    result.CodecName = QString::fromUtf8(avcodec_get_name(parameters->codec_id));
    result.sampleRate = parameters->sample_rate;
    result.ChannelNum = parameters->ch_layout.nb_channels;

    if (parameters->bit_rate > 0)
    {
        result.BitRate = parameters->bit_rate;
    }
    else
    {
        result.BitRate = context->bit_rate;
    }

    if (context->duration != AV_NOPTS_VALUE && context->duration >= 0)
    {
        int msec = av_rescale(context->duration, 1000, AV_TIME_BASE);
		result.Duration = QTime::fromMSecsSinceStartOfDay(msec);
		//QString durationStr = result.Duration.toString("hh:mm:ss.zzz");
        //qDebug() << "Audio Duration:" << durationStr;
    }

    if (parameters->bits_per_raw_sample > 0)
    {
		result.BitBerSample = parameters->bits_per_raw_sample;

    }
    else
    {
		result.BitBerSample = av_get_bits_per_sample(parameters->codec_id);
    }

    avformat_close_input(&context);
    loadState = true;
    return result;
}