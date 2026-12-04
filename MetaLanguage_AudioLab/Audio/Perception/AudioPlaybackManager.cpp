#include "AudioPlaybackManager.h"

#include <QAudioDevice>
#include <QFileInfo>
#include <QUrl>

#include <algorithm>

AudioPlaybackManager::AudioPlaybackManager(QObject* parent)
    : QObject(parent)
{
    m_player.setAudioOutput(&m_audioOutput);

    connect(&m_player, &QMediaPlayer::positionChanged,
            this, &AudioPlaybackManager::sgn_positionChanged);
    connect(&m_player, &QMediaPlayer::durationChanged,
            this, &AudioPlaybackManager::sgn_durationChanged);
    connect(&m_player, &QMediaPlayer::seekableChanged,
            this, &AudioPlaybackManager::sgn_seekableChanged);
    connect(&m_player, &QMediaPlayer::playbackStateChanged, this,
            [this](QMediaPlayer::PlaybackState state) {
                emit sgn_playbackStateChanged(state == QMediaPlayer::PlayingState);
            });
    connect(&m_player, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error, const QString& message) {
                emit sgn_errorOccurred(message);
            });
    connect(&m_audioOutput, &QAudioOutput::deviceChanged, this,
            [this] { emit sgn_outputDeviceChanged(currentOutputDeviceName()); });
    connect(&m_mediaDevices, &QMediaDevices::audioOutputsChanged, this,
            [this] { emit sgn_outputDeviceChanged(currentOutputDeviceName()); });
}

bool AudioPlaybackManager::setSource(const QString& fullFilePath)
{
    if (fullFilePath.isEmpty()) {
        m_player.stop();
        m_player.setSource({});
        emit sgn_positionChanged(0);
        emit sgn_durationChanged(0);
        emit sgn_seekableChanged(false);
        return true;
    }

    const QFileInfo file(fullFilePath);
    if (!file.isFile() || file.suffix().compare(QStringLiteral("wav"), Qt::CaseInsensitive) != 0) {
        emit sgn_errorOccurred(QStringLiteral("WAV file does not exist: %1").arg(fullFilePath));
        return false;
    }

    m_player.stop();
    m_player.setSource(QUrl::fromLocalFile(file.absoluteFilePath()));
    emit sgn_positionChanged(0);
    return true;
}

QString AudioPlaybackManager::currentOutputDeviceName() const
{
    QAudioDevice device = m_audioOutput.device();
    if (device.isNull())
        device = QMediaDevices::defaultAudioOutput();
    return device.isNull() ? QStringLiteral("No audio output device") : device.description();
}

void AudioPlaybackManager::play()
{
    if (m_player.source().isEmpty()) {
        emit sgn_errorOccurred(QStringLiteral("No WAV file loaded for playback"));
        return;
    }
    m_player.play();
}

void AudioPlaybackManager::pause()
{
    m_player.pause();
}

void AudioPlaybackManager::stop()
{
    m_player.stop();
}

void AudioPlaybackManager::seek(qint64 positionMs)
{
    if (!m_player.isSeekable()) {
        emit sgn_errorOccurred(QStringLiteral("Current WAV file is not seekable"));
        return;
    }
    const qint64 duration = m_player.duration();
    m_player.setPosition(std::clamp(positionMs, qint64{0}, std::max(qint64{0}, duration)));
}
