#include "audio/AudioManager.hpp"
#include "core/Logger.hpp"
#include <algorithm>

AudioManager::AudioManager()
    : m_menuMusic(m_menuMusicBuffer), m_episode1Music(m_episode1MusicBuffer),
      m_episode2Music(m_episode2MusicBuffer),
      m_episode3Music(m_episode3MusicBuffer), m_winMusic(m_winMusicBuffer),
      m_cookieSound(m_enemyCookieBuffer),
      m_menuButtonSound(m_menuButtonSoundBuffer),
      m_menuSwitchSound(m_menuSwitchSoundBuffer),
      m_transitionSound(m_transitionSoundBuffer), m_winSound(m_winSoundBuffer),
      m_deathSound(m_deathSoundBuffer),
      m_deathFizzSound(m_deathFizzSoundBuffer),
      m_deathGrabSound(m_deathGrabSoundBuffer),
      m_healSound(m_healSoundBuffer),
      m_heartSpawnSound(m_heartSpawnSoundBuffer),
      m_gameLoadingSound(m_gameLoadingSoundBuffer),
      m_gameStartSound(m_gameStartSoundBuffer),
      m_typewriterSound(m_typewriterSoundBuffer) {
  m_menuMusic.setLooping(true);
  m_episode1Music.setLooping(true);
  m_episode2Music.setLooping(true);
  m_episode3Music.setLooping(true);
  m_typewriterSound.setLooping(true);
  m_typewriterSound.setPitch(2.50f);
}

void AudioManager::loadLoadingAssets() {
  if (!m_gameLoadingSoundBuffer.loadFromFile(
          "assets/audio/sfx/ui_loading_screen.ogg"))
    Logger::error("ui_loading_screen.ogg load error!");
  if (!m_gameStartSoundBuffer.loadFromFile("assets/audio/sfx/ui_game_start.ogg"))
    Logger::error("ui_game_start.ogg load error!");
}

void AudioManager::loadAssets() {
  // Music
  if (!m_menuMusicBuffer.loadFromFile("assets/audio/music/music_menu.ogg"))
    Logger::error("music_menu.ogg load error!");
  if (!m_episode1MusicBuffer.loadFromFile(
          "assets/audio/music/music_episode_1.ogg"))
    Logger::error("music_episode_1.ogg load error!");
  if (!m_episode2MusicBuffer.loadFromFile(
          "assets/audio/music/music_episode_2.ogg"))
    Logger::error("music_episode_2.ogg load error!");
  if (!m_episode3MusicBuffer.loadFromFile("assets/audio/music/music_boss.ogg"))
    Logger::error("music_boss.ogg load error!");
  if (!m_winMusicBuffer.loadFromFile("assets/audio/music/music_victory.ogg"))
    Logger::error("music_victory.ogg load error!");

  // SFX
  if (!m_transitionSoundBuffer.loadFromFile(
          "assets/audio/sfx/ui_episode_transition.ogg"))
    Logger::error("ui_episode_transition.ogg load error!");
  if (!m_deathFizzSoundBuffer.loadFromFile(
          "assets/audio/sfx/player_death_ep1_fizz.ogg"))
    Logger::error("player_death_ep1_fizz.ogg load error!");
  if (!m_enemyCookieBuffer.loadFromFile(
          "assets/audio/sfx/enemy_box_particle.ogg"))
    Logger::error("enemy_box_particle.ogg load error!");
  if (!m_typewriterSoundBuffer.loadFromFile(
          "assets/audio/sfx/ui_typewriter_loop.ogg"))
    Logger::error("ui_typewriter_loop.ogg load error!");
  if (!m_menuButtonSoundBuffer.loadFromFile(
          "assets/audio/sfx/ui_button_select.ogg"))
    Logger::error("ui_button_select.ogg load error!");
  if (!m_menuSwitchSoundBuffer.loadFromFile(
          "assets/audio/sfx/ui_button_switch.ogg"))
    Logger::error("ui_button_switch.ogg load error!");
  if (!m_winSoundBuffer.loadFromFile("assets/audio/sfx/ui_victory.ogg"))
    Logger::error("ui_victory.ogg load error!");
  if (!m_deathSoundBuffer.loadFromFile(
          "assets/audio/sfx/player_death_ep1_fall.ogg"))
    Logger::error("player_death_ep1_fall.ogg load error!");
  if (!m_deathGrabSoundBuffer.loadFromFile(
          "assets/audio/sfx/player_death_ep2_grab.ogg"))
    Logger::error("player_death_ep2_grab.ogg load error!");
  if (!m_healSoundBuffer.loadFromFile("assets/audio/sfx/pickup_heal.ogg"))
    Logger::error("pickup_heal.ogg load error!");
  if (!m_heartSpawnSoundBuffer.loadFromFile(
          "assets/audio/sfx/pickup_heart_spawn.ogg"))
    Logger::error("pickup_heart_spawn.ogg load error!");
}

void AudioManager::applySettings(const GameSettings &settings,
                                 bool isPlayerDying) {
  float sfx = settings.sfxScale();
  float enemyMult = isPlayerDying ? 0.25f : 1.0f;

  m_cookieSound.setVolume(AudioConfig::COOKIE * enemyMult * sfx);
  m_menuButtonSound.setVolume(AudioConfig::BUTTON_SELECT * sfx);
  m_menuSwitchSound.setVolume(AudioConfig::BUTTON_SWITCH * sfx);
  m_transitionSound.setVolume(AudioConfig::TRANSITION * sfx);
  m_winSound.setVolume(AudioConfig::WIN_SOUND * sfx);
  m_deathSound.setVolume(AudioConfig::DEATH * sfx);
  m_deathFizzSound.setVolume(AudioConfig::DEATH_FIZZ * sfx);
  m_deathGrabSound.setVolume(AudioConfig::DEATH_EP2_GRAB * sfx);
  m_healSound.setVolume(AudioConfig::HEAL * sfx);
  m_heartSpawnSound.setVolume(AudioConfig::HEART_SPAWN * sfx);
  m_gameLoadingSound.setVolume(AudioConfig::GAME_LOADING * sfx);
  m_gameStartSound.setVolume(AudioConfig::GAME_START * sfx);
  m_typewriterSound.setVolume(AudioConfig::TYPEWRITER * sfx);
}

void AudioManager::applyMusicVolume(float musicScale, GameEpisode episode,
                                    bool menuActive, bool winActive) {
  m_menuMusic.setVolume(menuActive ? AudioConfig::MENU_MUSIC * musicScale
                                   : 0.0f);
  m_episode1Music.setVolume(
      (!menuActive && episode == GameEpisode::VendingMachine)
          ? AudioConfig::EPISODE_1_MUSIC * musicScale
          : 0.0f);
  m_episode2Music.setVolume((!menuActive && episode == GameEpisode::Survival)
                                ? AudioConfig::EPISODE_2_MUSIC * musicScale
                                : 0.0f);
  m_episode3Music.setVolume(
      (!menuActive && !winActive && episode == GameEpisode::BossFight)
          ? AudioConfig::BOSS_MUSIC * musicScale
          : 0.0f);
  if (winActive) {
    m_winMusic.setVolume(AudioConfig::WIN_MUSIC * musicScale);
  }
}

void AudioManager::muteEpisodeMusic() {
  m_episode1Music.setVolume(0.0f);
  m_episode2Music.setVolume(0.0f);
  m_episode3Music.setVolume(0.0f);
}

void AudioManager::stopEpisodeMusic() {
  m_episode1Music.stop();
  m_episode2Music.stop();
  m_episode3Music.stop();
}

void AudioManager::resumeEpisodeMusic(GameEpisode episode, float musicScale) {
  m_episode1Music.setVolume(episode == GameEpisode::VendingMachine
                                ? AudioConfig::EPISODE_1_MUSIC * musicScale
                                : 0.0f);
  m_episode2Music.setVolume(episode == GameEpisode::Survival
                                ? AudioConfig::EPISODE_2_MUSIC * musicScale
                                : 0.0f);
  m_episode3Music.setVolume(episode == GameEpisode::BossFight
                                ? AudioConfig::BOSS_MUSIC * musicScale
                                : 0.0f);
}

void AudioManager::ensureEpisodeMusicPlaying(GameEpisode episode,
                                             float musicScale) {
  if (musicScale <= 0.0f) {
    muteEpisodeMusic();
    return;
  }

  if (episode == GameEpisode::VendingMachine) {
    m_episode1Music.setVolume(AudioConfig::EPISODE_1_MUSIC * musicScale);
    if (m_episode1Music.getStatus() != sf::Sound::Status::Playing)
      m_episode1Music.play();
  } else if (episode == GameEpisode::Survival) {
    m_episode2Music.setVolume(AudioConfig::EPISODE_2_MUSIC * musicScale);
    if (m_episode2Music.getStatus() != sf::Sound::Status::Playing)
      m_episode2Music.play();
  } else if (episode == GameEpisode::BossFight) {
    m_episode3Music.setVolume(AudioConfig::BOSS_MUSIC * musicScale);
    if (m_episode3Music.getStatus() != sf::Sound::Status::Playing)
      m_episode3Music.play();
  }
}

void AudioManager::fadeOutEpisodeMusic(float dtSeconds, float speed) {
  auto fade = [&](sf::Sound &music) {
    if (music.getVolume() > 0.0f)
      music.setVolume(std::max(0.0f, music.getVolume() - dtSeconds * speed));
  };
  fade(m_episode1Music);
  fade(m_episode2Music);
  fade(m_episode3Music);
}

void AudioManager::crossfadeBossToVictory(float dtSeconds, float musicScale) {
  float currentBossVol = m_episode3Music.getVolume();
  if (currentBossVol > 0.0f)
    m_episode3Music.setVolume(
        std::max(0.0f, currentBossVol - dtSeconds * 12.5f));

  if (m_winMusic.getStatus() != sf::Sound::Status::Playing) {
    m_winMusic.setVolume(0.0f);
    m_winMusic.play();
  }
  float targetWinVol = AudioConfig::WIN_MUSIC * musicScale;
  float currentWinVol = m_winMusic.getVolume();
  if (currentWinVol < targetWinVol)
    m_winMusic.setVolume(std::min(targetWinVol, currentWinVol + dtSeconds * 10.0f));
  else if (currentWinVol > targetWinVol)
    m_winMusic.setVolume(targetWinVol);
}

void AudioManager::updateMenuMusic(bool shouldPlay, float musicScale) {
  if (shouldPlay && musicScale > 0.0f) {
    m_menuMusic.setVolume(AudioConfig::MENU_MUSIC * musicScale);
    if (m_menuMusic.getStatus() != sf::Sound::Status::Playing)
      m_menuMusic.play();
  } else {
    m_menuMusic.setVolume(0.0f);
  }
}

void AudioManager::fadeOutMenuMusic(float dtSeconds) {
  if (m_menuMusic.getStatus() == sf::Sound::Status::Playing) {
    float v = m_menuMusic.getVolume();
    if (v > 0.0f) {
      v = std::max(0.0f, v - dtSeconds * 80.0f);
      m_menuMusic.setVolume(v);
      if (v == 0.0f)
        m_menuMusic.stop();
    }
  }
}

void AudioManager::stopMenuMusic() { m_menuMusic.stop(); }

void AudioManager::pauseStoryTypewriter() { m_typewriterSound.pause(); }

void AudioManager::stopStoryTypewriter() { m_typewriterSound.stop(); }

void AudioManager::playStoryTypewriterIfStopped() {
  if (m_typewriterSound.getStatus() != sf::Sound::Status::Playing)
    m_typewriterSound.play();
}

void AudioManager::pauseDeathAudio() {
  if (m_deathFizzSound.getStatus() == sf::Sound::Status::Playing)
    m_deathFizzSound.pause();
  if (m_deathSound.getStatus() == sf::Sound::Status::Playing)
    m_deathSound.pause();
  if (m_deathGrabSound.getStatus() == sf::Sound::Status::Playing)
    m_deathGrabSound.pause();
  if (m_cookieSound.getStatus() == sf::Sound::Status::Playing)
    m_cookieSound.pause();
}

void AudioManager::resumeDeathAudio() {
  if (m_deathFizzSound.getStatus() == sf::Sound::Status::Paused)
    m_deathFizzSound.play();
  if (m_deathSound.getStatus() == sf::Sound::Status::Paused)
    m_deathSound.play();
  if (m_deathGrabSound.getStatus() == sf::Sound::Status::Paused)
    m_deathGrabSound.play();
  if (m_cookieSound.getStatus() == sf::Sound::Status::Paused)
    m_cookieSound.play();
}

void AudioManager::stopCookieSound() { m_cookieSound.stop(); }

namespace {
const char *TEST_SOUND_NAMES[] = {
    "ui_button_select",      "ui_button_switch",       "ui_game_start",
    "ui_loading_screen",     "ui_episode_transition",  "ui_victory",
    "pickup_heal",           "pickup_heart_spawn",     "enemy_box_particle",
    "player_death_ep1_fall", "player_death_ep1_fizz",  "player_death_ep2_grab"};
constexpr size_t TEST_SOUND_COUNT =
    sizeof(TEST_SOUND_NAMES) / sizeof(TEST_SOUND_NAMES[0]);
} // namespace

size_t AudioManager::getTestSoundCount() const { return TEST_SOUND_COUNT; }

const char *AudioManager::getTestSoundName(size_t index) const {
  if (index >= TEST_SOUND_COUNT)
    return "";
  return TEST_SOUND_NAMES[index];
}

void AudioManager::playTestSound(size_t index) {
  switch (index) {
  case 0:
    m_menuButtonSound.play();
    break;
  case 1:
    m_menuSwitchSound.play();
    break;
  case 2:
    m_gameStartSound.play();
    break;
  case 3:
    m_gameLoadingSound.play();
    break;
  case 4:
    m_transitionSound.play();
    break;
  case 5:
    m_winSound.play();
    break;
  case 6:
    m_healSound.play();
    break;
  case 7:
    m_heartSpawnSound.play();
    break;
  case 8:
    m_cookieSound.play();
    break;
  case 9:
    m_deathSound.play();
    break;
  case 10:
    m_deathFizzSound.play();
    break;
  case 11:
    m_deathGrabSound.play();
    break;
  default:
    break;
  }
}

