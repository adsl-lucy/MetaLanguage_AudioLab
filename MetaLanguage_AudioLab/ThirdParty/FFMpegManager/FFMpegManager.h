#pragma once
#include <QObject>
#include <atomic>

#include "Audio/protocol/protocol_audio.h"


class FFMpegManager : public QObject
{
	Q_OBJECT
public:
	static FFMpegManager* instance();

protected:
	FFMpegManager();
	static FFMpegManager* m_instance;

public:
	ST_AudioFileTag readAudioMetadata(const QString& filePath,bool& loadState);
	bool transferIntoWavFormat(const ST_AudioFileTag& fileTag, const QString& targetPath, const QString& resultFile);
	bool loadWavFile(const QString& fullFilePath, ST_WavRawData& rawData, QString& error);
	bool pcm16ToDouble(const ST_WavRawData& rawData, const ST_AudioFileTag& fileTag,
		ST_WavDoubleData& doubleData, QString& error);
	bool loadWavAsDoubleAsync(const QString& fullFilePath, const ST_AudioFileTag& fileTag);

signals:
	void sgn_transferDataState(bool isLeftCh, int percentage, bool error, QString errStr);
	void sgn_transferFinished(bool success, QString resultFile);
	void sgn_loadRawDataState(int currentByte, int totalByte, bool error, QString errStr);
	void sgn_pcmTransferDataState(bool isLeftCh, int percentage, bool error, QString errStr);
	void sgn_wavDataReady(ST_WavDoubleData data, bool success, QString errStr);

private:
	std::atomic_bool m_transferRunning{false};
	std::atomic_bool m_loadRunning{false};
};

