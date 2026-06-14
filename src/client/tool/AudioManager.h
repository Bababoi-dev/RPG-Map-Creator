#pragma once
#include <QObject>
#include <QMediaPlayer>
#include <QAudioOutput>

// Gère la musique de fond en boucle
class AudioManager : public QObject {
    Q_OBJECT
    // Propriété lisible depuis QML : true si la musique joue
    Q_PROPERTY(bool playing READ isPlaying NOTIFY playingChanged)

public:
    explicit AudioManager(QObject* parent = nullptr);
    bool isPlaying() const;

public slots:
    void startMusic();
    void stopMusic();
    void toggleMusic(); // Appelé par le bouton QML

signals:
    void playingChanged();

private:
    QMediaPlayer*  m_player;
    QAudioOutput*  m_audioOutput;
    bool           m_playing = false;
};