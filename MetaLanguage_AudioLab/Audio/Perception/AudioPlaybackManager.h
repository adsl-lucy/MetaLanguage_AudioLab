#pragma once

#include <QAudioOutput>
#include <QMediaDevices>
#include <QMediaPlayer>
#include <QObject>
#include <QString>

class AudioPlaybackManager : public QObject
{
    Q_OBJECT

public:
    explicit AudioPlaybackManager(QObject* parent = nullptr);

    // A successful return means the local WAV source was accepted; loading is asynchronous.
    bool setSource(const QString& fullFilePath);
    QString currentOutputDeviceName() const;

public slots:
    void play();
    void pause();
    void stop();
    void seek(qint64 positionMs);

signals:
    void sgn_positionChanged(qint64 positionMs);
    void sgn_durationChanged(qint64 durationMs);
    void sgn_playbackStateChanged(bool playing);
    void sgn_seekableChanged(bool seekable);
    void sgn_outputDeviceChanged(const QString& deviceName);
    void sgn_errorOccurred(const QString& message);

private:
    QAudioOutput m_audioOutput;
    QMediaPlayer m_player;
    QMediaDevices m_mediaDevices;
};
