#pragma once
#include <SFML/Graphics.hpp>
#include <string>

namespace DisplayConfig {
constexpr float VIRTUAL_WIDTH = 1920.0f;
constexpr float VIRTUAL_HEIGHT = 1080.0f;
constexpr unsigned int MIN_WINDOW_WIDTH = 800;
constexpr unsigned int MIN_WINDOW_HEIGHT = 600;
constexpr float FIXED_DT = 1.0f / 60.0f;
constexpr float MAX_FRAME_DT = 0.05f;
} // namespace DisplayConfig

struct CollisionCircle {
  sf::Vector2f center;
  float radius;
};

enum class GameState {
  MainMenu,
  Playing,
  Paused,
  Settings,
  Controls,
  GameOver,
  EpisodeTransition,
  Disclaimer,
  StoryScreen,
  Cutscene,
  DebugPanel
};

enum class GameEpisode { VendingMachine, Survival, BossFight, Victory };

enum class WindowMode { Windowed, WindowedFull, Fullscreen };

enum class GameDifficulty { Easy, Normal, Hard };

struct GameSettings {
  GameDifficulty gameDifficulty = GameDifficulty::Normal;
  WindowMode windowMode = WindowMode::Fullscreen;
  bool playMusic = true;
  bool playSfx = true;
  int musicVolume = 100; // 0..100
  int sfxVolume = 100;   // 0..100
  int lastMusicVolume = 100;
  int lastSfxVolume = 100;
  bool VSync = true;
  bool showFps = false;
  bool showHitbox = false;
  bool ukrainianLanguage = false;
  bool devMode = false;
  int debugResumeDelay = 3; // 0..3 seconds when closing DebugPanel

  float musicScale() const { return static_cast<float>(musicVolume) / 100.0f; }
  float sfxScale() const { return static_cast<float>(sfxVolume) / 100.0f; }
  void setMusicVolume(int value);
  void setSfxVolume(int value);
  void toggleMusicMute();
  void toggleSfxMute();

  void loadFromFile(const std::string &filename);
  void saveToFile(const std::string &filename) const;
};

namespace AudioConfig {
//* Music (base levels before user Music slider 0..100%)
constexpr float MENU_MUSIC = 40.0f;
constexpr float EPISODE_1_MUSIC = 30.0f;
constexpr float EPISODE_2_MUSIC = 30.0f;
constexpr float BOSS_MUSIC = 45.0f;
constexpr float WIN_MUSIC = 90.0f;

//* Menu SFX
constexpr float BUTTON_SELECT = 100.0f;
constexpr float BUTTON_SWITCH = 50.0f;

//* Player SFX
constexpr float PLAYER_WALL = 40.0f;
constexpr float PLAYER_ROLL = 35.0f;
constexpr float PLAYER_HIT = 45.0f;

//* UI / Gameplay SFX
constexpr float COOKIE = 20.0f;
constexpr float HEAL = 50.0f;
constexpr float HEART_SPAWN = 25.0f;
constexpr float DEATH = 50.0f;
constexpr float DEATH_EP2_GRAB = 70.0f;
constexpr float TRANSITION = 50.0f;
constexpr float WIN_SOUND = 100.0f;
constexpr float GAME_LOADING = 60.0f;
constexpr float GAME_START = 100.0f;
constexpr float DEATH_FIZZ = 70.0f;
constexpr float TYPEWRITER = 60.0f;

//* Boss SFX
constexpr float BOSS_ATTACK = 30.0f;
constexpr float BOSS_WARNING = 45.0f;
constexpr float BOSS_DEATH = 50.0f;
constexpr float BOSS_CAT_LAUGH = 40.0f;
constexpr float BOSS_SLOW_BRUSH = 40.0f;
constexpr float BOSS_FAST_BRUSH = 50.0f;
constexpr float RICOCHET = 40.0f;
} // namespace AudioConfig

