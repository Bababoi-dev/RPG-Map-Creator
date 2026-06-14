#include "AudioManager.h"
#include <QUrl>

AudioManager::AudioManager(QObject* parent)
    : QObject(parent)
{
    m_player      = new QMediaPlayer(this);
    m_audioOutput = new QAudioOutput(this);

    // Relie la sortie audio au player
    m_player->setAudioOutput(m_audioOutput);

    // Volume à 50%
    m_audioOutput->setVolume(0.5f);

    // Chemin vers le mp3 dans les ressources Qt
    m_player->setSource(QUrl("qrc:/sounds/canvas.mp3"));

    // Boucle infinie
    m_player->setLoops(QMediaPlayer::Infinite);
}

bool AudioManager::isPlaying() const { return m_playing; }

void AudioManager::startMusic() {
    m_player->play();
    m_playing = true;
    emit playingChanged();
}

void AudioManager::stopMusic() {
    m_player->stop();
    m_playing = false;
    emit playingChanged();
}

void AudioManager::toggleMusic() {
    if (m_playing) stopMusic();
    else           startMusic();
}