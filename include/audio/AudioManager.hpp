#pragma once
#include "core/Settings.hpp"
#include <SFML/Audio.hpp>

class AudioManager {
public:
  AudioManager();

  void loadLoadingAssets();
  void loadAssets();

  void applySettings(const GameSettings &settings, bool isPlayerDying);
  void applyMusicVolume(float musicScale, GameEpisode episode, bool menuActive,
                        bool winActive = false);
  void muteEpisodeMusic();
  void stopEpisodeMusic();
  void resumeEpisodeMusic(GameEpisode episode, float musicScale);
  void ensureEpisodeMusicPlaying(GameEpisode episode, float musicScale);
  void fadeOutEpisodeMusic(float dtSeconds, float speed = 100.0f);
  void crossfadeBossToVictory(float dtSeconds, float musicScale);

  void updateMenuMusic(bool shouldPlay, float musicScale);
  void fadeOutMenuMusic(float dtSeconds);
  void stopMenuMusic();

  void pauseStoryTypewriter();
  void stopStoryTypewriter();
  void playStoryTypewriterIfStopped();

  void pauseDeathAudio();
  void resumeDeathAudio();
  void stopCookieSound();

  // Direct access for playback calls
  sf::Sound &cookieSound() { return m_cookieSound; }
  sf::Sound &menuButtonSound() { return m_menuButtonSound; }
  sf::Sound &menuSwitchSound() { return m_menuSwitchSound; }
  sf::Sound &transitionSound() { return m_transitionSound; }
  sf::Sound &winSound() { return m_winSound; }
  sf::Sound &deathSound() { return m_deathSound; }
  sf::Sound &deathFizzSound() { return m_deathFizzSound; }
  sf::Sound &deathGrabSound() { return m_deathGrabSound; }
  sf::Sound &healSound() { return m_healSound; }
  sf::Sound &heartSpawnSound() { return m_heartSpawnSound; }
  sf::Sound &gameLoadingSound() { return m_gameLoadingSound; }
  sf::Sound &gameStartSound() { return m_gameStartSound; }
  sf::Sound &winMusic() { return m_winMusic; }
  const sf::SoundBuffer &deathFizzBuffer() const {
    return m_deathFizzSoundBuffer;
  }

  // Sound tester helpers for DebugPanel
  size_t getTestSoundCount() const;
  const char *getTestSoundName(size_t index) const;
  void playTestSound(size_t index);

private:
  sf::SoundBuffer m_menuMusicBuffer;
  sf::Sound m_menuMusic;
  sf::SoundBuffer m_episode1MusicBuffer;
  sf::Sound m_episode1Music;
  sf::SoundBuffer m_episode2MusicBuffer;
  sf::Sound m_episode2Music;
  sf::SoundBuffer m_episode3MusicBuffer;
  sf::Sound m_episode3Music;
  sf::SoundBuffer m_winMusicBuffer;
  sf::Sound m_winMusic;

  sf::SoundBuffer m_enemyCookieBuffer;
  sf::Sound m_cookieSound;
  sf::SoundBuffer m_menuButtonSoundBuffer;
  sf::Sound m_menuButtonSound;
  sf::SoundBuffer m_menuSwitchSoundBuffer;
  sf::Sound m_menuSwitchSound;
  sf::SoundBuffer m_transitionSoundBuffer;
  sf::Sound m_transitionSound;
  sf::SoundBuffer m_winSoundBuffer;
  sf::Sound m_winSound;
  sf::SoundBuffer m_deathSoundBuffer;
  sf::Sound m_deathSound;
  sf::SoundBuffer m_deathFizzSoundBuffer;
  sf::Sound m_deathFizzSound;
  sf::SoundBuffer m_deathGrabSoundBuffer;
  sf::Sound m_deathGrabSound;
  sf::SoundBuffer m_healSoundBuffer;
  sf::Sound m_healSound;
  sf::SoundBuffer m_heartSpawnSoundBuffer;
  sf::Sound m_heartSpawnSound;
  sf::SoundBuffer m_gameLoadingSoundBuffer;
  sf::Sound m_gameLoadingSound;
  sf::SoundBuffer m_gameStartSoundBuffer;
  sf::Sound m_gameStartSound;
  sf::SoundBuffer m_typewriterSoundBuffer;
  sf::Sound m_typewriterSound;
};
