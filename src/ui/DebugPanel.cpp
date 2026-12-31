#include "ui/DebugPanel.hpp"
#include "core/Logger.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <vector>

namespace {
constexpr float PANEL_MARGIN_X = 110.0f;
constexpr float PANEL_TOP = 60.0f;
constexpr float PANEL_HEIGHT = 960.0f;
constexpr float TAB_Y = 148.0f;
constexpr float TAB_HEIGHT = 56.0f;
constexpr float ROWS_START_Y = 224.0f;
constexpr float ROW_HEIGHT = 54.0f;
constexpr float ROW_GAP = 8.0f;

std::string fmtFloat(float v, int prec = 1) {
  std::ostringstream oss;
  oss << std::fixed << std::setprecision(prec) << v;
  return oss.str();
}

const char *gameStateName(GameState s) {
  switch (s) {
  case GameState::MainMenu:
    return "MainMenu";
  case GameState::Playing:
    return "Playing";
  case GameState::Paused:
    return "Paused";
  case GameState::Settings:
    return "Settings";
  case GameState::Controls:
    return "Controls";
  case GameState::GameOver:
    return "GameOver";
  case GameState::EpisodeTransition:
    return "EpisodeTransition";
  case GameState::Disclaimer:
    return "Disclaimer";
  case GameState::StoryScreen:
    return "StoryScreen";
  case GameState::Cutscene:
    return "Cutscene";
  case GameState::DebugPanel:
    return "DebugPanel";
  }
  return "?";
}

const char *episodeName(int ep) {
  switch (ep) {
  case 0:
    return "VendingMachine";
  case 1:
    return "Survival";
  case 2:
    return "BossFight";
  case 3:
    return "Victory";
  }
  return "?";
}

const char *bossPhaseName(int p) {
  switch (p) {
  case 0:
    return "Starting";
  case 1:
    return "Phase1";
  case 2:
    return "Phase2";
  case 3:
    return "Phase3";
  case 4:
    return "Death";
  }
  return "?";
}

const char *bossStateName(int s) {
  switch (s) {
  case 0:
    return "Idle";
  case 1:
    return "Warning";
  case 2:
    return "Attacking";
  case 3:
    return "Returning";
  case 4:
    return "PhaseTransition";
  }
  return "?";
}

const char *enemyTypeName(int t) {
  switch (t) {
  case 0:
    return "Can";
  case 1:
    return "Bar";
  case 2:
    return "Bar2";
  case 3:
    return "Box";
  case 4:
    return "HandStraight";
  case 5:
    return "HandChaser";
  }
  return "?";
}

const char *inputModeName(InputMode m) {
  switch (m) {
  case InputMode::Mouse:
    return "Mouse";
  case InputMode::Keyboard:
    return "Keyboard";
  case InputMode::Gamepad:
    return "Gamepad";
  }
  return "?";
}

const char *logFilterName(int f) {
  switch (f) {
  case 0:
    return "ALL";
  case 1:
    return "INFO";
  case 2:
    return "WARN";
  case 3:
    return "ERROR";
  }
  return "ALL";
}

sf::String toUtf8(const std::string &s) {
  return sf::String::fromUtf8(s.begin(), s.end());
}

std::vector<LogEntry> getFilteredLogs(int filter) {
  const auto &all = Logger::getRecentEntries();
  if (filter == 0)
    return all;
  std::vector<LogEntry> out;
  for (const auto &e : all) {
    if ((filter == 1 && e.level == LogLevel::Info) ||
        (filter == 2 && e.level == LogLevel::Warn) ||
        (filter == 3 && e.level == LogLevel::Error)) {
      out.push_back(e);
    }
  }
  return out;
}
} // namespace

void DebugPanel::resetFocus() {
  m_focusedRow = 0;
  m_focusOnTabs = false;
  m_hoveredTab = -1;
  m_hoveredRow = -1;
}

int DebugPanel::itemCountForTab(int tab) const {
  switch (tab) {
  case 0:
    return 4; // GodMode, HP, Refill HP, Spawn Heart Nearby
  case 1:
    return 10; // Episode, StartEp, Cutscene, PlayCut, EpTime, Freeze, Win, Kill, BossPhase, BossState
  case 2:
    return 4; // EnemyType, SpawnSingle, ClearAll, AutoWave
  case 3:
    return 6; // TimeScale, Reset1x, ResumeDelay, Hitboxes, FPS, ArenaWalls
  case 4:
    return 9; // Music, SFX, MuteMusic, MuteSFX, SoundSelect, PlaySound, RumbleWeak, RumbleStrong, RumbleStop
  case 5:
    return 3; // Filter, Clear, ScrollBottom
  default:
    return 0;
  }
}

sf::FloatRect DebugPanel::getTabRect(int tab, float viewW) const {
  float usableW = viewW - PANEL_MARGIN_X * 2.0f - 40.0f;
  float gap = 10.0f;
  float tabW = (usableW - gap * (TAB_COUNT - 1)) / TAB_COUNT;
  float x = PANEL_MARGIN_X + 20.0f + tab * (tabW + gap);
  return sf::FloatRect({x, TAB_Y}, {tabW, TAB_HEIGHT});
}

sf::FloatRect DebugPanel::getRowRect(int row, float viewW) const {
  float x = PANEL_MARGIN_X + 36.0f;
  float w = viewW - (PANEL_MARGIN_X + 36.0f) * 2.0f;
  float y = ROWS_START_Y + row * (ROW_HEIGHT + ROW_GAP);
  return sf::FloatRect({x, y}, {w, ROW_HEIGHT});
}

void DebugPanel::switchTab(int delta) {
  m_activeTab = (m_activeTab + delta + TAB_COUNT) % TAB_COUNT;
  int maxRow = std::max(0, itemCountForTab(m_activeTab) - 1);
  if (m_focusedRow > maxRow)
    m_focusedRow = maxRow;
}

void DebugPanel::moveVertical(int dy, const DebugViewInfo &) {
  int count = itemCountForTab(m_activeTab);
  if (count <= 0) {
    m_focusOnTabs = true;
    return;
  }

  if (m_focusOnTabs) {
    if (dy > 0) {
      m_focusOnTabs = false;
      m_focusedRow = 0;
    } else if (dy < 0) {
      m_focusOnTabs = false;
      m_focusedRow = count - 1;
    }
    return;
  }

  if (dy > 0) {
    if (m_focusedRow >= count - 1) {
      // Bottom row + Down jumps straight to active tab bar!
      m_focusOnTabs = true;
    } else {
      m_focusedRow++;
    }
  } else if (dy < 0) {
    if (m_focusedRow <= 0) {
      m_focusOnTabs = true;
    } else {
      m_focusedRow--;
    }
  }
}

void DebugPanel::adjustHorizontal(int dx, DebugState &state,
                                  GameSettings &settings,
                                  const DebugViewInfo &info,
                                  const DebugCallbacks &cb) {
  if (m_focusOnTabs) {
    switchTab(dx > 0 ? 1 : -1);
    return;
  }

  int dir = (dx > 0) ? 1 : -1;

  switch (m_activeTab) {
  case 0: // Player
    if (m_focusedRow == 1 && info.player) {
      info.player->setHealth(info.player->getHealth() + dir);
    }
    break;
  case 1: // World & Boss
    if (m_focusedRow == 0)
      state.selectedEpisode = (state.selectedEpisode + dir + 4) % 4;
    else if (m_focusedRow == 2)
      state.selectedCutscene = ((state.selectedCutscene - 1 + dir + 4) % 4) + 1;
    else if (m_focusedRow == 4 && cb.setEpisodeTime) {
      float nextTime = std::clamp(info.episodeTime + dir * 15.0f, 0.0f,
                                  info.episodeDuration);
      cb.setEpisodeTime(nextTime);
    } else if (m_focusedRow == 8) {
      state.selectedBossPhase = (state.selectedBossPhase + dir + 5) % 5;
    } else if (m_focusedRow == 9) {
      state.selectedBossState = (state.selectedBossState + dir + 5) % 5;
    }
    break;
  case 2: // Spawner
    if (m_focusedRow == 0)
      state.selectedEnemyType = (state.selectedEnemyType + dir + 6) % 6;
    break;
  case 3: // Time & Physics
    if (m_focusedRow == 0) {
      float next = std::round((state.timeScale + dir * 0.1f) * 10.0f) / 10.0f;
      state.timeScale = std::clamp(next, 0.1f, 2.0f);
    } else if (m_focusedRow == 2) {
      settings.debugResumeDelay = std::clamp(settings.debugResumeDelay + dir, 0, 3);
      if (cb.saveSettings)
        cb.saveSettings();
    }
    break;
  case 4: // Audio & IO
    if (m_focusedRow == 0) {
      settings.setMusicVolume(settings.musicVolume + dir * 5);
      if (cb.applyVolumes)
        cb.applyVolumes();
      if (cb.saveSettings)
        cb.saveSettings();
    } else if (m_focusedRow == 1) {
      settings.setSfxVolume(settings.sfxVolume + dir * 5);
      if (cb.applyVolumes)
        cb.applyVolumes();
      if (cb.saveSettings)
        cb.saveSettings();
    } else if (m_focusedRow == 4 && info.audio) {
      int n = static_cast<int>(info.audio->getTestSoundCount());
      if (n > 0)
        state.selectedSoundIndex = (state.selectedSoundIndex + dir + n) % n;
    }
    break;
  case 5: // Console
    if (m_focusedRow == 0) {
      state.logFilter = (state.logFilter + dir + 4) % 4;
      state.consoleScrollOffset = 0;
    }
    break;
  default:
    break;
  }
}

void DebugPanel::activateFocused(DebugState &state, GameSettings &settings,
                                 const DebugViewInfo &info,
                                 const DebugCallbacks &cb) {
  if (m_focusOnTabs) {
    m_focusOnTabs = false;
    m_focusedRow = 0;
    return;
  }

  switch (m_activeTab) {
  case 0: // Player
    if (m_focusedRow == 0 && info.player)
      info.player->setGodMode(!info.player->isGodMode());
    else if (m_focusedRow == 2 && info.player)
      info.player->refillHealth();
    else if (m_focusedRow == 3 && cb.spawnHeartNearby)
      cb.spawnHeartNearby();
    break;
  case 1: // World & Boss
    if (m_focusedRow == 1 && cb.startEpisode)
      cb.startEpisode(static_cast<GameEpisode>(state.selectedEpisode));
    else if (m_focusedRow == 3 && cb.playCutscene)
      cb.playCutscene(state.selectedCutscene);
    else if (m_focusedRow == 5)
      state.freezeTimers = !state.freezeTimers;
    else if (m_focusedRow == 6 && cb.triggerWin)
      cb.triggerWin();
    else if (m_focusedRow == 7 && cb.killPlayer)
      cb.killPlayer();
    else if ((m_focusedRow == 8 || m_focusedRow == 9) && cb.forceBossState)
      cb.forceBossState(static_cast<BossPhase>(state.selectedBossPhase),
                        static_cast<AttackState>(state.selectedBossState));
    break;
  case 2: // Spawner
    if (m_focusedRow == 1 && cb.spawnEnemy)
      cb.spawnEnemy(static_cast<Type>(state.selectedEnemyType));
    else if (m_focusedRow == 2 && cb.clearEnemies)
      cb.clearEnemies();
    else if (m_focusedRow == 3)
      state.autoWaveSpawn = !state.autoWaveSpawn;
    break;
  case 3: // Time & Physics
    if (m_focusedRow == 1)
      state.timeScale = 1.0f;
    else if (m_focusedRow == 3) {
      settings.showHitbox = !settings.showHitbox;
      if (cb.saveSettings)
        cb.saveSettings();
    } else if (m_focusedRow == 4) {
      settings.showFps = !settings.showFps;
      if (cb.saveSettings)
        cb.saveSettings();
    } else if (m_focusedRow == 5) {
      state.showArenaWalls = !state.showArenaWalls;
    }
    break;
  case 4: // Audio & IO
    if (m_focusedRow == 2) {
      settings.toggleMusicMute();
      if (cb.applyVolumes)
        cb.applyVolumes();
      if (cb.saveSettings)
        cb.saveSettings();
    } else if (m_focusedRow == 3) {
      settings.toggleSfxMute();
      if (cb.applyVolumes)
        cb.applyVolumes();
      if (cb.saveSettings)
        cb.saveSettings();
    } else if (m_focusedRow == 5 && info.audio) {
      info.audio->playTestSound(static_cast<size_t>(state.selectedSoundIndex));
    } else if (m_focusedRow == 6 && cb.testRumble) {
      cb.testRumble(0.35f, 0.35f);
    } else if (m_focusedRow == 7 && cb.testRumble) {
      cb.testRumble(1.0f, 1.0f);
    } else if (m_focusedRow == 8 && cb.testRumble) {
      cb.testRumble(0.0f, 0.0f);
    }
    break;
  case 5: // Console
    if (m_focusedRow == 0) {
      state.logFilter = (state.logFilter + 1) % 4;
      state.consoleScrollOffset = 0;
    } else if (m_focusedRow == 1) {
      Logger::clearRecentEntries();
      state.consoleScrollOffset = 0;
    } else if (m_focusedRow == 2) {
      state.consoleScrollOffset = 0;
    }
    break;
  default:
    break;
  }
}

void DebugPanel::scrollConsole(int deltaLines) {
  (void)deltaLines;
}

void DebugPanel::handleMouseMove(float x, float y, const DebugViewInfo &) {
  m_hoveredTab = -1;
  m_hoveredRow = -1;

  constexpr float viewW = DisplayConfig::VIRTUAL_WIDTH;
  for (int t = 0; t < TAB_COUNT; ++t) {
    if (getTabRect(t, viewW).contains({x, y})) {
      m_hoveredTab = t;
      return;
    }
  }

  int count = itemCountForTab(m_activeTab);
  for (int r = 0; r < count; ++r) {
    if (getRowRect(r, viewW).contains({x, y})) {
      m_hoveredRow = r;
      return;
    }
  }
}

void DebugPanel::handleMouseClick(float x, float y, DebugState &state,
                                  GameSettings &settings,
                                  const DebugViewInfo &info,
                                  const DebugCallbacks &cb) {
  constexpr float viewW = DisplayConfig::VIRTUAL_WIDTH;

  for (int t = 0; t < TAB_COUNT; ++t) {
    if (getTabRect(t, viewW).contains({x, y})) {
      m_activeTab = t;
      m_focusOnTabs = true;
      int maxRow = std::max(0, itemCountForTab(m_activeTab) - 1);
      if (m_focusedRow > maxRow)
        m_focusedRow = maxRow;
      return;
    }
  }

  int count = itemCountForTab(m_activeTab);
  for (int r = 0; r < count; ++r) {
    sf::FloatRect rect = getRowRect(r, viewW);
    if (!rect.contains({x, y}))
      continue;

    m_focusOnTabs = false;
    m_focusedRow = r;

    bool isAdjustRow =
        (m_activeTab == 0 && r == 1) ||
        (m_activeTab == 1 && (r == 0 || r == 2 || r == 4 || r == 8 || r == 9)) ||
        (m_activeTab == 2 && r == 0) ||
        (m_activeTab == 3 && (r == 0 || r == 2)) ||
        (m_activeTab == 4 && (r == 0 || r == 1 || r == 4));

    if (isAdjustRow && x > rect.position.x + rect.size.x * 0.55f) {
      float midRight = rect.position.x + rect.size.x * 0.775f;
      adjustHorizontal(x >= midRight ? 1 : -1, state, settings, info, cb);
      return;
    }

    activateFocused(state, settings, info, cb);
    return;
  }
}

void DebugPanel::draw(sf::RenderWindow &window, float viewW, float viewH,
                      const sf::Font &fontEN, const sf::Font &fontUA,
                      const sf::Sprite &bgSprite, bool overMainMenu,
                      const DebugState &state, const DebugViewInfo &info) {
  bool ua = info.settings && info.settings->ukrainianLanguage;
  const sf::Font &font = ua ? fontUA : fontEN;

  // Settings-style background overlay
  sf::RectangleShape backdrop({viewW, viewH});
  backdrop.setFillColor(overMainMenu ? sf::Color(0, 0, 120, 255)
                                     : sf::Color(0, 0, 50, 220));
  window.draw(backdrop);
  window.draw(bgSprite);

  // Panel container
  sf::RectangleShape panel({viewW - PANEL_MARGIN_X * 2.0f, PANEL_HEIGHT});
  panel.setPosition({PANEL_MARGIN_X, PANEL_TOP});
  panel.setFillColor(sf::Color(10, 16, 40, 235));
  panel.setOutlineColor(sf::Color(255, 220, 0));
  panel.setOutlineThickness(4.0f);
  window.draw(panel);

  // Title + hotkey hint
  sf::Text title(font);
  title.setCharacterSize(44);
  title.setFillColor(sf::Color(255, 220, 0));
  title.setOutlineColor(sf::Color::Black);
  title.setOutlineThickness(3.0f);
  title.setString(ua ? U"ДЕБАГ-ПАНЕЛЬ (DEV MODE)" : U"DEBUG PANEL (DEV MODE)");
  title.setPosition({PANEL_MARGIN_X + 26.0f, PANEL_TOP + 18.0f});
  window.draw(title);

  sf::Text hint(font);
  hint.setCharacterSize(21);
  hint.setFillColor(sf::Color(200, 210, 240));
  hint.setString(
      ua ? U"LB/RB / Tab / Q-E: вкладки   |   Вліво/Вправо: зміна   |   Enter/A: дія   |   F12/Esc/B: закрити"
         : U"LB/RB / Tab / Q-E: tabs   |   Left/Right: adjust   |   Enter/A: apply   |   F12/Esc/B: close");
  sf::FloatRect hb = hint.getLocalBounds();
  hint.setOrigin({hb.position.x + hb.size.x, 0.f});
  hint.setPosition({viewW - PANEL_MARGIN_X - 24.0f, PANEL_TOP + 30.0f});
  window.draw(hint);

  // Tabs
  const sf::String tabNamesUA[TAB_COUNT] = {U"Гравець", U"Епізод і Бос",
                                            U"Спавнер", U"Час і Фізика",
                                            U"Аудіо і Ввід", U"Консоль"};
  const sf::String tabNamesEN[TAB_COUNT] = {U"Player", U"World & Boss",
                                            U"Spawner", U"Time & Physics",
                                            U"Audio & IO", U"Console"};

  for (int t = 0; t < TAB_COUNT; ++t) {
    sf::FloatRect tr = getTabRect(t, viewW);
    bool isActive = (t == m_activeTab);
    bool isFocused = (isActive && m_focusOnTabs) || (t == m_hoveredTab);

    sf::RectangleShape tabShape(tr.size);
    tabShape.setPosition(tr.position);
    tabShape.setFillColor(isActive ? sf::Color(0, 120, 255, 220)
                                   : sf::Color(25, 35, 70, 200));
    tabShape.setOutlineColor(isFocused ? sf::Color(255, 220, 0)
                                       : sf::Color(150, 170, 210));
    tabShape.setOutlineThickness(isFocused ? 4.0f : 2.0f);
    window.draw(tabShape);

    sf::Text tLabel(font);
    tLabel.setCharacterSize(24);
    tLabel.setFillColor(isActive ? sf::Color::White
                                 : sf::Color(190, 200, 225));
    tLabel.setString(ua ? tabNamesUA[t] : tabNamesEN[t]);
    sf::FloatRect lb = tLabel.getLocalBounds();
    tLabel.setOrigin({lb.position.x + lb.size.x / 2.f,
                      lb.position.y + lb.size.y / 2.f});
    tLabel.setPosition({tr.position.x + tr.size.x / 2.f,
                        tr.position.y + tr.size.y / 2.f});
    window.draw(tLabel);
  }

  auto drawRow = [&](int row, const sf::String &label, const sf::String &value,
                     sf::Color valColor = sf::Color(255, 230, 110)) {
    sf::FloatRect rr = getRowRect(row, viewW);
    bool focused = (!m_focusOnTabs && row == m_focusedRow) || (row == m_hoveredRow);

    sf::RectangleShape bg(rr.size);
    bg.setPosition(rr.position);
    bg.setFillColor(focused ? sf::Color(0, 100, 220, 170)
                            : sf::Color(20, 30, 60, 170));
    bg.setOutlineColor(focused ? sf::Color(255, 220, 0)
                               : sf::Color(80, 105, 160));
    bg.setOutlineThickness(focused ? 3.5f : 1.5f);
    window.draw(bg);

    sf::Text lt(font);
    lt.setCharacterSize(26);
    lt.setFillColor(sf::Color::White);
    lt.setString(label);
    sf::FloatRect lb = lt.getLocalBounds();
    lt.setOrigin({lb.position.x, lb.position.y + lb.size.y / 2.f});
    lt.setPosition({rr.position.x + 24.f, rr.position.y + rr.size.y / 2.f});
    window.draw(lt);

    if (!value.isEmpty()) {
      sf::Text vt(font);
      vt.setCharacterSize(26);
      vt.setFillColor(valColor);
      vt.setString(value);
      sf::FloatRect vb = vt.getLocalBounds();
      vt.setOrigin({vb.position.x + vb.size.x, vb.position.y + vb.size.y / 2.f});
      vt.setPosition({rr.position.x + rr.size.x - 24.f,
                      rr.position.y + rr.size.y / 2.f});
      window.draw(vt);
    }
  };

  auto drawStatsBox = [&](float topY, const std::vector<std::string> &lines) {
    float x = PANEL_MARGIN_X + 36.f;
    float w = viewW - (PANEL_MARGIN_X + 36.f) * 2.f;
    float h = PANEL_TOP + PANEL_HEIGHT - topY - 24.f;
    sf::RectangleShape box({w, std::max(80.f, h)});
    box.setPosition({x, topY});
    box.setFillColor(sf::Color(5, 10, 26, 220));
    box.setOutlineColor(sf::Color(70, 95, 145));
    box.setOutlineThickness(2.0f);
    window.draw(box);

    float lineY = topY + 18.f;
    for (const auto &line : lines) {
      sf::Text t(fontEN);
      t.setCharacterSize(22);
      t.setFillColor(sf::Color(180, 220, 255));
      t.setString(toUtf8(line));
      t.setPosition({x + 20.f, lineY});
      window.draw(t);
      lineY += 32.f;
    }
  };

  const GameSettings &s = *info.settings;

  switch (m_activeTab) {
  case 0: { // Player
    bool god = info.player && info.player->isGodMode();
    int hp = info.player ? info.player->getHealth() : 0;
    int maxHp = info.player ? info.player->getMaxHP() : 0;

    drawRow(0, ua ? U"God Mode (невразливість)" : U"God Mode",
            god ? U"ON" : U"OFF", god ? sf::Color::Green : sf::Color::Red);
    drawRow(1, ua ? U"HP гравця (< / >)" : U"Player HP (< / >)",
            toUtf8("< " + std::to_string(hp) + " / " + std::to_string(maxHp) + " >"));
    drawRow(2, ua ? U"Поповнити HP до максимуму" : U"Refill HP to Max",
            ua ? U"[Enter / Клік]" : U"[Enter / Click]");
    drawRow(3, ua ? U"Заспавнити серце у безпечному місці поруч"
                  : U"Spawn Heart Nearby (Safest Spot)",
            ua ? U"[Enter / Клік]" : U"[Enter / Click]");

    std::vector<std::string> stats;
    if (info.player) {
      sf::Vector2f p = info.player->getPosition();
      stats.push_back("Position: x=" + fmtFloat(p.x) + "  y=" + fmtFloat(p.y));
      stats.push_back("Effective Speed: " + fmtFloat(info.player->getEffectiveSpeed()));
      stats.push_back(std::string("Invincible: ") +
                      (info.player->isInvincible() ? "YES" : "NO") +
                      "   |   On Carpet: " +
                      (info.player->isOnCarpet() ? "YES" : "NO"));
      stats.push_back("Hearts on screen: " + std::to_string(info.heartCount));
    }
    drawStatsBox(ROWS_START_Y + 4 * (ROW_HEIGHT + ROW_GAP) + 18.f, stats);
    break;
  }
  case 1: { // World & Boss
    drawRow(0, ua ? U"Вибір епізоду (< / >)" : U"Select Episode (< / >)",
            toUtf8(std::string("< ") + episodeName(state.selectedEpisode) + " >"));
    drawRow(1, ua ? U"Запустити вибраний епізод" : U"Launch Selected Episode",
            U"[Enter]");
    drawRow(2, ua ? U"Вибір катсцени (< / >)" : U"Select Cutscene (< / >)",
            toUtf8("< Cutscene " + std::to_string(state.selectedCutscene) + " >"));
    drawRow(3, ua ? U"Програти вибрану катсцену" : U"Play Selected Cutscene",
            U"[Enter]");
    drawRow(4, ua ? U"Час епізоду (< / > +-15с)" : U"Episode Time (< / > +-15s)",
            toUtf8("< " + fmtFloat(info.episodeTime, 0) + "s / " +
                   fmtFloat(info.episodeDuration, 0) + "s >"));
    drawRow(5, ua ? U"Заморозити таймери епізоду" : U"Freeze Episode Timers",
            state.freezeTimers ? U"ON" : U"OFF",
            state.freezeTimers ? sf::Color::Green : sf::Color::Red);
    drawRow(6, ua ? U"Миттєва перемога (Victory)" : U"Trigger Victory", U"[Enter]",
            sf::Color(120, 255, 120));
    drawRow(7, ua ? U"Програш / Вбити гравця" : U"Kill Player", U"[Enter]",
            sf::Color(255, 110, 110));
    drawRow(8, ua ? U"Фаза боса (< / > + Enter застосувати)"
                  : U"Boss Phase (< / > + Enter apply)",
            toUtf8(std::string("< ") + bossPhaseName(state.selectedBossPhase) + " >"));
    drawRow(9, ua ? U"Стан атаки боса (< / > + Enter застосувати)"
                  : U"Boss AttackState (< / > + Enter apply)",
            toUtf8(std::string("< ") + bossStateName(state.selectedBossState) + " >"));

    std::vector<std::string> stats;
    if (info.boss) {
      stats.push_back("Boss: " + std::string(info.boss->isAlive() ? "ALIVE" : "DEAD") +
                      " | HP: " + std::to_string(info.boss->getHealth()) + "/" +
                      std::to_string(info.boss->getMaxHP()) +
                      " | Phase: " + bossPhaseName(static_cast<int>(info.boss->getPhase())) +
                      " | State: " + bossStateName(static_cast<int>(info.boss->getAttackState())));
      stats.push_back("phaseTimer: " + fmtFloat(info.boss->getPhaseTimer()) +
                      "s | attackTimer: " + fmtFloat(info.boss->getAttackTimer()) +
                      "s | bounces: " + std::to_string(info.boss->getBounceCount()) + "/" +
                      std::to_string(info.boss->getBounceLimit()));
    }
    drawStatsBox(ROWS_START_Y + 10 * (ROW_HEIGHT + ROW_GAP) + 8.f, stats);
    break;
  }
  case 2: { // Spawner
    drawRow(0, ua ? U"Тип ворога (< / >)" : U"Enemy Type (< / >)",
            toUtf8(std::string("< ") + enemyTypeName(state.selectedEnemyType) + " >"));
    drawRow(1, ua ? U"Заспавнити зараз (незалежно від таймера)"
                  : U"Spawn Now (Ignores Episode Timer)",
            U"[Enter]", sf::Color(120, 255, 120));
    drawRow(2, ua ? U"Видалити всіх ворогів" : U"Clear All Enemies", U"[Enter]",
            sf::Color(255, 120, 120));
    drawRow(3, ua ? U"Автоспавн хвиль" : U"Auto Wave Spawn",
            state.autoWaveSpawn ? U"ON" : U"OFF",
            state.autoWaveSpawn ? sf::Color::Green : sf::Color::Red);

    drawStatsBox(ROWS_START_Y + 4 * (ROW_HEIGHT + ROW_GAP) + 18.f,
                 {"Active Enemies: " + std::to_string(info.enemyCount),
                  "Note: Single spawn gives default speed & direction toward player."});
    break;
  }
  case 3: { // Time & Physics
    drawRow(0, ua ? U"Швидкість часу timeScale (< / >)"
                  : U"Time Scale (< / >)",
            toUtf8("< " + fmtFloat(state.timeScale, 1) + "x >"));
    drawRow(1, ua ? U"Скинути timeScale на 1.0x" : U"Reset Time Scale (1.0x)",
            U"[Enter]");
    drawRow(2, ua ? U"Таймер розморожування після дебагу (< / >)"
                  : U"Debug Unfreeze Countdown (< / >)",
            toUtf8("< " + std::to_string(s.debugResumeDelay) + " s >"));
    drawRow(3, ua ? U"Показати хітбокси" : U"Show Hitboxes",
            s.showHitbox ? U"ON" : U"OFF",
            s.showHitbox ? sf::Color::Green : sf::Color::Red);
    drawRow(4, ua ? U"Показати FPS" : U"Show FPS", s.showFps ? U"ON" : U"OFF",
            s.showFps ? sf::Color::Green : sf::Color::Red);
    drawRow(5, ua ? U"Показати межі стін / safe zone"
                  : U"Show Arena Walls & Zones",
            state.showArenaWalls ? U"ON" : U"OFF",
            state.showArenaWalls ? sf::Color::Green : sf::Color::Red);

    drawStatsBox(ROWS_START_Y + 6 * (ROW_HEIGHT + ROW_GAP) + 18.f,
                 {std::string("State Before Debug: ") +
                      gameStateName(info.stateBeforeDebug),
                  std::string("Last Game State: ") +
                      gameStateName(info.lastGameState),
                  std::string("Active Input Mode: ") +
                      inputModeName(info.inputMode)});
    break;
  }
  case 4: { // Audio & IO
    const char *sndName =
        info.audio ? info.audio->getTestSoundName(
                         static_cast<size_t>(state.selectedSoundIndex))
                   : "-";
    drawRow(0, ua ? U"Музика (< / >)" : U"Music Volume (< / >)",
            toUtf8("< " + std::to_string(s.musicVolume) + "% >"));
    drawRow(1, ua ? U"Звуки / SFX (< / >)" : U"SFX Volume (< / >)",
            toUtf8("< " + std::to_string(s.sfxVolume) + "% >"));
    drawRow(2, ua ? U"Mute / Unmute Музики" : U"Mute / Unmute Music",
            s.musicVolume > 0 ? U"UNMUTED" : U"MUTED",
            s.musicVolume > 0 ? sf::Color::Green : sf::Color::Red);
    drawRow(3, ua ? U"Mute / Unmute SFX" : U"Mute / Unmute SFX",
            s.sfxVolume > 0 ? U"UNMUTED" : U"MUTED",
            s.sfxVolume > 0 ? sf::Color::Green : sf::Color::Red);
    drawRow(4, ua ? U"Звук для тесту (< / >)" : U"Test Sound (< / >)",
            toUtf8(std::string("< ") + sndName + " >"));
    drawRow(5, ua ? U"Програти вибраний звук" : U"Play Selected Sound",
            U"[Enter]", sf::Color(120, 255, 120));
    drawRow(6, ua ? U"Вібрація геймпада: Weak" : U"Gamepad Rumble: Weak",
            U"[Enter]");
    drawRow(7, ua ? U"Вібрація геймпада: Strong" : U"Gamepad Rumble: Strong",
            U"[Enter]");
    drawRow(8, ua ? U"Зупинити вібрацію" : U"Stop Rumble", U"[Enter]");
    break;
  }
  case 5: { // Console
    drawRow(0, ua ? U"Фільтр логів (< / >)" : U"Log Filter (< / >)",
            toUtf8(std::string("< ") + logFilterName(state.logFilter) + " >"));
    drawRow(1, ua ? U"Очистити консоль" : U"Clear Console", U"[Enter]");
    drawRow(2, ua ? U"Прокрутити вниз" : U"Scroll to Bottom", U"[Enter]");

    // Scrollable log box
    float topY = ROWS_START_Y + 3 * (ROW_HEIGHT + ROW_GAP) + 14.f;
    float x = PANEL_MARGIN_X + 36.f;
    float w = viewW - (PANEL_MARGIN_X + 36.f) * 2.f;
    float h = PANEL_TOP + PANEL_HEIGHT - topY - 24.f;

    sf::RectangleShape box({w, h});
    box.setPosition({x, topY});
    box.setFillColor(sf::Color(5, 8, 20, 240));
    box.setOutlineColor(sf::Color(90, 115, 175));
    box.setOutlineThickness(2.0f);
    window.draw(box);

    auto logs = getFilteredLogs(state.logFilter);
    constexpr float lineH = 26.0f;
    int maxLines = std::max(1, static_cast<int>((h - 24.f) / lineH));
    int total = static_cast<int>(logs.size());
    int endIdx = std::clamp(total - state.consoleScrollOffset, 0, total);
    int startIdx = std::max(0, endIdx - maxLines);

    float lineY = topY + 12.f;
    for (int i = startIdx; i < endIdx; ++i) {
      const auto &entry = logs[static_cast<size_t>(i)];
      sf::Color col = sf::Color::White;
      const char *prefix = "[INFO] ";
      if (entry.level == LogLevel::Warn) {
        col = sf::Color(255, 220, 80);
        prefix = "[WARN] ";
      } else if (entry.level == LogLevel::Error) {
        col = sf::Color(255, 95, 95);
        prefix = "[ERROR] ";
      }

      sf::Text lt(fontEN);
      lt.setCharacterSize(19);
      lt.setFillColor(col);
      std::string text = std::string(prefix) + entry.message;
      if (text.size() > 130)
        text = text.substr(0, 127) + "...";
      lt.setString(toUtf8(text));
      lt.setPosition({x + 16.f, lineY});
      window.draw(lt);
      lineY += lineH;
    }

    if (logs.empty()) {
      sf::Text empty(font);
      empty.setCharacterSize(22);
      empty.setFillColor(sf::Color(150, 160, 185));
      empty.setString(ua ? U"(Логів ще немає)" : U"(No log entries yet)");
      empty.setPosition({x + 20.f, topY + 20.f});
      window.draw(empty);
    }

    // Small scroll indicator
    sf::Text scrollInfo(fontEN);
    scrollInfo.setCharacterSize(18);
    scrollInfo.setFillColor(sf::Color(150, 175, 220));
    scrollInfo.setString(
        "Entries: " + std::to_string(total) + "  |  Scroll: " +
        std::to_string(state.consoleScrollOffset) + "  (Mouse wheel / R-Stick)");
    scrollInfo.setPosition({x + w - 420.f, topY + h - 26.f});
    window.draw(scrollInfo);
    break;
  }
  default:
    break;
  }
}
