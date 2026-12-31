#pragma once
#include "audio/AudioManager.hpp"
#include "core/Settings.hpp"
#include "gameplay/Boss.hpp"
#include "gameplay/Enemies.hpp"
#include "gameplay/Player.hpp"
#include "ui/Menu.hpp"
#include <SFML/Graphics.hpp>
#include <functional>
#include <string>

struct DebugState {
  float timeScale = 1.0f; // 0.1f .. 2.0f
  bool freezeTimers = false;
  bool autoWaveSpawn = true;
  bool showArenaWalls = false;

  int selectedEpisode = 0;     // 0..3
  int selectedCutscene = 1;    // 1..4
  int selectedBossPhase = 1;   // 0..4
  int selectedBossState = 0;   // 0..4
  int selectedEnemyType = 0;   // 0..5
  int selectedSoundIndex = 0;  // 0..N-1
  int logFilter = 0;           // 0=ALL, 1=INFO, 2=WARN, 3=ERROR
  int consoleScrollOffset = 0; // lines from bottom
};

struct DebugViewInfo {
  const GameSettings *settings = nullptr;
  Player *player = nullptr;
  Boss *boss = nullptr;
  AudioManager *audio = nullptr;
  GameEpisode currentEpisode = GameEpisode::VendingMachine;
  GameState stateBeforeDebug = GameState::MainMenu;
  GameState lastGameState = GameState::MainMenu;
  InputMode inputMode = InputMode::Mouse;
  float episodeTime = 0.0f;
  float episodeDuration = 1200.0f;
  size_t enemyCount = 0;
  size_t heartCount = 0;
};

struct DebugCallbacks {
  std::function<void()> saveSettings;
  std::function<void()> applyVolumes;
  std::function<void()> spawnHeartNearby;
  std::function<void(GameEpisode)> startEpisode;
  std::function<void(int)> playCutscene;
  std::function<void(float)> setEpisodeTime;
  std::function<void()> triggerWin;
  std::function<void()> killPlayer;
  std::function<void(BossPhase, AttackState)> forceBossState;
  std::function<void(Type)> spawnEnemy;
  std::function<void()> clearEnemies;
  std::function<void(float, float)> testRumble;
};

class DebugPanel {
public:
  static constexpr int TAB_COUNT = 6;

  void resetFocus();
  void switchTab(int delta);
  void moveVertical(int dy, const DebugViewInfo &info);
  void adjustHorizontal(int dx, DebugState &state, GameSettings &settings,
                        const DebugViewInfo &info, const DebugCallbacks &cb);
  void activateFocused(DebugState &state, GameSettings &settings,
                       const DebugViewInfo &info, const DebugCallbacks &cb);
  void scrollConsole(int deltaLines);

  void handleMouseMove(float x, float y, const DebugViewInfo &info);
  void handleMouseClick(float x, float y, DebugState &state,
                        GameSettings &settings, const DebugViewInfo &info,
                        const DebugCallbacks &cb);

  void draw(sf::RenderWindow &window, float viewW, float viewH,
            const sf::Font &fontEN, const sf::Font &fontUA,
            const sf::Sprite &bgSprite, bool overMainMenu,
            const DebugState &state, const DebugViewInfo &info);

  int getActiveTab() const { return m_activeTab; }
  bool isFocusOnTabs() const { return m_focusOnTabs; }

private:
  int itemCountForTab(int tab) const;
  sf::FloatRect getTabRect(int tab, float viewW) const;
  sf::FloatRect getRowRect(int row, float viewW) const;

  int m_activeTab = 0;
  int m_focusedRow = 0;
  bool m_focusOnTabs = false;
  int m_hoveredTab = -1;
  int m_hoveredRow = -1;
};
