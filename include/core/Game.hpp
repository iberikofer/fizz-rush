#pragma once
#include "audio/AudioManager.hpp"
#include "core/Settings.hpp"
#include "gameplay/Boss.hpp"
#include "gameplay/Enemies.hpp"
#include "gameplay/Player.hpp"
#include "ui/DebugPanel.hpp"
#include "ui/Menu.hpp"
#include "ui/VideoPlayer.hpp"
#include <SFML/Graphics.hpp>
#include <optional>
#include <string>
#include <vector>

struct HeartPickup {
  HeartPickup(const sf::Texture &texture) : healSprite(texture) {}

  sf::Sprite healSprite;
  float animationTime = 0.0f;
  bool isActive = false;
};

class Game {
public:
  Game();
  void run();

private:
  // Window & view
  void createWindowFromSettings();
  void updateLetterboxView();
  void applyVSync();

  // Simulation steps
  void processEvents();
  void updateGamepadNavigation(float frameDt);
  void updateSliderRepeat(float frameDt);
  void updateUI(float frameDt);
  void fixedUpdate(sf::Time dt);
  void render();

  // Gameplay & state flow
  void startNewGame(bool useTransition = true);
  void setupEpisode(GameEpisode episode);
  void startTransition(GameEpisode nextEpisode);
  void startFadeOut(GameEpisode nextEpisode);
  void startFadeOutToMenu();
  void startCutscene(int episodeNumber);
  void finishCutscene();
  void spawnHeart();
  void spawnHeartNearby();
  void triggerPlayerDeath();
  void updateDeathAnimation(sf::Time dt);
  void handleMenuAction(int actionId);
  void applyAllVolumes();
  void adjustFocusedSlider(int delta);
  void pauseGameplayAudio();
  void resumeGameplayAudio();
  void beginResumeCountdown(float seconds);
  void openDebugPanel();
  void closeDebugPanel(bool allowCountdown = true);
  DebugViewInfo buildDebugViewInfo();
  DebugCallbacks buildDebugCallbacks();
  void loadStoryTextForEpisode(GameEpisode episode);
  void updateBackgroundScale();

  // Window / view state
  std::string m_gameWindowName = "Fizz Rush!";
  sf::RenderWindow m_gameWindow;
  sf::View m_gameView;
  sf::Image m_gameWindowIcon;
  bool m_isFullscreen = false;

  // Settings & states
  GameSettings m_gameSettings;
  GameState m_currentGameState = GameState::MainMenu;
  GameState m_lastGameState = GameState::MainMenu;
  GameState m_stateBeforeSettings = GameState::MainMenu;
  GameState m_stateBeforeDebug = GameState::MainMenu;
  GameEpisode m_currentEpisode = GameEpisode::VendingMachine;
  GameEpisode m_nextEpisode = GameEpisode::VendingMachine;
  GameEpisode m_nextEpisodeAfterFade = GameEpisode::VendingMachine;

  // Timing
  sf::Clock m_gameClock;
  float m_accumulator = 0.0f;
  float m_uiPulseTime = 0.0f;
  float m_fpsUpdateTimer = 0.0f;
  float m_fpsMargin = 135.0f;
  bool m_fpsFontIsLoaded = false;

  // Fonts & UI text
  sf::Font m_loadingFont;
  sf::Font m_loadingFontUA;
  sf::Text m_loadingText;
  sf::RectangleShape m_loadingTextBG;
  sf::Font m_fpsFont;
  sf::Text m_fpsText;
  sf::RectangleShape m_fpsErrorRect;

  // Shared world textures & backgrounds
  sf::Texture m_bgTexture;
  sf::Sprite m_bgSprite;
  std::optional<sf::Sprite> m_bgSprite2;
  float m_bgScrollSpeed = 40.0f;
  bool m_bgStopped = false;

  sf::Texture m_enemyBarTexture;
  sf::Texture m_enemyBar2Texture;
  sf::Texture m_enemyHand1Texture;
  sf::Texture m_enemyHand2Texture;
  sf::Texture m_enemyBoxTexture;
  sf::Texture m_enemyCookieTexture;
  std::vector<sf::Texture> m_enemyCanTextures;
  sf::Texture m_heartPickupTexture;

  // Arena bounds (virtual 1920x1080)
  float m_startPosX = 0.0f;
  float m_startPosY = 0.0f;
  float m_machineLeftWall = 68.5f;
  float m_machineRightWall = 135.0f;
  float m_machineTopWall = 16.0f;
  float m_currentLeftWall = 0.0f;
  float m_currentRightWall = 0.0f;
  float m_currentTopWall = 0.0f;
  float m_wallPushBack = 0.0f;
  sf::FloatRect m_slowSafeZone;
  sf::RectangleShape m_slowSafeZoneRect;

  // Episode progression
  float m_difficultyPlayerSpeed = 550.0f;
  float m_enemySpawnTimer = 0.0f;
  float m_currentEpisodeTime = 0.0f;
  float m_episodeDuration = 1200.0f;
  float m_transitionTimer = 0.0f;
  float m_heartSpawnTimer = 0.0f;

  // Fade transitions
  sf::RectangleShape m_fadeRect;
  float m_fadeAlpha = 255.0f;
  float m_blackScreenDelay = 0.0f;
  bool m_isFadingOut = false;
  bool m_isFadingIn = true;
  bool m_goToMenuAfterFade = false;
  bool m_goToStoryAfterFade = false;
  bool m_goToCutsceneAfterFade = false;
  bool m_fromGameOver = false;

  // Subsystems & entities
  AudioManager m_audio;
  Menu m_menu;
  Player m_player;
  Boss m_boss;
  VideoPlayer m_videoPlayer;
  DebugPanel m_debugPanel;
  DebugState m_debugState;
  std::vector<Enemy> m_enemies;
  std::vector<HeartPickup> m_hearts;

  // Resume countdown (3s from Pause, 0-3s from DebugPanel)
  float m_resumeCountdownTimer = 0.0f;
  float m_debugComboHoldTimer = 0.0f;
  float m_consoleScrollTimer = 0.0f;
  bool m_debugComboFired = false;

  // Input / navigation
  InputMode m_inputMode = InputMode::Mouse;
  sf::Vector2i m_lastMousePos;
  float m_mouseSwitchCooldown = 0.0f;
  float m_stickNavTimer = 0.0f;
  float m_sliderRepeatTimer = 0.0f;
  bool m_sliderDirtySave = false;
  int m_pendingMenuAction = -1;
  float m_pendingMenuTimer = 0.0f;

  // Rumble
  float m_rumbleTimer = 0.0f;
  bool m_bossRumbleActive = false;

  // Player death animation
  float m_deathAnimTimer = 0.0f;
  float m_gameOverAnimTimer = 0.0f;
  sf::Vector2f m_deathAnimVelocity{0.0f, 0.0f};
  float m_deathAnimGravity = 1500.0f;
  int m_deathAnimBounceCount = 0;
  bool m_deathAnimLaunched = false;
  bool m_deathAnimWhitePhase = false;
  bool m_isPlayerDying = false;

  // Story screen state
  sf::String m_storyTextFull;
  sf::String m_storyTextVisible;
  float m_typewriterTimer = 0.0f;
  float m_typewriterSpeed = 0.05f;
  size_t m_typewriterIndex = 0;
  bool m_typewriterDone = false;
  bool m_isStoryActive = false;

  // Cutscene skip & playback state
  int m_activeCutsceneNumber = 0;
  bool m_cutsceneSkipped = false;
  float m_cutsceneSkipHoldTimer = 0.0f;
  bool m_skipTextAnimating = false;
  float m_skipTextAnimTimer = 0.0f;
};

