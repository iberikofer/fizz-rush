#include "core/Game.hpp"
#include "core/InputManager.hpp"
#include "core/Logger.hpp"
#include "gameplay/CollisionSystem.hpp"
#include "gameplay/EnemySpawner.hpp"
#include "ui/Screens.hpp"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <string>

namespace {
constexpr float VW = DisplayConfig::VIRTUAL_WIDTH;
constexpr float VH = DisplayConfig::VIRTUAL_HEIGHT;
constexpr size_t MAX_ACTIVE_HEARTS = 2;
constexpr float HEART_INTERVAL_EASY = 18.0f;
constexpr float HEART_INTERVAL_NORMAL = 20.0f;
constexpr float HEART_INTERVAL_HARD = 12.0f;
} // namespace

Game::Game()
    : m_loadingText(m_loadingFont), m_fpsText(m_fpsFont),
      m_fpsErrorRect({100.f, 100.f}), m_bgSprite(m_bgTexture),
      m_menu(VW, VH), m_player(VW, VH) {
  m_gameSettings.loadFromFile("settings.ini");
  createWindowFromSettings();
  updateLetterboxView();
  applyVSync();

  m_gameWindow.requestFocus();
  m_gameWindow.clear(sf::Color::Black);
  m_gameWindow.display();

  if (!m_loadingFont.openFromFile("assets/fonts/Lilita_One.ttf"))
    Logger::error("Lilita_One.ttf load error!");
  if (!m_loadingFontUA.openFromFile("assets/fonts/Russo_One.ttf"))
    Logger::error("Russo_One.ttf load error!");

  m_loadingText.setFont(m_gameSettings.ukrainianLanguage ? m_loadingFontUA
                                                         : m_loadingFont);
  m_loadingText.setString(m_gameSettings.ukrainianLanguage
                              ? U"ЗАВАНТАЖЕННЯ... =)"
                              : U"LOADING... =)");
  m_loadingText.setCharacterSize(m_gameSettings.ukrainianLanguage ? 120 : 175);
  m_loadingText.setFillColor(sf::Color::White);
  sf::FloatRect loadingBounds = m_loadingText.getLocalBounds();
  m_loadingText.setOrigin(
      {loadingBounds.position.x + loadingBounds.size.x / 2.0f,
       loadingBounds.position.y + loadingBounds.size.y / 2.0f});
  m_loadingText.setPosition({VW / 2.0f, VH / 2.0f});

  m_audio.loadLoadingAssets();
  m_audio.applySettings(m_gameSettings, false);
  m_audio.gameLoadingSound().play();

  m_gameWindow.clear(sf::Color::Black);
  m_gameWindow.setView(m_gameView);
  m_gameWindow.draw(m_loadingText);
  m_gameWindow.display();
  std::srand(static_cast<unsigned int>(std::time(nullptr)));

  if (m_gameWindowIcon.loadFromFile("assets/images/app_icon.png"))
    m_gameWindow.setIcon(m_gameWindowIcon);
  else
    Logger::error("app_icon.png load error!");

  m_audio.loadAssets();

  if (!m_bgTexture.loadFromFile("assets/images/bg_episode_1.jpg"))
    Logger::error("bg_episode_1.jpg load error!");
  if (!m_heartPickupTexture.loadFromFile("assets/images/pickup_heart.png"))
    Logger::error("pickup_heart.png load error!");
  if (!m_enemyBarTexture.loadFromFile("assets/images/enemy_bar_1.png"))
    Logger::error("enemy_bar_1.png load error!");
  if (!m_enemyBar2Texture.loadFromFile("assets/images/enemy_bar_2.png"))
    Logger::error("enemy_bar_2.png load error!");

  for (int i = 1; i <= 5; ++i) {
    sf::Texture tempTexture;
    std::string path = "assets/images/enemy_can_" + std::to_string(i) + ".png";
    if (tempTexture.loadFromFile(path))
      m_enemyCanTextures.push_back(tempTexture);
    else
      Logger::error(path + " load error!");
  }

  if (!m_enemyBoxTexture.loadFromFile("assets/images/enemy_box_1.png"))
    Logger::error("enemy_box_1.png load error!");
  if (!m_enemyCookieTexture.loadFromFile(
          "assets/images/enemy_box_1_particle.png"))
    Logger::error("enemy_box_1_particle.png load error!");
  if (!m_enemyHand1Texture.loadFromFile("assets/images/enemy_hand_1.png"))
    Logger::error("enemy_hand_1.png load error!");
  if (!m_enemyHand2Texture.loadFromFile("assets/images/enemy_hand_2.png"))
    Logger::error("enemy_hand_2.png load error!");

  m_bgSprite.setTexture(m_bgTexture, true);
  updateBackgroundScale();

  m_startPosX = VW / 2.0f + 103.5f;
  m_startPosY = VH / 2.0f - 185.0f;

  m_fpsText.setCharacterSize(40);
  m_fpsText.setFillColor(sf::Color(255, 220, 0));
  m_fpsText.setOutlineColor(sf::Color(150, 100, 0));
  m_fpsText.setOutlineThickness(4.0f);
  if (m_fpsFont.openFromFile("assets/fonts/Nabla.ttf")) {
    m_fpsFontIsLoaded = true;
    m_fpsText.setPosition({VW - m_fpsMargin - 10.0f, 5.0f});
    m_fpsText.setString("FPS: -");
  } else {
    Logger::error("Nabla.ttf load error!");
    m_fpsFontIsLoaded = false;
  }
  m_fpsErrorRect.setFillColor(sf::Color::Red);
  m_fpsErrorRect.setPosition({VW - m_fpsMargin, 50.0f});

  m_player.loadAssets(m_startPosX, m_startPosY);
  m_boss.loadAssets();
  m_menu.loadAssets(VW, VH);

  m_currentGameState = GameState::MainMenu;
  m_lastGameState = GameState::MainMenu;
  m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                          m_lastGameState);
  setupEpisode(GameEpisode::VendingMachine);

  m_fadeRect.setSize({VW, VH});
  m_fadeRect.setFillColor(sf::Color(0, 0, 0, 255));
  m_fadeAlpha = 255.0f;
  m_isFadingIn = true;
  m_isFadingOut = false;

  applyAllVolumes();
  m_audio.updateMenuMusic(true, m_gameSettings.musicScale());
  m_gameClock.restart();
}

void Game::createWindowFromSettings() {
  sf::VideoMode desktopMode = sf::VideoMode::getDesktopMode();
  if (m_gameSettings.windowMode == WindowMode::Windowed) {
    m_gameWindow.create(desktopMode, m_gameWindowName, sf::Style::Default,
                        sf::State::Windowed);
    m_isFullscreen = false;
  } else if (m_gameSettings.windowMode == WindowMode::WindowedFull) {
    m_gameWindow.create(desktopMode, m_gameWindowName, sf::Style::None,
                        sf::State::Windowed);
    m_gameWindow.setPosition({0, 0});
    m_isFullscreen = false;
  } else {
    m_gameWindow.create(desktopMode, m_gameWindowName, sf::Style::None,
                        sf::State::Fullscreen);
    m_isFullscreen = true;
  }
  m_gameWindow.setKeyRepeatEnabled(false);
  if (m_gameWindowIcon.getSize().x > 0)
    m_gameWindow.setIcon(m_gameWindowIcon);
}

void Game::updateLetterboxView() {
  sf::Vector2u winSize = m_gameWindow.getSize();
  if (winSize.x == 0 || winSize.y == 0)
    return;

  float windowRatio =
      static_cast<float>(winSize.x) / static_cast<float>(winSize.y);
  float viewRatio = VW / VH;

  float sizeX = 1.0f;
  float sizeY = 1.0f;
  float posX = 0.0f;
  float posY = 0.0f;

  if (windowRatio > viewRatio) {
    sizeX = viewRatio / windowRatio;
    posX = (1.0f - sizeX) * 0.5f;
  } else if (windowRatio < viewRatio) {
    sizeY = windowRatio / viewRatio;
    posY = (1.0f - sizeY) * 0.5f;
  }

  m_gameView.setSize({VW, VH});
  m_gameView.setCenter({VW * 0.5f, VH * 0.5f});
  m_gameView.setViewport(sf::FloatRect({posX, posY}, {sizeX, sizeY}));
}

void Game::applyVSync() {
  if (m_gameSettings.VSync) {
    m_gameWindow.setVerticalSyncEnabled(true);
    m_gameWindow.setFramerateLimit(0);
  } else {
    m_gameWindow.setVerticalSyncEnabled(false);
    m_gameWindow.setFramerateLimit(120);
  }
}

void Game::updateBackgroundScale() {
  sf::Vector2u texSize = m_bgTexture.getSize();
  if (texSize.x == 0 || texSize.y == 0)
    return;
  m_bgSprite.setScale(
      {VW / static_cast<float>(texSize.x), VH / static_cast<float>(texSize.y)});
}

void Game::applyAllVolumes() {
  float sfx = m_gameSettings.sfxScale();
  m_audio.applySettings(m_gameSettings, m_isPlayerDying);
  m_player.updateSfxVolume(sfx);
  m_boss.updateSfxVolume(sfx);
  m_videoPlayer.setVolume(m_gameSettings.musicScale());

  bool menuMusicActive =
      (m_currentGameState == GameState::MainMenu ||
       (m_currentGameState == GameState::Settings &&
        m_stateBeforeSettings == GameState::MainMenu) ||
       (m_currentGameState == GameState::Controls &&
        m_stateBeforeSettings == GameState::MainMenu));
  bool winMusicActive =
      (m_currentEpisode == GameEpisode::BossFight &&
       m_boss.getPhase() == BossPhase::Death) ||
      (m_currentGameState == GameState::EpisodeTransition &&
       m_nextEpisode == GameEpisode::Victory);

  if (m_currentGameState == GameState::Paused ||
      m_currentGameState == GameState::Cutscene) {
    m_audio.muteEpisodeMusic();
  } else {
    m_audio.applyMusicVolume(m_gameSettings.musicScale(), m_currentEpisode,
                             menuMusicActive, winMusicActive);
  }
}

void Game::pauseGameplayAudio() {
  m_audio.muteEpisodeMusic();
  m_player.stopSound();
  m_boss.stopSound();
  m_audio.pauseStoryTypewriter();
  if (m_currentGameState == GameState::Cutscene || m_videoPlayer.isOpen())
    m_videoPlayer.pause();
  if (m_isPlayerDying)
    m_audio.pauseDeathAudio();
}

void Game::resumeGameplayAudio() {
  if (m_currentGameState == GameState::Playing)
    m_audio.resumeEpisodeMusic(m_currentEpisode, m_gameSettings.musicScale());
  else if (m_currentGameState == GameState::Cutscene)
    m_videoPlayer.resume();

  if (m_isPlayerDying)
    m_audio.resumeDeathAudio();
}

void Game::beginResumeCountdown(float seconds) {
  if (seconds <= 0.0f) {
    m_resumeCountdownTimer = 0.0f;
    resumeGameplayAudio();
    return;
  }
  m_resumeCountdownTimer = seconds;
  m_accumulator = 0.0f;
}

void Game::openDebugPanel() {
  if (!m_gameSettings.devMode || m_currentGameState == GameState::DebugPanel)
    return;

  m_stateBeforeDebug = m_currentGameState;
  m_debugState.selectedEpisode = static_cast<int>(m_currentEpisode);
  m_debugState.selectedBossPhase = static_cast<int>(m_boss.getPhase());
  m_debugState.selectedBossState = static_cast<int>(m_boss.getAttackState());
  m_resumeCountdownTimer = 0.0f;

  pauseGameplayAudio();
  m_currentGameState = GameState::DebugPanel;
  m_debugPanel.resetFocus();
  m_gameWindow.setMouseCursorVisible(true);
}

void Game::closeDebugPanel(bool allowCountdown) {
  if (m_currentGameState != GameState::DebugPanel)
    return;

  m_currentGameState = m_stateBeforeDebug;
  if (m_currentGameState == GameState::Playing && allowCountdown) {
    beginResumeCountdown(static_cast<float>(m_gameSettings.debugResumeDelay));
  } else {
    resumeGameplayAudio();
  }
}

DebugViewInfo Game::buildDebugViewInfo() {
  DebugViewInfo info;
  info.settings = &m_gameSettings;
  info.player = &m_player;
  info.boss = &m_boss;
  info.audio = &m_audio;
  info.currentEpisode = m_currentEpisode;
  info.stateBeforeDebug = m_stateBeforeDebug;
  info.lastGameState = m_lastGameState;
  info.inputMode = m_inputMode;
  info.episodeTime = m_currentEpisodeTime;
  info.episodeDuration = m_episodeDuration;
  info.enemyCount = m_enemies.size();
  info.heartCount = m_hearts.size();
  return info;
}

DebugCallbacks Game::buildDebugCallbacks() {
  DebugCallbacks cb;
  cb.saveSettings = [this]() { m_gameSettings.saveToFile("settings.ini"); };
  cb.applyVolumes = [this]() { applyAllVolumes(); };
  cb.spawnHeartNearby = [this]() { spawnHeartNearby(); };
  cb.startEpisode = [this](GameEpisode ep) {
    m_resumeCountdownTimer = 0.0f;
    m_isPlayerDying = false;
    m_videoPlayer.stop();
    m_isStoryActive = false;
    if (ep == GameEpisode::Victory) {
      startTransition(GameEpisode::Victory);
    } else {
      setupEpisode(ep);
      m_currentGameState = GameState::Playing;
      m_stateBeforeDebug = GameState::Playing;
      m_audio.updateMenuMusic(false, 0.0f);
      applyAllVolumes();
    }
  };
  cb.playCutscene = [this](int num) {
    m_resumeCountdownTimer = 0.0f;
    m_isStoryActive = false;
    startCutscene(num);
  };
  cb.setEpisodeTime = [this](float t) {
    m_currentEpisodeTime = std::clamp(t, 0.0f, m_episodeDuration);
  };
  cb.triggerWin = [this]() {
    m_resumeCountdownTimer = 0.0f;
    m_videoPlayer.stop();
    m_isStoryActive = false;
    startTransition(GameEpisode::Victory);
  };
  cb.killPlayer = [this]() {
    m_resumeCountdownTimer = 0.0f;
    m_player.setGodMode(false);
    m_player.setHealth(0);
    m_currentGameState = GameState::Playing;
    m_stateBeforeDebug = GameState::Playing;
    triggerPlayerDeath();
  };
  cb.forceBossState = [this](BossPhase phase, AttackState state) {
    if (m_currentEpisode != GameEpisode::BossFight) {
      setupEpisode(GameEpisode::BossFight);
      m_currentGameState = GameState::DebugPanel;
      m_stateBeforeDebug = GameState::Playing;
    }
    m_boss.forceState(phase, state, VW, VH, m_gameSettings);
  };
  cb.spawnEnemy = [this](Type type) {
    SpawnerAssets assets{&m_enemyCanTextures,  &m_enemyBarTexture,
                         &m_enemyBar2Texture,  &m_enemyBoxTexture,
                         &m_enemyCookieTexture, &m_enemyHand1Texture,
                         &m_enemyHand2Texture};
    EnemySpawner::spawnSingle(type, m_gameSettings.gameDifficulty, VW, VH,
                              m_machineLeftWall, m_machineRightWall,
                              m_player.getPosition(), assets, m_enemies);
  };
  cb.clearEnemies = [this]() { m_enemies.clear(); };
  cb.testRumble = [this](float left, float right) {
    InputManager::setVibration(left, right);
    m_rumbleTimer = (left > 0.f || right > 0.f) ? 0.5f : 0.0f;
  };
  return cb;
}

void Game::adjustFocusedSlider(int delta) {
  int idx = m_menu.getFocusedButtonIndex();
  if (idx == 4) {
    int oldVol = m_gameSettings.musicVolume;
    m_gameSettings.setMusicVolume(oldVol + delta);
    if (m_gameSettings.musicVolume != oldVol) {
      applyAllVolumes();
      m_menu.refreshSliders(m_gameSettings);
      m_audio.menuSwitchSound().play();
      m_sliderDirtySave = true;
    }
  } else if (idx == 5) {
    int oldVol = m_gameSettings.sfxVolume;
    m_gameSettings.setSfxVolume(oldVol + delta);
    if (m_gameSettings.sfxVolume != oldVol) {
      applyAllVolumes();
      m_menu.refreshSliders(m_gameSettings);
      m_audio.menuSwitchSound().play();
      m_sliderDirtySave = true;
    }
  }
}

void Game::run() {
  m_gameWindow.requestFocus();
  while (m_gameWindow.isOpen()) {
    sf::Time rawDt = m_gameClock.restart();
    float frameDt = std::min(rawDt.asSeconds(), DisplayConfig::MAX_FRAME_DT);

    m_fpsUpdateTimer += rawDt.asSeconds();
    if (m_fpsUpdateTimer >= 0.3f) {
      if (m_fpsFontIsLoaded && rawDt.asSeconds() > 0.0f) {
        int fps = static_cast<int>(1.0f / rawDt.asSeconds());
        m_fpsText.setString("FPS: " + std::to_string(fps));
      }
      m_fpsUpdateTimer = 0.0f;
    }

    processEvents();
    updateGamepadNavigation(frameDt);
    updateSliderRepeat(frameDt);
    updateUI(frameDt);

    // Fixed-timestep simulation (60 Hz) keeps boss homing/rotation identical at any FPS
    if (m_currentGameState == GameState::Playing && m_resumeCountdownTimer <= 0.0f) {
      m_accumulator += frameDt * m_debugState.timeScale;
      while (m_accumulator >= DisplayConfig::FIXED_DT) {
        fixedUpdate(sf::seconds(DisplayConfig::FIXED_DT));
        m_accumulator -= DisplayConfig::FIXED_DT;
      }
    } else if (m_currentGameState != GameState::DebugPanel &&
               m_currentGameState != GameState::Paused &&
               m_resumeCountdownTimer <= 0.0f) {
      m_accumulator += frameDt;
      while (m_accumulator >= DisplayConfig::FIXED_DT) {
        fixedUpdate(sf::seconds(DisplayConfig::FIXED_DT));
        m_accumulator -= DisplayConfig::FIXED_DT;
      }
    }

    render();
  }

  m_videoPlayer.stop();
}

void Game::processEvents() {
  while (const std::optional event = m_gameWindow.pollEvent()) {
    if (event->is<sf::Event::Closed>()) {
      m_gameWindow.close();
      continue;
    }

    if (const auto *resized = event->getIf<sf::Event::Resized>()) {
      if (resized->size.x < DisplayConfig::MIN_WINDOW_WIDTH ||
          resized->size.y < DisplayConfig::MIN_WINDOW_HEIGHT) {
        m_gameWindow.setSize(
            {std::max(DisplayConfig::MIN_WINDOW_WIDTH, resized->size.x),
             std::max(DisplayConfig::MIN_WINDOW_HEIGHT, resized->size.y)});
      }
      updateLetterboxView();
      continue;
    }

    if (m_isFadingIn || m_isFadingOut)
      continue;

    if (const auto *wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
      if (m_currentGameState == GameState::DebugPanel &&
          m_debugPanel.getActiveTab() == 5) {
        int step = (wheel->delta > 0.f) ? 3 : -3;
        m_debugState.consoleScrollOffset =
            std::max(0, m_debugState.consoleScrollOffset + step);
      }
      continue;
    }

    if (const auto *mouseMoved = event->getIf<sf::Event::MouseMoved>()) {
      if (!m_gameWindow.hasFocus())
        continue;

      if (m_currentGameState == GameState::DebugPanel) {
        sf::Vector2f worldPos =
            m_gameWindow.mapPixelToCoords(mouseMoved->position, m_gameView);
        m_debugPanel.handleMouseMove(worldPos.x, worldPos.y,
                                     buildDebugViewInfo());
        continue;
      }

      sf::Vector2i newPos(mouseMoved->position.x, mouseMoved->position.y);
      int dx = newPos.x - m_lastMousePos.x;
      int dy = newPos.y - m_lastMousePos.y;
      float dist = std::sqrt(static_cast<float>(dx * dx + dy * dy));
      if (dist >= 4.f && m_mouseSwitchCooldown <= 0.f &&
          m_inputMode != InputMode::Mouse) {
        m_inputMode = InputMode::Mouse;
        m_menu.setInputMode(InputMode::Mouse);
        m_gameWindow.setMouseCursorVisible(true);
        sf::Vector2f focused = m_menu.getButtonPosition(
            m_menu.getFocusedButtonIndex(), m_currentGameState);
        sf::Mouse::setPosition(
            m_gameWindow.mapCoordsToPixel(focused, m_gameView), m_gameWindow);
      }
      m_lastMousePos = newPos;

      sf::Vector2f worldPos =
          m_gameWindow.mapPixelToCoords(mouseMoved->position, m_gameView);
      if (m_menu.isDraggingSlider()) {
        if (m_menu.updateSliderDrag(worldPos.x, m_gameSettings)) {
          applyAllVolumes();
          m_sliderDirtySave = true;
        }
      } else {
        m_menu.updateMouseHover(worldPos.x, worldPos.y, m_currentGameState);
      }
    } else if (const auto *mouseClick =
                   event->getIf<sf::Event::MouseButtonPressed>()) {
      m_gameWindow.requestFocus();
      if (!m_gameWindow.hasFocus())
        continue;
      if (mouseClick->button != sf::Mouse::Button::Left)
        continue;

      if (m_inputMode != InputMode::Mouse) {
        m_inputMode = InputMode::Mouse;
        m_menu.setInputMode(InputMode::Mouse);
        m_gameWindow.setMouseCursorVisible(true);
        m_mouseSwitchCooldown = 0.3f;
      }

      sf::Vector2f worldPos =
          m_gameWindow.mapPixelToCoords(mouseClick->position, m_gameView);
      if (m_currentGameState == GameState::DebugPanel) {
        m_debugPanel.handleMouseClick(worldPos.x, worldPos.y, m_debugState,
                                      m_gameSettings, buildDebugViewInfo(),
                                      buildDebugCallbacks());
        continue;
      }

      bool changedVolume = false;
      if (m_menu.tryStartSliderDrag(worldPos.x, worldPos.y, m_currentGameState,
                                    m_gameSettings, changedVolume)) {
        if (changedVolume) {
          applyAllVolumes();
          m_audio.menuSwitchSound().play();
          m_sliderDirtySave = true;
        }
        continue;
      }

      int clickType = m_menu.mouseClickPos(worldPos.x, worldPos.y,
                                           m_currentGameState, m_gameSettings);
      if (clickType > 0 && m_pendingMenuAction == -1) {
        m_pendingMenuAction = clickType;
        m_pendingMenuTimer = 0.15f;
        m_audio.menuButtonSound().play();
      }
    } else if (const auto *mouseRelease =
                   event->getIf<sf::Event::MouseButtonReleased>()) {
      if (mouseRelease->button == sf::Mouse::Button::Left &&
          m_menu.isDraggingSlider()) {
        m_menu.endSliderDrag();
        if (m_sliderDirtySave) {
          m_gameSettings.saveToFile("settings.ini");
          m_sliderDirtySave = false;
        }
      }
    } else if (const auto *keyPressed = event->getIf<sf::Event::KeyPressed>()) {
      if (!m_gameWindow.hasFocus())
        continue;

      if (keyPressed->code == sf::Keyboard::Key::F12 &&
          m_gameSettings.devMode) {
        if (m_currentGameState == GameState::DebugPanel)
          closeDebugPanel(true);
        else
          openDebugPanel();
        continue;
      }

      if (m_currentGameState == GameState::DebugPanel) {
        auto info = buildDebugViewInfo();
        auto cb = buildDebugCallbacks();
        if (keyPressed->code == sf::Keyboard::Key::Escape) {
          closeDebugPanel(true);
        } else if (keyPressed->code == sf::Keyboard::Key::Tab ||
                   keyPressed->code == sf::Keyboard::Key::E) {
          bool shift = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) ||
                       sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RShift);
          m_debugPanel.switchTab(shift ? -1 : 1);
        } else if (keyPressed->code == sf::Keyboard::Key::Q) {
          m_debugPanel.switchTab(-1);
        } else if (keyPressed->code == sf::Keyboard::Key::Up ||
                   keyPressed->code == sf::Keyboard::Key::W) {
          m_debugPanel.moveVertical(-1, info);
        } else if (keyPressed->code == sf::Keyboard::Key::Down ||
                   keyPressed->code == sf::Keyboard::Key::S) {
          m_debugPanel.moveVertical(1, info);
        } else if (keyPressed->code == sf::Keyboard::Key::Left ||
                   keyPressed->code == sf::Keyboard::Key::A) {
          m_debugPanel.adjustHorizontal(-1, m_debugState, m_gameSettings, info,
                                        cb);
        } else if (keyPressed->code == sf::Keyboard::Key::Right ||
                   keyPressed->code == sf::Keyboard::Key::D) {
          m_debugPanel.adjustHorizontal(1, m_debugState, m_gameSettings, info,
                                        cb);
        } else if (keyPressed->code == sf::Keyboard::Key::Enter) {
          m_debugPanel.activateFocused(m_debugState, m_gameSettings, info, cb);
        } else if (keyPressed->code == sf::Keyboard::Key::PageUp &&
                   m_debugPanel.getActiveTab() == 5) {
          m_debugState.consoleScrollOffset += 8;
        } else if (keyPressed->code == sf::Keyboard::Key::PageDown &&
                   m_debugPanel.getActiveTab() == 5) {
          m_debugState.consoleScrollOffset =
              std::max(0, m_debugState.consoleScrollOffset - 8);
        }
        continue;
      }

      bool isNavKey = (keyPressed->code == sf::Keyboard::Key::Up ||
                       keyPressed->code == sf::Keyboard::Key::Down ||
                       keyPressed->code == sf::Keyboard::Key::Left ||
                       keyPressed->code == sf::Keyboard::Key::Right ||
                       keyPressed->code == sf::Keyboard::Key::W ||
                       keyPressed->code == sf::Keyboard::Key::A ||
                       keyPressed->code == sf::Keyboard::Key::S ||
                       keyPressed->code == sf::Keyboard::Key::D ||
                       keyPressed->code == sf::Keyboard::Key::Q ||
                       keyPressed->code == sf::Keyboard::Key::E);
      if (isNavKey && m_inputMode != InputMode::Keyboard) {
        m_inputMode = InputMode::Keyboard;
        m_menu.setInputMode(InputMode::Keyboard);
        m_gameWindow.setMouseCursorVisible(false);
        sf::Vector2u sz = m_gameWindow.getSize();
        sf::Mouse::setPosition({static_cast<int>(sz.x), static_cast<int>(sz.y)},
                               m_gameWindow);
        m_mouseSwitchCooldown = 0.3f;
        m_menu.syncFocusFromHover(m_currentGameState);
      }

      bool isMenuScreen = (m_currentGameState == GameState::MainMenu ||
                           m_currentGameState == GameState::Paused ||
                           m_currentGameState == GameState::Settings ||
                           m_currentGameState == GameState::Controls ||
                           m_currentGameState == GameState::GameOver);

      if (isMenuScreen && m_pendingMenuAction == -1) {
        if (keyPressed->code == sf::Keyboard::Key::Up ||
            keyPressed->code == sf::Keyboard::Key::W) {
          m_menu.moveFocus2D(0, -1, m_currentGameState);
        } else if (keyPressed->code == sf::Keyboard::Key::Down ||
                   keyPressed->code == sf::Keyboard::Key::S) {
          m_menu.moveFocus2D(0, 1, m_currentGameState);
        } else if (keyPressed->code == sf::Keyboard::Key::Q ||
                   keyPressed->code == sf::Keyboard::Key::E) {
          if (m_currentGameState == GameState::Settings)
            m_menu.switchSettingsColumn();
        } else if (keyPressed->code == sf::Keyboard::Key::Left ||
                   keyPressed->code == sf::Keyboard::Key::A) {
          if (m_menu.isFocusedSlider(m_currentGameState)) {
            adjustFocusedSlider(-5);
            m_sliderRepeatTimer = 0.25f;
          } else if (m_currentGameState == GameState::Settings ||
                     m_currentGameState == GameState::GameOver) {
            m_menu.moveFocus2D(-1, 0, m_currentGameState);
          }
        } else if (keyPressed->code == sf::Keyboard::Key::Right ||
                   keyPressed->code == sf::Keyboard::Key::D) {
          if (m_menu.isFocusedSlider(m_currentGameState)) {
            adjustFocusedSlider(5);
            m_sliderRepeatTimer = 0.25f;
          } else if (m_currentGameState == GameState::Settings ||
                     m_currentGameState == GameState::GameOver) {
            m_menu.moveFocus2D(1, 0, m_currentGameState);
          }
        }
      }

      if (keyPressed->code == sf::Keyboard::Key::Escape) {
        if (m_currentGameState == GameState::Playing ||
            m_currentGameState == GameState::StoryScreen ||
            m_currentGameState == GameState::Cutscene) {
          m_resumeCountdownTimer = 0.0f;
          m_lastGameState = m_currentGameState;
          m_currentGameState = GameState::Paused;
          m_menu.resetFocus(GameState::Paused);
          m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                                  m_lastGameState);
          pauseGameplayAudio();
        } else if (m_currentGameState == GameState::Paused) {
          m_currentGameState = m_lastGameState;
          m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                                  m_lastGameState);
          if (m_currentGameState == GameState::Playing)
            beginResumeCountdown(3.0f);
          else
            resumeGameplayAudio();
        } else if (m_currentGameState == GameState::Settings) {
          if (m_sliderDirtySave) {
            m_gameSettings.saveToFile("settings.ini");
            m_sliderDirtySave = false;
          }
          m_currentGameState = m_stateBeforeSettings;
          m_menu.resetFocus(m_currentGameState);
          m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                                  m_stateBeforeSettings);
        } else if (m_currentGameState == GameState::Controls) {
          m_currentGameState = GameState::Settings;
          m_menu.resetFocus(GameState::Settings);
          m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                                  m_stateBeforeSettings);
        } else if (m_currentGameState == GameState::GameOver ||
                   m_currentGameState == GameState::Disclaimer) {
          startFadeOutToMenu();
        }
      }

      if (keyPressed->code == sf::Keyboard::Key::Enter) {
        if (m_currentGameState == GameState::EpisodeTransition &&
            m_nextEpisode == GameEpisode::Victory) {
          m_audio.winMusic().stop();
          startCutscene(4);
        } else if (m_currentGameState == GameState::Disclaimer &&
                   !m_isFadingOut) {
          m_isFadingOut = true;
          m_fadeAlpha = 0.0f;
          m_goToMenuAfterFade = false;
        } else if (m_currentGameState == GameState::StoryScreen &&
                   !m_isFadingOut) {
          if (!m_typewriterDone) {
            m_storyTextVisible = m_storyTextFull;
            m_typewriterDone = true;
            m_typewriterIndex = m_storyTextFull.getSize();
            m_audio.stopStoryTypewriter();
          } else {
            m_isFadingOut = true;
            m_fadeAlpha = 0.0f;
            m_goToMenuAfterFade = false;
          }
        } else if (isMenuScreen) {
          int action = m_menu.getFocusedButtonClickType(m_currentGameState);
          if (action > 0 && m_pendingMenuAction == -1) {
            m_pendingMenuAction = action;
            m_pendingMenuTimer = 0.15f;
            m_audio.menuButtonSound().play();
          }
        }
      }

      if (keyPressed->code == sf::Keyboard::Key::F11) {
        m_isFullscreen = !m_isFullscreen;
        if (m_isFullscreen) {
          m_gameWindow.create(sf::VideoMode::getDesktopMode(), m_gameWindowName,
                              sf::Style::None, sf::State::Fullscreen);
          m_gameSettings.windowMode = WindowMode::Fullscreen;
        } else {
          m_gameWindow.create(sf::VideoMode::getDesktopMode(), m_gameWindowName,
                              sf::Style::Default, sf::State::Windowed);
          m_gameWindow.setPosition({0, 0});
          m_gameSettings.windowMode = WindowMode::Windowed;
        }
        m_gameWindow.setKeyRepeatEnabled(false);
        applyVSync();
        if (m_gameWindowIcon.getSize().x > 0)
          m_gameWindow.setIcon(m_gameWindowIcon);
        updateLetterboxView();
        m_gameSettings.saveToFile("settings.ini");
      }
    } else if (const auto *joyBtn =
                   event->getIf<sf::Event::JoystickButtonPressed>()) {
      if (!m_gameWindow.hasFocus())
        continue;
      if (m_inputMode != InputMode::Gamepad) {
        m_inputMode = InputMode::Gamepad;
        m_menu.setInputMode(InputMode::Gamepad);
        m_gameWindow.setMouseCursorVisible(false);
        sf::Vector2u sz = m_gameWindow.getSize();
        sf::Mouse::setPosition({static_cast<int>(sz.x), static_cast<int>(sz.y)},
                               m_gameWindow);
        m_mouseSwitchCooldown = 0.3f;
        m_menu.syncFocusFromHover(m_currentGameState);
      }

      PadBtn btn =
          InputManager::mapJoystickButtonToPadBtn(joyBtn->joystickId,
                                                  joyBtn->button);

      if (m_currentGameState == GameState::DebugPanel) {
        auto info = buildDebugViewInfo();
        auto cb = buildDebugCallbacks();
        if (btn == PadBtn::LB)
          m_debugPanel.switchTab(-1);
        else if (btn == PadBtn::RB)
          m_debugPanel.switchTab(1);
        else if (btn == PadBtn::A)
          m_debugPanel.activateFocused(m_debugState, m_gameSettings, info, cb);
        else if (btn == PadBtn::B)
          closeDebugPanel(true);
        continue;
      }

      if (btn == PadBtn::LB || btn == PadBtn::RB) {
        if (m_currentGameState == GameState::Settings)
          m_menu.switchSettingsColumn();
      } else if (btn == PadBtn::A) {
        if (m_currentGameState == GameState::EpisodeTransition &&
            m_nextEpisode == GameEpisode::Victory) {
          m_audio.winMusic().stop();
          startCutscene(4);
        } else if (m_currentGameState == GameState::Disclaimer &&
                   !m_isFadingOut) {
          m_isFadingOut = true;
          m_fadeAlpha = 0.0f;
          m_goToMenuAfterFade = false;
        } else if (m_currentGameState == GameState::StoryScreen &&
                   !m_isFadingOut) {
          if (!m_typewriterDone) {
            m_storyTextVisible = m_storyTextFull;
            m_typewriterDone = true;
            m_typewriterIndex = m_storyTextFull.getSize();
            m_audio.stopStoryTypewriter();
          } else {
            m_isFadingOut = true;
            m_fadeAlpha = 0.0f;
            m_goToMenuAfterFade = false;
          }
        } else {
          bool isMenuScreen = (m_currentGameState == GameState::MainMenu ||
                               m_currentGameState == GameState::Paused ||
                               m_currentGameState == GameState::Settings ||
                               m_currentGameState == GameState::Controls ||
                               m_currentGameState == GameState::GameOver);
          if (isMenuScreen) {
            int action = m_menu.getFocusedButtonClickType(m_currentGameState);
            if (action > 0 && m_pendingMenuAction == -1) {
              m_pendingMenuAction = action;
              m_pendingMenuTimer = 0.15f;
              m_audio.menuButtonSound().play();
            }
          }
        }
      } else if (btn == PadBtn::B) {
        if (m_currentGameState == GameState::Paused) {
          m_currentGameState = m_lastGameState;
          m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                                  m_lastGameState);
          if (m_currentGameState == GameState::Playing)
            beginResumeCountdown(3.0f);
          else
            resumeGameplayAudio();
        } else if (m_currentGameState == GameState::Settings) {
          if (m_sliderDirtySave) {
            m_gameSettings.saveToFile("settings.ini");
            m_sliderDirtySave = false;
          }
          m_currentGameState = m_stateBeforeSettings;
          m_menu.resetFocus(m_currentGameState);
          m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                                  m_stateBeforeSettings);
        } else if (m_currentGameState == GameState::Controls) {
          m_currentGameState = GameState::Settings;
          m_menu.resetFocus(GameState::Settings);
          m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                                  m_stateBeforeSettings);
        } else if (m_currentGameState == GameState::GameOver ||
                   m_currentGameState == GameState::Disclaimer) {
          startFadeOutToMenu();
        }
      } else if (btn == PadBtn::Start) {
        if (m_currentGameState == GameState::Playing ||
            m_currentGameState == GameState::StoryScreen ||
            m_currentGameState == GameState::Cutscene) {
          m_resumeCountdownTimer = 0.0f;
          m_lastGameState = m_currentGameState;
          m_currentGameState = GameState::Paused;
          m_menu.resetFocus(GameState::Paused);
          m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                                  m_lastGameState);
          pauseGameplayAudio();
        } else if (m_currentGameState == GameState::Paused) {
          m_currentGameState = m_lastGameState;
          m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                                  m_lastGameState);
          if (m_currentGameState == GameState::Playing)
            beginResumeCountdown(3.0f);
          else
            resumeGameplayAudio();
        }
      }
    } else if (event->is<sf::Event::FocusLost>()) {
      if (m_currentGameState == GameState::Playing ||
          m_currentGameState == GameState::StoryScreen ||
          m_currentGameState == GameState::Cutscene) {
        bool canPause = true;
        if (m_currentGameState == GameState::Playing &&
            m_currentEpisode == GameEpisode::BossFight &&
            m_boss.getPhase() == BossPhase::Death)
          canPause = false;

        if (canPause) {
          m_lastGameState = m_currentGameState;
          m_currentGameState = GameState::Paused;
          m_menu.resetFocus(GameState::Paused);
          m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                                  m_lastGameState);
          pauseGameplayAudio();
        }
      }
    } else if (event->is<sf::Event::FocusGained>()) {
      m_gameWindow.requestFocus();
      m_gameClock.restart();
    }
  }
}

void Game::updateGamepadNavigation(float frameDt) {
  if (!sf::Joystick::isConnected(0) || !m_gameWindow.hasFocus())
    return;

  // Gamepad/console shortcut: hold LB + RB + Select for 0.7s when devMode=1
  if (m_gameSettings.devMode) {
    bool combo = InputManager::isPadButtonPressed(0, PadBtn::LB) &&
                 InputManager::isPadButtonPressed(0, PadBtn::RB) &&
                 InputManager::isPadButtonPressed(0, PadBtn::Select);
    if (combo) {
      m_debugComboHoldTimer += frameDt;
      if (m_debugComboHoldTimer >= 0.7f && !m_debugComboFired) {
        m_debugComboFired = true;
        if (m_currentGameState == GameState::DebugPanel)
          closeDebugPanel(true);
        else
          openDebugPanel();
      }
    } else {
      m_debugComboHoldTimer = 0.0f;
      m_debugComboFired = false;
    }
  }

  float stickY = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::Y);
  float stickX = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::X);
  float povY = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::PovY);
  float povX = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::PovX);
  constexpr float deadzone = 20.f;

  bool navUp = (stickY < -deadzone) || (povY > deadzone);
  bool navDown = (stickY > deadzone) || (povY < -deadzone);
  bool navLeft = (stickX < -deadzone) || (povX < -deadzone);
  bool navRight = (stickX > deadzone) || (povX > deadzone);
  bool anyNav = navUp || navDown || navLeft || navRight;

  if (m_currentGameState == GameState::DebugPanel) {
    // Console scroll with right stick (V axis on Xbox, R on some pads)
    if (m_debugPanel.getActiveTab() == 5) {
      float ry = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::V);
      if (std::abs(ry) < deadzone)
        ry = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::R);
      if (std::abs(ry) > deadzone) {
        m_consoleScrollTimer += frameDt;
        if (m_consoleScrollTimer >= 0.08f) {
          m_consoleScrollTimer = 0.0f;
          m_debugState.consoleScrollOffset =
              std::max(0, m_debugState.consoleScrollOffset + (ry < 0 ? 1 : -1));
        }
      }
    }

    m_stickNavTimer += frameDt;
    if (anyNav && m_stickNavTimer >= 0.16f) {
      m_stickNavTimer = 0.0f;
      auto info = buildDebugViewInfo();
      auto cb = buildDebugCallbacks();
      if (navUp)
        m_debugPanel.moveVertical(-1, info);
      else if (navDown)
        m_debugPanel.moveVertical(1, info);
      else if (navLeft)
        m_debugPanel.adjustHorizontal(-1, m_debugState, m_gameSettings, info,
                                      cb);
      else if (navRight)
        m_debugPanel.adjustHorizontal(1, m_debugState, m_gameSettings, info,
                                      cb);
    }
    if (!anyNav)
      m_stickNavTimer = 0.16f;
    return;
  }

  bool isMenuActiveForNav = (m_currentGameState == GameState::MainMenu ||
                             m_currentGameState == GameState::Paused ||
                             m_currentGameState == GameState::Settings ||
                             m_currentGameState == GameState::Controls ||
                             m_currentGameState == GameState::GameOver);
  if (!isMenuActiveForNav)
    return;

  if (anyNav && m_inputMode != InputMode::Gamepad) {
    m_inputMode = InputMode::Gamepad;
    m_menu.setInputMode(InputMode::Gamepad);
    m_gameWindow.setMouseCursorVisible(false);
    sf::Vector2u sz = m_gameWindow.getSize();
    sf::Mouse::setPosition({static_cast<int>(sz.x), static_cast<int>(sz.y)},
                           m_gameWindow);
    m_mouseSwitchCooldown = 0.3f;
    m_menu.syncFocusFromHover(m_currentGameState);
  }

  m_stickNavTimer += frameDt;
  float repeatDelay = m_menu.isFocusedSlider(m_currentGameState) && (navLeft || navRight)
                          ? 0.09f
                          : 0.2f;
  if (anyNav && m_stickNavTimer >= repeatDelay && m_pendingMenuAction == -1) {
    m_stickNavTimer = 0.f;
    if (navUp) {
      m_menu.moveFocus2D(0, -1, m_currentGameState);
    } else if (navDown) {
      m_menu.moveFocus2D(0, 1, m_currentGameState);
    } else if (navLeft) {
      if (m_menu.isFocusedSlider(m_currentGameState))
        adjustFocusedSlider(-5);
      else if (m_currentGameState == GameState::Settings ||
               m_currentGameState == GameState::GameOver)
        m_menu.moveFocus2D(-1, 0, m_currentGameState);
    } else if (navRight) {
      if (m_menu.isFocusedSlider(m_currentGameState))
        adjustFocusedSlider(5);
      else if (m_currentGameState == GameState::Settings ||
               m_currentGameState == GameState::GameOver)
        m_menu.moveFocus2D(1, 0, m_currentGameState);
    }
  }
  if (!anyNav)
    m_stickNavTimer = repeatDelay;
}

void Game::updateSliderRepeat(float frameDt) {
  if (!m_menu.isFocusedSlider(m_currentGameState) || !m_gameWindow.hasFocus() ||
      m_inputMode != InputMode::Keyboard)
    return;

  bool leftHeld = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) ||
                  sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A);
  bool rightHeld = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) ||
                   sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D);

  if (leftHeld == rightHeld) {
    m_sliderRepeatTimer = 0.0f;
    if (m_sliderDirtySave && !m_menu.isDraggingSlider()) {
      m_gameSettings.saveToFile("settings.ini");
      m_sliderDirtySave = false;
    }
    return;
  }

  m_sliderRepeatTimer -= frameDt;
  if (m_sliderRepeatTimer <= 0.0f) {
    m_sliderRepeatTimer = 0.08f;
    adjustFocusedSlider(rightHeld ? 5 : -5);
  }
}

void Game::updateUI(float frameDt) {
  m_uiPulseTime += frameDt;

  if (m_resumeCountdownTimer > 0.0f &&
      m_currentGameState == GameState::Playing) {
    m_resumeCountdownTimer -= frameDt;
    if (m_resumeCountdownTimer <= 0.0f) {
      m_resumeCountdownTimer = 0.0f;
      resumeGameplayAudio();
    }
  }

  if (m_mouseSwitchCooldown > 0.f)
    m_mouseSwitchCooldown -= frameDt;

  if (m_pendingMenuAction != -1) {
    m_pendingMenuTimer -= frameDt;
    if (m_pendingMenuTimer <= 0.f) {
      int action = m_pendingMenuAction;
      m_pendingMenuAction = -1;
      handleMenuAction(action);
    }
  }

  if (m_menu.consumeHoverSoundFlag())
    m_audio.menuSwitchSound().play();

  m_menu.updatePulse(frameDt);

  // Skip-cutscene hold works both on EpisodeTransition and during Cutscene playback
  if (((m_currentGameState == GameState::EpisodeTransition &&
        m_nextEpisode != GameEpisode::Victory) ||
       m_currentGameState == GameState::Cutscene) &&
      !m_cutsceneSkipped) {
    bool holdKey = m_gameWindow.hasFocus() &&
                   sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter);
    bool holdBtn = m_gameWindow.hasFocus() &&
                   InputManager::isPadButtonPressed(0, PadBtn::A);
    if (holdKey || holdBtn) {
      m_cutsceneSkipHoldTimer += frameDt;
      if (!m_skipTextAnimating) {
        m_skipTextAnimating = true;
        m_skipTextAnimTimer = 0.f;
      }
      if (m_cutsceneSkipHoldTimer >= 1.0f) {
        m_cutsceneSkipped = true;
        if (m_currentGameState == GameState::Cutscene)
          finishCutscene();
      }
    } else {
      m_cutsceneSkipHoldTimer = 0.f;
      m_skipTextAnimating = false;
      m_skipTextAnimTimer = 0.f;
    }
  }

  if (m_currentGameState == GameState::Cutscene && !m_isFadingOut) {
    m_videoPlayer.update(frameDt);
    if (m_videoPlayer.hasEnded())
      finishCutscene();
  }

  if (m_rumbleTimer > 0.f) {
    m_rumbleTimer -= frameDt;
    if (m_rumbleTimer <= 0.f) {
      m_rumbleTimer = 0.f;
      if (!m_bossRumbleActive)
        InputManager::setVibration(0.f, 0.f);
    }
  }
  if (m_bossRumbleActive && m_boss.getPhase() != BossPhase::Death) {
    m_bossRumbleActive = false;
    InputManager::setVibration(0.f, 0.f);
  }

  if (m_isFadingIn) {
    if (m_blackScreenDelay > 0.0f) {
      m_blackScreenDelay -= frameDt;
      if (m_blackScreenDelay <= 0.0f &&
          m_currentGameState == GameState::EpisodeTransition) {
        if (m_audio.transitionSound().getStatus() != sf::Sound::Status::Playing)
          m_audio.transitionSound().play();
      }
    } else {
      m_fadeAlpha = std::max(0.0f, m_fadeAlpha - 700.0f * frameDt);
      if (m_fadeAlpha <= 0.0f)
        m_isFadingIn = false;
    }
    m_fadeRect.setFillColor(
        sf::Color(0, 0, 0, static_cast<uint8_t>(m_fadeAlpha)));
  }

  if (m_isFadingOut) {
    m_fadeAlpha = std::min(255.0f, m_fadeAlpha + 300.0f * frameDt);
    m_audio.fadeOutMenuMusic(frameDt);

    if (m_fadeAlpha >= 255.0f) {
      bool waitingForSound =
          ((m_currentGameState == GameState::MainMenu ||
            m_currentGameState == GameState::GameOver) &&
           !m_goToMenuAfterFade &&
           m_audio.gameStartSound().getStatus() == sf::Sound::Status::Playing);

      if (!waitingForSound) {
        m_isFadingOut = false;

        if (m_goToMenuAfterFade) {
          m_videoPlayer.stop();
          m_isStoryActive = false;
          m_currentGameState = GameState::MainMenu;
          m_audio.winMusic().stop();
          m_audio.deathGrabSound().stop();
          m_audio.stopEpisodeMusic();
          m_player.stopSound();
          m_boss.stopSound();
          m_audio.pauseStoryTypewriter();
          m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                                  m_lastGameState);
          m_audio.updateMenuMusic(true, m_gameSettings.musicScale());
          m_isFadingIn = true;
          m_fadeAlpha = 255.0f;
          m_goToMenuAfterFade = false;
        } else if (m_goToCutsceneAfterFade) {
          m_goToCutsceneAfterFade = false;
          m_videoPlayer.stop();
          if (m_activeCutsceneNumber == 4) {
            m_currentEpisode = GameEpisode::VendingMachine;
            m_currentGameState = GameState::MainMenu;
            m_menu.resetFocus(GameState::MainMenu);
            m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                                    GameState::MainMenu);
            m_audio.updateMenuMusic(true, m_gameSettings.musicScale());
          } else {
            m_isStoryActive = false;
            m_currentGameState = GameState::Playing;
            setupEpisode(m_nextEpisode);
          }
          m_isFadingIn = true;
          m_fadeAlpha = 255.0f;
        } else if (m_currentGameState == GameState::MainMenu &&
                   !m_fromGameOver) {
          m_currentGameState = GameState::Disclaimer;
          m_isFadingIn = true;
          m_fadeAlpha = 255.0f;
        } else if (m_currentGameState == GameState::Disclaimer) {
          startNewGame(false);
          m_nextEpisodeAfterFade = GameEpisode::VendingMachine;
          m_goToStoryAfterFade = true;
          m_isFadingOut = true;
        } else if (m_currentGameState == GameState::StoryScreen) {
          m_isStoryActive = false;
          startTransition(m_nextEpisodeAfterFade);
          m_blackScreenDelay = 0.5f;
          m_isFadingIn = true;
        } else if (m_currentGameState == GameState::EpisodeTransition) {
          m_isStoryActive = false;
          m_currentGameState = GameState::Playing;
          m_isFadingIn = true;
          m_fadeAlpha = 255.0f;
          setupEpisode(m_nextEpisode);
        } else if (m_goToStoryAfterFade) {
          m_goToStoryAfterFade = false;
          loadStoryTextForEpisode(m_nextEpisodeAfterFade);
          m_isFadingIn = true;
          m_fadeAlpha = 255.0f;
          m_isFadingOut = false;
        } else {
          startTransition(m_nextEpisodeAfterFade);
        }
      }
    }
    m_fadeRect.setFillColor(
        sf::Color(0, 0, 0, static_cast<uint8_t>(m_fadeAlpha)));
  }

  if (m_currentGameState == GameState::GameOver)
    m_gameOverAnimTimer += frameDt;
}

void Game::fixedUpdate(sf::Time dt) {
  if (m_isPlayerDying && m_currentGameState != GameState::Paused)
    updateDeathAnimation(dt);

  switch (m_currentGameState) {
  case GameState::Playing: {
    if (m_currentEpisode == GameEpisode::VendingMachine && m_bgSprite2 &&
        m_player.hasPlayerMoved()) {
      float bgHeight = static_cast<float>(m_bgTexture.getSize().y) *
                       m_bgSprite.getScale().y;
      float timeLeft = m_episodeDuration - m_currentEpisodeTime;
      if (!m_bgStopped && timeLeft < 10.0f) {
        if (m_bgSprite.getPosition().y >= 0.0f ||
            m_bgSprite2->getPosition().y >= 0.0f) {
          if (m_bgSprite.getPosition().y >= 0.0f)
            m_bgSprite.setPosition({0.0f, 0.0f});
          if (m_bgSprite2->getPosition().y >= 0.0f)
            m_bgSprite2->setPosition({0.0f, -bgHeight});
          m_bgStopped = true;
        }
      }
      if (!m_bgStopped) {
        float scrollAmt = m_bgScrollSpeed * dt.asSeconds();
        m_bgSprite.move({0.0f, -scrollAmt});
        m_bgSprite2->move({0.0f, -scrollAmt});
        if (m_bgSprite.getPosition().y <= -bgHeight)
          m_bgSprite.setPosition(
              {0.0f, m_bgSprite2->getPosition().y + bgHeight});
        if (m_bgSprite2->getPosition().y <= -bgHeight)
          m_bgSprite2->setPosition(
              {0.0f, m_bgSprite.getPosition().y + bgHeight});
      }
    }

    bool victoryInvincibility = false;
    if (m_boss.getPhase() == BossPhase::Death) {
      victoryInvincibility = true;
      if (!m_bossRumbleActive) {
        m_bossRumbleActive = true;
        InputManager::setVibration(0.9f, 0.9f);
      }
      m_audio.crossfadeBossToVictory(dt.asSeconds(),
                                     m_gameSettings.musicScale());
    }

    bool shouldPlayWallSound =
        (m_currentEpisode == GameEpisode::VendingMachine);
    if (!m_isPlayerDying) {
      m_player.update(dt, VW, VH, m_currentLeftWall, m_currentRightWall,
                      m_currentTopWall, m_wallPushBack, shouldPlayWallSound,
                      static_cast<int>(m_currentEpisode));
    }

    if (m_player.hasPlayerMoved() && !victoryInvincibility) {
      m_audio.ensureEpisodeMusicPlaying(m_currentEpisode,
                                        m_gameSettings.musicScale());
    }

    if (m_player.hasPlayerMoved() ||
        (m_currentEpisode != GameEpisode::VendingMachine &&
         m_currentEpisodeTime > 0.0f) ||
        m_isPlayerDying) {
      if (!m_debugState.freezeTimers)
        m_enemySpawnTimer -= dt.asSeconds();
      if (!m_isPlayerDying && !m_debugState.freezeTimers) {
        m_currentEpisodeTime += dt.asSeconds();
        m_heartSpawnTimer += dt.asSeconds();

        float heartInterval = HEART_INTERVAL_NORMAL;
        if (m_gameSettings.gameDifficulty == GameDifficulty::Easy)
          heartInterval = HEART_INTERVAL_EASY;
        else if (m_gameSettings.gameDifficulty == GameDifficulty::Hard)
          heartInterval = HEART_INTERVAL_HARD;

        // Variant B: only spawn when injured and fewer than 2 hearts exist
        if (m_heartSpawnTimer >= heartInterval &&
            m_player.getHealth() < m_player.getMaxHP() &&
            m_hearts.size() < MAX_ACTIVE_HEARTS) {
          spawnHeart();
          m_heartSpawnTimer = 0.0f;
        }
      }

      if (!m_debugState.freezeTimers &&
          m_currentEpisode == GameEpisode::VendingMachine &&
          m_currentEpisodeTime >= m_episodeDuration) {
        if (!m_isFadingIn && !m_isFadingOut)
          startFadeOut(GameEpisode::Survival);
        m_audio.stopEpisodeMusic();
        m_player.stopSound();
        m_boss.stopSound();
        break;
      } else if (!m_debugState.freezeTimers &&
                 m_currentEpisode == GameEpisode::Survival &&
                 m_currentEpisodeTime >= m_episodeDuration) {
        if (!m_isFadingIn && !m_isFadingOut)
          startFadeOut(GameEpisode::BossFight);
        break;
      } else if (!m_debugState.freezeTimers &&
                 m_currentEpisode == GameEpisode::BossFight &&
                 m_currentEpisodeTime >= m_episodeDuration) {
        if (!m_isFadingIn && !m_isFadingOut)
          startFadeOut(GameEpisode::Victory);
        break;
      }

      if (m_currentEpisode == GameEpisode::BossFight) {
        for (auto &enemy : m_enemies) {
          enemy.update(dt, VW, VH, m_currentLeftWall, m_currentRightWall,
                       m_player.getPosition(), m_audio.cookieSound());
        }
        if (!m_isPlayerDying) {
          m_boss.update(dt, m_player.getPosition(), VW, VH, m_gameSettings);
        }

        if (CollisionSystem::checkPlayerVsBoss(m_player, m_boss)) {
          if (!victoryInvincibility && !m_player.isInvincible()) {
            m_player.loseHealth();
            InputManager::setVibration(0.4f, 0.4f);
            m_rumbleTimer = 0.45f;
          }
          if (m_player.getHealth() <= 0)
            triggerPlayerDeath();
        }

        if (!m_boss.isAlive() && !m_isFadingOut)
          startFadeOut(GameEpisode::Victory);
      } else {
        if (m_currentEpisode == GameEpisode::Survival) {
          sf::FloatRect playerBounds = m_player.getPlayerHitbox();
          float playerArea = playerBounds.size.x * playerBounds.size.y;
          auto intersection = m_slowSafeZone.findIntersection(playerBounds);
          float intersectionArea =
              intersection ? (intersection->size.x * intersection->size.y)
                           : 0.0f;
          bool isOnCarpet =
              playerArea > 0.0f && (intersectionArea / playerArea) >= 0.5f;
          m_player.updateCarpetSpeed(isOnCarpet);
        }

        if (m_debugState.autoWaveSpawn && !m_debugState.freezeTimers) {
          SpawnerAssets assets{&m_enemyCanTextures,  &m_enemyBarTexture,
                               &m_enemyBar2Texture,  &m_enemyBoxTexture,
                               &m_enemyCookieTexture, &m_enemyHand1Texture,
                               &m_enemyHand2Texture};
          EnemySpawner::trySpawn(m_currentEpisode, m_currentEpisodeTime,
                                 m_gameSettings.gameDifficulty, VW, VH,
                                 m_machineLeftWall, m_machineRightWall,
                                 m_player.getPosition(), assets, m_enemies,
                                 m_enemySpawnTimer);
        }

        if (m_isPlayerDying && !m_deathAnimWhitePhase) {
          m_audio.stopCookieSound();
        } else {
          for (auto &enemy : m_enemies) {
            enemy.update(dt, VW, VH, m_machineLeftWall, m_machineRightWall,
                         m_player.getPosition(), m_audio.cookieSound());
          }
        }

        for (auto it = m_enemies.begin(); it != m_enemies.end();) {
          sf::Vector2f pos = it->getPosition();
          if (pos.y > VH + 200.0f || pos.y < -400.0f || pos.x > VW + 400.0f ||
              pos.x < -400.0f) {
            it = m_enemies.erase(it);
          } else {
            ++it;
          }
        }
      }
    }

    if (m_currentEpisode != GameEpisode::BossFight && !m_isPlayerDying &&
        CollisionSystem::checkPlayerVsEnemies(m_player, m_enemies)) {
      if (!victoryInvincibility && !m_player.isInvincible()) {
        m_player.loseHealth();
        InputManager::setVibration(0.4f, 0.4f);
        m_rumbleTimer = 0.45f;
      }
      if (m_player.getHealth() <= 0)
        triggerPlayerDeath();
    }

    for (auto it = m_hearts.begin(); it != m_hearts.end();) {
      it->animationTime += dt.asSeconds();
      float colorFactor = (-std::sin(it->animationTime * 5.0f) + 1.0f) / 2.0f;
      uint8_t heartG = static_cast<uint8_t>(255 - colorFactor * 235.0f);
      it->healSprite.setColor(sf::Color(255, heartG, heartG));

      float scale = 0.15f + 0.02f * std::sin(it->animationTime * 5.0f);
      it->healSprite.setScale({scale, scale});

      if (it->healSprite.getGlobalBounds().findIntersection(
              m_player.getPlayerHitbox())) {
        m_audio.healSound().play();
        m_player.gainHealth(1);
        it = m_hearts.erase(it);
        continue;
      }
      ++it;
    }
    break;
  }

  case GameState::EpisodeTransition: {
    if (m_nextEpisode == GameEpisode::Victory) {
      sf::Color textColor = m_loadingText.getFillColor();
      textColor.a = 255;
      m_loadingText.setFillColor(textColor);
      m_loadingText.setScale({1.0f, 1.0f});
    } else {
      m_transitionTimer -= dt.asSeconds();
      float timePassed = 5.0f - m_transitionTimer;
      int alpha = std::clamp(
          static_cast<int>((timePassed / 0.5f) * 255.0f), 0, 255);
      sf::Color textColor = m_loadingText.getFillColor();
      textColor.a = static_cast<uint8_t>(alpha);
      m_loadingText.setFillColor(textColor);

      float scale = 1.0f + timePassed * 0.05f;
      m_loadingText.setScale({scale, scale});

      if (m_skipTextAnimating)
        m_skipTextAnimTimer += dt.asSeconds();

      if (m_transitionTimer <= 0.0f) {
        m_transitionTimer = 0.0f;
        if (m_cutsceneSkipped) {
          if (!m_isFadingOut) {
            m_isFadingOut = true;
            m_fadeAlpha = 0.0f;
          }
        } else {
          int cutsceneNum = 1;
          if (m_nextEpisode == GameEpisode::Survival)
            cutsceneNum = 2;
          else if (m_nextEpisode == GameEpisode::BossFight)
            cutsceneNum = 3;
          startCutscene(cutsceneNum);
        }
      }
    }
    break;
  }

  case GameState::StoryScreen: {
    if (!m_typewriterDone) {
      m_audio.playStoryTypewriterIfStopped();
      m_typewriterTimer += dt.asSeconds();
      while (m_typewriterTimer >= m_typewriterSpeed &&
             m_typewriterIndex < m_storyTextFull.getSize()) {
        m_typewriterTimer -= m_typewriterSpeed;
        m_storyTextVisible += m_storyTextFull[m_typewriterIndex];
        m_typewriterIndex++;
      }
      if (m_typewriterIndex >= m_storyTextFull.getSize()) {
        m_typewriterDone = true;
        m_audio.stopStoryTypewriter();
      }
    }
    break;
  }

  case GameState::MainMenu:
  case GameState::Paused:
  case GameState::Settings:
  case GameState::Controls:
  case GameState::GameOver:
  case GameState::Disclaimer:
  case GameState::Cutscene:
  case GameState::DebugPanel:
    break;
  }
}

void Game::updateDeathAnimation(sf::Time dt) {
  m_deathAnimTimer += dt.asSeconds();
  sf::Sprite &pSprite = m_player.getSprite();

  m_audio.fadeOutEpisodeMusic(dt.asSeconds(), 100.0f);

  if (m_deathAnimWhitePhase) {
    if (m_audio.deathFizzSound().getStatus() != sf::Sound::Status::Playing) {
      m_deathAnimWhitePhase = false;
      m_deathAnimLaunched = true;
      pSprite.setColor(sf::Color::White);
      pSprite.setPosition(m_deathAnimVelocity);

      float floorY = VH - 120.0f;
      float t = std::clamp(
          (pSprite.getPosition().y - m_machineTopWall) / (floorY - m_machineTopWall),
          0.0f, 1.0f);
      m_deathAnimVelocity.y = -350.0f - t * 580.0f;

      float leftSpace = pSprite.getPosition().x - m_currentLeftWall;
      float rightSpace = (VW - m_currentRightWall) - pSprite.getPosition().x;
      m_deathAnimVelocity.x = (leftSpace > rightSpace) ? -200.0f : 200.0f;

      InputManager::setVibration(0.f, 0.f);
      m_rumbleTimer = 0.f;
    } else {
      if (m_deathAnimTimer <= dt.asSeconds())
        m_deathAnimVelocity = pSprite.getPosition();
      float shakeX = std::sin(m_deathAnimTimer * 200.f) * 20.f +
                     std::sin(m_deathAnimTimer * 137.f) * 15.f;
      float shakeY = std::cos(m_deathAnimTimer * 180.f) * 20.f +
                     std::cos(m_deathAnimTimer * 151.f) * 15.f;
      pSprite.setPosition(
          {m_deathAnimVelocity.x + shakeX, m_deathAnimVelocity.y + shakeY});
      pSprite.setColor(
          sf::Color(255, 255, 255, (std::rand() % 100 > 30) ? 255 : 150));
    }
  } else if (m_deathAnimLaunched) {
    m_deathAnimVelocity.y += m_deathAnimGravity * dt.asSeconds();
    pSprite.move(m_deathAnimVelocity * dt.asSeconds());

    if (m_deathAnimBounceCount == 0) {
      float spinDir = (m_deathAnimVelocity.x > 0) ? 1.0f : -1.0f;
      pSprite.rotate(sf::degrees(spinDir * 800.0f * dt.asSeconds()));
    }

    float floorY = VH - 120.0f;
    if (pSprite.getPosition().y > floorY) {
      pSprite.setPosition({pSprite.getPosition().x, floorY});

      float rot = std::fmod(pSprite.getRotation().asDegrees(), 360.0f);
      if (rot < 0.0f)
        rot += 360.0f;
      pSprite.setRotation(sf::degrees((rot > 0.f && rot <= 180.f) ? 90.0f : 270.0f));

      if (m_deathAnimBounceCount == 0) {
        m_audio.deathSound().play();
        m_deathAnimVelocity.y = -180.0f;
        m_deathAnimVelocity.x *= 0.5f;
        m_deathAnimBounceCount++;
        InputManager::setVibration(0.8f, 0.8f);
        m_rumbleTimer = 0.1f;

        m_currentGameState = GameState::GameOver;
        m_menu.resetFocus(GameState::GameOver);
        m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                                m_lastGameState);
        m_lastGameState = GameState::GameOver;
      } else if (m_deathAnimBounceCount == 1) {
        m_deathAnimVelocity.y = -120.0f;
        m_deathAnimBounceCount++;
        InputManager::setVibration(0.5f, 0.5f);
        m_rumbleTimer = 0.1f;
      } else if (m_deathAnimBounceCount < 7) {
        m_deathAnimVelocity.y = -90.0f;
        m_deathAnimBounceCount++;
        InputManager::setVibration(0.2f, 0.2f);
        m_rumbleTimer = 0.05f;
      } else {
        m_deathAnimLaunched = false;
        m_deathAnimVelocity.x = pSprite.getPosition().x;
      }
    }
  } else {
    float t = std::fmod(m_deathAnimTimer, 3.0f);
    if (t > 2.8f) {
      float shakeX = ((std::rand() % 100) / 100.0f - 0.5f) * 10.0f;
      float shakeY = ((std::rand() % 100) / 100.0f - 0.5f) * 10.0f;
      pSprite.setPosition({m_deathAnimVelocity.x + shakeX, VH - 120.0f + shakeY});
    } else {
      pSprite.setPosition({m_deathAnimVelocity.x, VH - 120.0f});
    }
  }
}

void Game::render() {
  m_gameWindow.clear(sf::Color::Black);
  m_gameWindow.setView(m_gameView);

  if (m_currentGameState == GameState::Controls) {
    m_menu.draw(m_gameWindow, m_currentGameState);
  } else if (m_currentGameState == GameState::Disclaimer) {
    Screens::drawDisclaimerScreen(m_gameWindow, VW, VH, m_gameSettings,
                                  m_menu.getFont(), m_menu.getFontUA(),
                                  m_inputMode, m_uiPulseTime);
  } else if (m_currentGameState == GameState::Cutscene ||
             (m_currentGameState == GameState::Paused &&
              m_lastGameState == GameState::Cutscene)) {
    m_videoPlayer.draw(m_gameWindow, VW, VH);
    if (m_currentGameState == GameState::Cutscene) {
      Screens::drawSkipCutscenePrompt(
          m_gameWindow, VW, VH, m_gameSettings, m_loadingFont, m_loadingFontUA,
          m_inputMode, m_cutsceneSkipped, m_skipTextAnimating,
          m_skipTextAnimTimer, m_cutsceneSkipHoldTimer);
    } else {
      m_menu.setGlobalAlpha(255);
      m_menu.draw(m_gameWindow, m_currentGameState);
    }
  } else if (m_isStoryActive) {
    Screens::drawStoryScreen(m_gameWindow, VW, VH, m_gameSettings,
                             m_loadingFont, m_loadingFontUA, m_storyTextFull,
                             m_storyTextVisible, m_typewriterDone, m_inputMode,
                             m_uiPulseTime);
    if (m_currentGameState != GameState::StoryScreen) {
      sf::RectangleShape dimRect({VW, VH});
      dimRect.setFillColor(sf::Color(0, 0, 0, 150));
      m_gameWindow.draw(dimRect);
      m_menu.setGlobalAlpha(255);
      m_menu.draw(m_gameWindow, m_currentGameState);
    }
  } else if (m_currentGameState == GameState::EpisodeTransition) {
    if (m_nextEpisode == GameEpisode::Victory) {
      m_gameWindow.draw(m_bgSprite);
      m_gameWindow.draw(m_loadingTextBG);
    }
    m_gameWindow.draw(m_loadingText);
    if (m_nextEpisode != GameEpisode::Victory) {
      Screens::drawSkipCutscenePrompt(
          m_gameWindow, VW, VH, m_gameSettings, m_loadingFont, m_loadingFontUA,
          m_inputMode, m_cutsceneSkipped, m_skipTextAnimating,
          m_skipTextAnimTimer, m_cutsceneSkipHoldTimer);
    }
  } else {
    m_gameWindow.draw(m_bgSprite);
    if (m_bgSprite2)
      m_gameWindow.draw(*m_bgSprite2);

    if (m_currentGameState == GameState::Playing ||
        m_currentGameState == GameState::Paused ||
        m_currentGameState == GameState::Settings ||
        m_currentGameState == GameState::GameOver ||
        m_currentGameState == GameState::DebugPanel) {
      for (auto &enemy : m_enemies)
        enemy.draw(m_gameWindow, m_gameSettings);
      if (m_currentEpisode == GameEpisode::BossFight)
        m_boss.draw(m_gameWindow, m_gameSettings);

      if (m_isPlayerDying && !m_deathAnimWhitePhase) {
        uint8_t alpha =
            static_cast<uint8_t>(std::min(m_deathAnimTimer * 200.f, 255.f));
        if (alpha > 0) {
          sf::RectangleShape dimRect({VW, VH});
          dimRect.setFillColor(sf::Color(0, 0, 0, alpha));
          m_gameWindow.draw(dimRect);
        }
      }

      if (m_currentEpisode == GameEpisode::Survival &&
          (m_gameSettings.showHitbox || m_debugState.showArenaWalls)) {
        m_gameWindow.draw(m_slowSafeZoneRect);
      }

      if (m_debugState.showArenaWalls) {
        sf::RectangleShape wallRect(
            {VW - m_currentLeftWall - m_currentRightWall,
             VH - m_currentTopWall});
        wallRect.setPosition({m_currentLeftWall, m_currentTopWall});
        wallRect.setFillColor(sf::Color::Transparent);
        wallRect.setOutlineColor(sf::Color(255, 80, 80, 220));
        wallRect.setOutlineThickness(3.0f);
        m_gameWindow.draw(wallRect);
      }

      for (auto &heart : m_hearts)
        m_gameWindow.draw(heart.healSprite);

      if (m_isPlayerDying && m_deathAnimWhitePhase) {
        sf::Vector2f center = m_deathAnimVelocity;
        center.x += ((std::rand() % 100) / 100.0f - 0.5f) * 15.0f;
        center.y += ((std::rand() % 100) / 100.0f - 0.5f) * 15.0f;

        float totalFizzTime = std::max(
            0.001f, m_audio.deathFizzBuffer().getDuration().asSeconds());
        float progress = std::min(m_deathAnimTimer / totalFizzTime, 1.0f);

        sf::Sprite whiteJar = m_player.getSprite();
        whiteJar.setColor(
            sf::Color(255, 255, 255, static_cast<uint8_t>(progress * 255.f)));
        m_gameWindow.draw(whiteJar, sf::BlendAdd);
        m_gameWindow.draw(whiteJar, sf::BlendAdd);
        m_gameWindow.draw(whiteJar, sf::BlendAdd);

        float blinkFactor = (std::sin(m_deathAnimTimer * 5.f) + 1.f) * 0.5f;
        sf::Color effectColor(
            255, static_cast<uint8_t>(100.f + blinkFactor * 155.f), 255, 180);

        float radius = 10.f + progress * progress * 400.f;
        sf::CircleShape circle(radius);
        circle.setOrigin({radius, radius});
        circle.setPosition(center);
        circle.setFillColor(effectColor);
        m_gameWindow.draw(circle);

        float rayLength = std::min(m_deathAnimTimer * 2857.f, 2000.f) +
                          progress * progress * 200.f;
        float rayThickness = 40.f + progress * progress * 450.f;
        float arrowHead = std::min(rayThickness * 1.5f, rayLength * 0.8f);

        sf::ConvexShape ray(5);
        ray.setPoint(0, {0, -rayThickness / 2.f});
        ray.setPoint(1, {rayLength - arrowHead, -rayThickness / 2.f});
        ray.setPoint(2, {rayLength, 0});
        ray.setPoint(3, {rayLength - arrowHead, rayThickness / 2.f});
        ray.setPoint(4, {0, rayThickness / 2.f});
        ray.setFillColor(effectColor);
        ray.setPosition(center);

        sf::ConvexShape sideRay = ray;
        sf::Color sideColor = effectColor;
        sideColor.a = 120;
        sideRay.setFillColor(sideColor);

        for (int i = 0; i < 8; i++) {
          ray.setRotation(sf::degrees(i * 45.f + m_deathAnimTimer * 120.f));
          m_gameWindow.draw(ray);
          sideRay.setRotation(
              sf::degrees(i * 45.f + 22.5f - m_deathAnimTimer * 80.f));
          m_gameWindow.draw(sideRay);
        }
      }

      m_player.draw(m_gameWindow, m_gameSettings);

      if (m_isPlayerDying && m_deathAnimWhitePhase) {
        float totalFizzTime = std::max(
            0.001f, m_audio.deathFizzBuffer().getDuration().asSeconds());
        float progress = std::min(m_deathAnimTimer / totalFizzTime, 1.0f);
        sf::Sprite whiteJar = m_player.getSprite();
        whiteJar.setColor(
            sf::Color(255, 255, 255, static_cast<uint8_t>(progress * 255.f)));
        m_gameWindow.draw(whiteJar, sf::BlendAdd);
      }
    }

    if (m_currentGameState == GameState::Paused ||
        m_currentGameState == GameState::MainMenu ||
        m_currentGameState == GameState::Settings ||
        m_currentGameState == GameState::GameOver) {
      sf::View oldView = m_gameWindow.getView();
      if (m_currentGameState == GameState::GameOver) {
        float t = std::min(m_gameOverAnimTimer * 1.5f, 1.0f);
        float scale = 1.0f;
        if (t < 1.0f) {
          scale =
              std::pow(2.0f, -10.0f * t) *
                  std::sin((t * 10.0f - 0.75f) * ((2.0f * 3.14159f) / 3.0f)) +
              1.0f;
          scale = std::max(0.01f, scale);
        }
        m_menu.setGlobalAlpha(
            static_cast<uint8_t>(std::min(t * 1.5f, 1.0f) * 255.f));
        sf::View zoomedView = m_gameView;
        zoomedView.zoom(1.0f / scale);
        m_gameWindow.setView(zoomedView);
      } else {
        m_menu.setGlobalAlpha(255);
      }

      m_menu.draw(m_gameWindow, m_currentGameState);
      if (m_currentGameState == GameState::GameOver)
        m_gameWindow.setView(oldView);
    }
  }

  if (m_currentGameState == GameState::DebugPanel) {
    bool overMain = (m_stateBeforeDebug == GameState::MainMenu);
    m_debugPanel.draw(m_gameWindow, VW, VH, m_menu.getFont(),
                      m_menu.getFontUA(), m_menu.getBgSprite(), overMain,
                      m_debugState, buildDebugViewInfo());
  }

  if (m_resumeCountdownTimer > 0.0f &&
      m_currentGameState == GameState::Playing) {
    sf::RectangleShape dimRect({VW, VH});
    dimRect.setFillColor(sf::Color(0, 0, 0, 120));
    m_gameWindow.draw(dimRect);

    int number = static_cast<int>(std::ceil(m_resumeCountdownTimer));
    float frac = m_resumeCountdownTimer - std::floor(m_resumeCountdownTimer);
    float pulseScale = 1.0f + frac * 0.35f;

    sf::Text countdown(m_gameSettings.ukrainianLanguage ? m_loadingFontUA
                                                        : m_loadingFont);
    countdown.setString(std::to_string(std::max(1, number)));
    countdown.setCharacterSize(200);
    countdown.setFillColor(sf::Color(255, 220, 0));
    countdown.setOutlineColor(sf::Color::Black);
    countdown.setOutlineThickness(8.0f);
    sf::FloatRect cb = countdown.getLocalBounds();
    countdown.setOrigin({cb.position.x + cb.size.x / 2.f,
                         cb.position.y + cb.size.y / 2.f});
    countdown.setPosition({VW / 2.f, VH / 2.f});
    countdown.setScale({pulseScale, pulseScale});
    m_gameWindow.draw(countdown);
  }

  if (!m_fpsFontIsLoaded)
    m_gameWindow.draw(m_fpsErrorRect);
  else if (m_gameSettings.showFps)
    m_gameWindow.draw(m_fpsText);

  if (m_fadeAlpha > 0.0f)
    m_gameWindow.draw(m_fadeRect);

  m_gameWindow.display();
}

void Game::spawnHeartNearby() {
  m_audio.heartSpawnSound().play();

  sf::Vector2f pPos = m_player.getPosition();
  float minX = m_currentLeftWall + 45.0f;
  float maxX = VW - m_currentRightWall - 45.0f;
  float minY = m_currentTopWall + 45.0f;
  float maxY = VH - 45.0f;

  // Sample candidates around the player and choose the spot furthest from enemies/boss
  sf::Vector2f bestPos = {std::clamp(pPos.x + 200.0f, minX, maxX),
                          std::clamp(pPos.y, minY, maxY)};
  float bestClearanceSqr = -1.0f;

  for (int i = 0; i < 24; ++i) {
    float angle = (static_cast<float>(i) / 24.0f) * 2.0f * 3.14159f;
    float radius = 160.0f + static_cast<float>((i % 3) * 85.0f);
    sf::Vector2f cand = {
        std::clamp(pPos.x + std::cos(angle) * radius, minX, maxX),
        std::clamp(pPos.y + std::sin(angle) * radius, minY, maxY)};

    float minDistSqr = 1e12f;
    for (const auto &e : m_enemies) {
      sf::Vector2f d = cand - e.getPosition();
      minDistSqr = std::min(minDistSqr, d.x * d.x + d.y * d.y);
    }
    if (m_currentEpisode == GameEpisode::BossFight && m_boss.isAlive()) {
      sf::FloatRect bb = m_boss.getBounds();
      sf::Vector2f bCenter = {bb.position.x + bb.size.x / 2.f,
                              bb.position.y + bb.size.y / 2.f};
      sf::Vector2f d = cand - bCenter;
      minDistSqr = std::min(minDistSqr, d.x * d.x + d.y * d.y);
    }

    if (minDistSqr > bestClearanceSqr) {
      bestClearanceSqr = minDistSqr;
      bestPos = cand;
    }
  }

  HeartPickup heart(m_heartPickupTexture);
  heart.healSprite.setTexture(m_heartPickupTexture, true);
  sf::FloatRect bounds = heart.healSprite.getLocalBounds();
  heart.healSprite.setOrigin({bounds.size.x / 2.0f, bounds.size.y / 2.0f});
  heart.healSprite.setScale({0.1f, 0.1f});
  heart.healSprite.setPosition(bestPos);
  heart.isActive = true;
  m_hearts.push_back(heart);
}

void Game::spawnHeart() {
  m_audio.heartSpawnSound().play();

  HeartPickup heart(m_heartPickupTexture);
  heart.healSprite.setTexture(m_heartPickupTexture, true);
  sf::FloatRect bounds = heart.healSprite.getLocalBounds();
  heart.healSprite.setOrigin({bounds.size.x / 2.0f, bounds.size.y / 2.0f});
  heart.healSprite.setScale({0.1f, 0.1f});

  float rangeX = std::max(1.0f, VW - m_machineRightWall - m_machineLeftWall - 100.0f);
  float rangeY = std::max(1.0f, VH - m_machineTopWall - 100.0f);
  float heartX = m_machineLeftWall +
                 static_cast<float>(std::rand()) /
                     (static_cast<float>(RAND_MAX) / rangeX);
  float heartY = m_machineTopWall +
                 static_cast<float>(std::rand()) /
                     (static_cast<float>(RAND_MAX) / rangeY);
  heart.healSprite.setPosition({heartX, heartY});
  heart.isActive = true;
  m_hearts.push_back(heart);
}

void Game::triggerPlayerDeath() {
  if (m_isPlayerDying)
    return;

  m_player.prepareForDeathAnim();
  m_boss.stopSound();
  applyAllVolumes();

  if (m_currentEpisode == GameEpisode::Survival) {
    // Episode 2: instant grab death sound + Game Over (no fizz/fall bounce animation)
    m_isPlayerDying = false;
    m_audio.stopEpisodeMusic();
    m_audio.stopCookieSound();
    m_audio.deathGrabSound().stop();
    m_audio.deathGrabSound().play();
    m_gameOverAnimTimer = 0.0f;
    m_rumbleTimer = 0.35f;
    InputManager::setVibration(0.6f, 0.6f);

    m_currentGameState = GameState::GameOver;
    m_menu.resetFocus(GameState::GameOver);
    m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                            m_lastGameState);
    m_lastGameState = GameState::GameOver;
    return;
  }

  m_isPlayerDying = true;
  if (m_audio.deathFizzSound().getStatus() != sf::Sound::Status::Playing)
    m_audio.deathFizzSound().play();

  m_deathAnimTimer = 0.0f;
  m_gameOverAnimTimer = 0.0f;
  m_deathAnimBounceCount = 0;
  m_deathAnimLaunched = false;
  m_deathAnimWhitePhase = true;
  m_rumbleTimer = 999.0f;
  InputManager::setVibration(0.2f, 0.2f);
}

void Game::startNewGame(bool useTransition) {
  m_isPlayerDying = false;
  m_audio.deathGrabSound().stop();
  applyAllVolumes();
  setupEpisode(GameEpisode::VendingMachine);

  int difficultyHP = 3;
  float difficultyInvincibility = 3.0f;
  if (m_gameSettings.gameDifficulty == GameDifficulty::Easy) {
    difficultyHP = 4;
    difficultyInvincibility = 4.0f;
  } else if (m_gameSettings.gameDifficulty == GameDifficulty::Hard) {
    difficultyHP = 2;
    difficultyInvincibility = 2.0f;
  }

  m_player.resetGame(m_startPosX, m_startPosY, difficultyHP,
                     m_difficultyPlayerSpeed, difficultyInvincibility,
                     m_gameSettings.gameDifficulty);
  m_enemySpawnTimer = 0.0f;
  m_enemies.clear();
  m_accumulator = 0.0f;

  if (useTransition) {
    startTransition(GameEpisode::VendingMachine);
  } else {
    setupEpisode(GameEpisode::VendingMachine);
    m_currentGameState = GameState::Playing;
  }
}

void Game::setupEpisode(GameEpisode episode) {
  m_currentEpisode = episode;
  m_enemies.clear();
  m_hearts.clear();
  m_heartSpawnTimer = 0.0f;

  switch (m_gameSettings.gameDifficulty) {
  case GameDifficulty::Easy:
    m_difficultyPlayerSpeed =
        (m_currentEpisode == GameEpisode::Survival) ? 450.0f : 650.0f;
    break;
  case GameDifficulty::Normal:
    m_difficultyPlayerSpeed =
        (m_currentEpisode == GameEpisode::Survival) ? 350.0f : 550.0f;
    break;
  case GameDifficulty::Hard:
    m_difficultyPlayerSpeed =
        (m_currentEpisode == GameEpisode::Survival) ? 400.0f : 500.0f;
    break;
  }

  switch (m_currentEpisode) {
  case GameEpisode::VendingMachine: {
    m_currentLeftWall = m_machineLeftWall;
    m_currentRightWall = m_machineRightWall;
    m_currentTopWall = m_machineTopWall;
    m_wallPushBack = 15.0f;
    m_currentEpisodeTime = 0.0f;
    m_episodeDuration = 600.0f; // 10 minutes (2+2+2+4)
    m_bgStopped = false;
    if (!m_bgTexture.loadFromFile("assets/images/bg_episode_1.jpg"))
      Logger::error("bg_episode_1.jpg load error!");
    break;
  }
  case GameEpisode::Survival: {
    m_currentEpisodeTime = 0.0f;
    m_currentLeftWall = 0.0f;
    m_currentRightWall = 0.0f;
    m_currentTopWall = 0.0f;
    m_wallPushBack = 0.0f;
    m_episodeDuration = 600.0f; // 10 minutes (3+3+4)

    m_slowSafeZone.size.x = VW / 1.7f;
    m_slowSafeZone.size.y = VH / 1.7f + 30.0f;
    m_slowSafeZone.position.x = (VW - m_slowSafeZone.size.x) / 2.0f + 2.0f;
    m_slowSafeZone.position.y = (VH - m_slowSafeZone.size.y) / 2.0f - 2.0f;

    m_slowSafeZoneRect.setSize(m_slowSafeZone.size);
    m_slowSafeZoneRect.setOrigin(
        {m_slowSafeZone.size.x / 2.0f, m_slowSafeZone.size.y / 2.0f});
    m_slowSafeZoneRect.setPosition(
        {m_slowSafeZone.position.x + m_slowSafeZone.size.x / 2.0f,
         m_slowSafeZone.position.y + m_slowSafeZone.size.y / 2.0f});
    m_slowSafeZoneRect.setFillColor(sf::Color::Transparent);
    m_slowSafeZoneRect.setOutlineColor(sf::Color::Green);
    m_slowSafeZoneRect.setOutlineThickness(2.0f);

    m_player.startNextEpisode(VW / 2.0f, VH / 2.0f);
    if (!m_bgTexture.loadFromFile("assets/images/bg_episode_2.png"))
      Logger::error("bg_episode_2.png load error!");
    break;
  }
  case GameEpisode::BossFight: {
    m_currentEpisodeTime = 0.0f;
    m_currentLeftWall = 0.0f;
    m_currentRightWall = 0.0f;
    m_currentTopWall = 0.0f;
    m_wallPushBack = 0.0f;
    m_episodeDuration = 240.0f;

    m_player.startNextEpisode(VW / 2.0f, VH - 200.0f);
    m_boss.spawn(VW / 2.0f, -500.0f, m_gameSettings);
    if (!m_bgTexture.loadFromFile("assets/images/bg_episode_3.png"))
      Logger::error("bg_episode_3.png load error!");
    break;
  }
  case GameEpisode::Victory:
    break;
  }

  m_bgSprite.setTexture(m_bgTexture, true);
  m_bgSprite.setPosition({0.0f, 0.0f});
  updateBackgroundScale();

  if (m_currentEpisode == GameEpisode::VendingMachine) {
    m_bgSprite2.emplace(m_bgTexture);
    m_bgSprite2->setScale(m_bgSprite.getScale());
    m_bgSprite2->setPosition({0.0f, -VH});
  } else {
    m_bgSprite2.reset();
  }
}

void Game::startTransition(GameEpisode nextEpisode) {
  m_nextEpisode = nextEpisode;
  m_currentGameState = GameState::EpisodeTransition;
  m_transitionTimer = 5.0f;
  m_player.stopSound();
  m_boss.stopSound();
  m_audio.updateMenuMusic(false, 0.0f);
  m_audio.transitionSound().setVolume(AudioConfig::TRANSITION *
                                      m_gameSettings.sfxScale());

  m_cutsceneSkipped = false;
  m_cutsceneSkipHoldTimer = 0.f;
  m_skipTextAnimating = false;
  m_skipTextAnimTimer = 0.f;

  bool ua = m_gameSettings.ukrainianLanguage;
  m_loadingText.setFont(ua ? m_loadingFontUA : m_loadingFont);

  if (m_nextEpisode == GameEpisode::VendingMachine) {
    m_loadingText.setString(ua ? U"Епізод 1 – Народження"
                               : U"Episode 1 – Birth");
  } else if (m_nextEpisode == GameEpisode::Survival) {
    m_loadingText.setString(ua ? U"Епізод 2 – Спрага" : U"Episode 2 – Thirst");
  } else if (m_nextEpisode == GameEpisode::BossFight) {
    m_loadingText.setString(ua ? U"Епізод 3 – ПРИБИРАННЯ!"
                               : U"Episode 3 – CLEANING!");
  } else if (m_nextEpisode == GameEpisode::Victory) {
    if (!m_bgTexture.loadFromFile("assets/images/bg_victory.jpg"))
      Logger::error("bg_victory.jpg load error!");
    m_bgSprite.setTexture(m_bgTexture, true);
    updateBackgroundScale();

    sf::String str;
    if (m_inputMode == InputMode::Gamepad) {
      str = ua ? U"Ви вижили!\nДалі буде...\n\n(Буде програна катсцена 4)\n[ Натисніть кнопку A (PS: X), щоб продовжити ]"
               : U"You Survived!\nTo be continued...\n\n(Cutscene 4 will be played)\n[ Press Button A (PS: X) to proceed ]";
    } else {
      str = ua ? U"Ви вижили!\nДалі буде...\n\n(Буде програна катсцена 4)\n[ Натисніть Enter, щоб продовжити ]"
               : U"You Survived!\nTo be continued...\n\n(Cutscene 4 will be played)\n[ Press Enter to proceed ]";
    }
    m_loadingText.setString(str);
    m_loadingText.setCharacterSize(50);
    sf::FloatRect textRect = m_loadingText.getLocalBounds();
    m_loadingText.setOrigin({textRect.position.x + textRect.size.x / 2.0f,
                             textRect.position.y + textRect.size.y / 2.0f});
    m_loadingText.setPosition({VW * 0.3f, VH / 2.0f});

    m_loadingTextBG.setSize({600.0f, 300.0f});
    m_loadingTextBG.setOrigin({300.0f, 150.0f});
    m_loadingTextBG.setPosition(m_loadingText.getPosition());
    m_loadingTextBG.setFillColor(sf::Color(0, 255, 0, 185));
    m_loadingTextBG.setOutlineColor(sf::Color::White);
    m_loadingTextBG.setOutlineThickness(5.0f);
    m_audio.winSound().play();
  }

  m_loadingText.setCharacterSize(50);
  sf::FloatRect textRect = m_loadingText.getLocalBounds();
  m_loadingText.setOrigin({textRect.position.x + textRect.size.x / 2.0f,
                           textRect.position.y + textRect.size.y / 2.0f});
  if (m_nextEpisode != GameEpisode::Victory)
    m_loadingText.setPosition({VW / 2.0f, VH / 2.0f});

  m_audio.stopEpisodeMusic();
}

void Game::startFadeOut(GameEpisode nextEpisode) {
  m_nextEpisodeAfterFade = nextEpisode;
  m_isFadingOut = true;
  m_fadeAlpha = 0.0f;
  m_goToMenuAfterFade = false;
  m_goToStoryAfterFade = true;
}

void Game::startFadeOutToMenu() {
  if (m_isFadingOut)
    return;
  m_isFadingOut = true;
  m_fadeAlpha = 0.0f;
  m_goToMenuAfterFade = true;
}

void Game::startCutscene(int episodeNumber) {
  m_activeCutsceneNumber = episodeNumber;
  m_cutsceneSkipped = false;
  m_cutsceneSkipHoldTimer = 0.f;
  m_skipTextAnimating = false;
  m_skipTextAnimTimer = 0.f;

  m_audio.muteEpisodeMusic();
  m_audio.stopMenuMusic();
  m_player.stopSound();
  m_boss.stopSound();

  std::string path =
      "assets/videos/cutscene_" + std::to_string(episodeNumber) + ".mpg";
  if (m_videoPlayer.open(path, m_gameSettings.musicScale())) {
    m_currentGameState = GameState::Cutscene;
    m_isFadingIn = true;
    m_fadeAlpha = 255.0f;
  } else {
    Logger::warn("Skipping unavailable cutscene: " + path);
    finishCutscene();
  }
}

void Game::finishCutscene() {
  if (m_isFadingOut)
    return;
  m_goToCutsceneAfterFade = true;
  m_goToMenuAfterFade = false;
  m_isFadingOut = true;
  m_fadeAlpha = 0.0f;
}

void Game::loadStoryTextForEpisode(GameEpisode episode) {
  bool ua = m_gameSettings.ukrainianLanguage;
  std::string rawStoryText;

  if (episode == GameEpisode::VendingMachine) {
    if (ua) {
      rawStoryText =
          "Звичайний вечір у залі неонових ігрових автоматів обірвався\n"
          "раптовим стрибком напруги. Іскра. Гучний тріск. Коротке замикання.\n\n"
          "Поки всі думали, що це просто чергова поломка старого автомату з їжею,\n"
          "електричний розряд зробив дещо неможливе.\n"
          "Він випадково подарував свідомість... вам.\n\n"
          "Так, ви - звичайна прохолодна баночка Спрайту, яка щойно усвідомила\n"
          "своє існування в цьому жорстокому світі. І у вас великі проблеми.\n\n"
          "Тепер цей світ пластику, металу та спраглих геймерів -\n"
          "украй небезпечне місце. Ваша мета - вижити.\n"
          "Бути випитим чи вибухнути від сильного збовтування -\n"
          "обидва фінали означають неминучий кінець.\n\n"
          "Час показати цьому світові, на що здатна звичайна баночка Спрайту, "
          "наділена свідомістю.\n\n"
          "Удачі!";
    } else {
      rawStoryText =
          "A regular evening at the neon-lit arcade was cut short\n"
          "by a sudden power surge. A spark. A loud crack. A short circuit.\n\n"
          "While everyone thought it was just another breakdown of an old vending\n"
          "machine, the electric discharge did the impossible.\n"
          "It accidentally granted consciousness to... you.\n\n"
          "Yes, you are a regular, cold can of Sprite that has just realized\n"
          "its existence in this cruel world. And you are in deep trouble.\n\n"
          "Now, this world of plastic, metal, and thirsty gamers\n"
          "is a highly dangerous place. Your goal is to survive.\n"
          "Being drunk or exploding from being shaken too much -\n"
          "both endings mean an inevitable Game Over.\n\n"
          "It's time to show this world what a regular can of Sprite, "
          "endowed with consciousness, is capable of.\n\n"
          "Good luck!";
    }
  } else if (episode == GameEpisode::Survival) {
    if (ua) {
      rawStoryText =
          "Бум! Скло затремтіло, пружини зірвалися —\n"
          "і ціла лавина баночок прохолодної газованки, батончиків та інших снеків\n"
          "висипалась просто на підлогу залу.\n\n"
          "Здавалося б, ось вона — свобода! Але радість тривала зовсім недовго.\n"
          "Безкоштовний хавчик миттєво зібрав навколо натовп\n"
          "голодних і/або спраглих геймерів.\n\n"
          "Десятки жадібних рук тягнуться з усіх боків, щоб ухопити смачненьку здобич.\n"
          "Повільні руки йдуть слідом, не відстаючи ні на крок.\n"
          "Швидкі — хапають із розгону.\n\n"
          "А ще підлога навколо килима липка від ваших вже розлитих братів-газованок:\n"
          "зійдете з килима — і котитися стане значно важче.\n\n"
          "Не дайте себе схопити. Тримайтесь килима. І головне — не зупиняйтесь!\n"
          "Інакше ваша доля закінчиться з різким і гучним «ПШШ!»";
    } else {
      rawStoryText =
          "Boom! The glass rattled, the springs snapped loose —\n"
          "and an entire avalanche of cold soda cans, candy bars, and snacks\n"
          "spilled right onto the arcade floor.\n\n"
          "It seemed like freedom at last! But the joy didn't last long.\n"
          "Free snacks instantly gathered a crowd of hungry\n"
          "and/or thirsty gamers around you.\n\n"
          "Dozens of greedy hands reach in from every side to grab the tasty loot.\n"
          "Slow hands trail right behind you without losing a step.\n"
          "Fast hands lunge straight at you.\n\n"
          "Worse yet, the floor around the carpet is sticky from your already-spilled soda brethren:\n"
          "roll off the carpet and moving becomes much harder.\n\n"
          "Don't get grabbed. Stay on the carpet. And most importantly — never stop!\n"
          "Otherwise your fate ends with a sharp, loud \"PSSHT!\"";
    }
  } else if (episode == GameEpisode::BossFight) {
    if (ua) {
      rawStoryText =
          "Натовп уже був готовий розібрати все до останньої крихти,\n"
          "аж раптом галас почав стихати.\n\n"
          "У коридорі залу з'явилася постать у синьому комбінезоні.\n"
          "Її зброя — важка дерев'яна швабра. Її місія — ідеальна чистота.\n\n"
          "Це був прибиральник, який голосно вдарив шваброю по підлозі,\n"
          "через що всі прихильники їжі на шару (тобто геймери)\n"
          "в паніці розбіглися врозтіч.\n\n"
          "У залі запала коротка тиша, а потім прибиральник помітив...\n"
          "саме вас. Самотню баночку Спрайту посеред хаосу.\n\n"
          "Химерна швабра в його арсеналі готова змести вас із лиця залу.\n"
          "Тримайтеся до кінця. Свобода ближче, ніж здається!";
    } else {
      rawStoryText =
          "The crowd was ready to snatch up every last crumb,\n"
          "when suddenly the noise began to fade.\n\n"
          "A figure in blue overalls appeared in the arcade hallway.\n"
          "His weapon — a heavy wooden push-broom. His mission — spotless perfection.\n\n"
          "It was the janitor. He slammed the broom loudly onto the floor,\n"
          "sending every free-snack hunter (a.k.a. gamers) scattering in panic.\n\n"
          "A brief silence fell over the arcade, and then the janitor spotted...\n"
          "you. A lone can of Sprite sitting in the middle of the chaos.\n\n"
          "The menacing broom in his arsenal is ready to sweep you right out of existence.\n"
          "Hold on until the end. Freedom is closer than it seems!";
    }
  }

  m_storyTextFull = sf::String::fromUtf8(rawStoryText.begin(), rawStoryText.end());
  m_storyTextVisible.clear();
  m_typewriterTimer = 0.f;
  m_typewriterIndex = 0;
  m_typewriterDone = false;
  m_isStoryActive = true;
  m_currentGameState = GameState::StoryScreen;

  m_loadingText.setScale({1.0f, 1.0f});
  sf::Color textColor = m_loadingText.getFillColor();
  textColor.a = 255;
  m_loadingText.setFillColor(textColor);

  m_cutsceneSkipped = false;
  m_cutsceneSkipHoldTimer = 0.f;
  m_skipTextAnimating = false;
  m_skipTextAnimTimer = 0.f;
}

void Game::handleMenuAction(int actionId) {
  if (actionId == 0)
    return;

  if (actionId == 1) {
    if (m_currentGameState == GameState::MainMenu) {
      if (!m_isFadingIn && !m_isFadingOut) {
        if (m_audio.gameStartSound().getStatus() != sf::Sound::Status::Playing)
          m_audio.gameStartSound().play();
        m_isFadingOut = true;
        m_fadeAlpha = 0.0f;
        m_goToMenuAfterFade = false;
        m_nextEpisodeAfterFade = GameEpisode::VendingMachine;
        m_fromGameOver = false;
      }
    } else if (m_currentGameState == GameState::GameOver) {
      if (!m_isFadingIn && !m_isFadingOut) {
        if (m_audio.gameStartSound().getStatus() != sf::Sound::Status::Playing)
          m_audio.gameStartSound().play();
        m_fromGameOver = true;
        startNewGame(false);
      }
    } else if (m_currentGameState == GameState::Paused) {
      m_currentGameState = m_lastGameState;
      if (m_currentGameState == GameState::Playing)
        beginResumeCountdown(3.0f);
      else
        resumeGameplayAudio();
    }
    m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                            m_lastGameState);
  } else if (actionId == 2) {
    m_stateBeforeSettings = m_currentGameState;
    m_currentGameState = GameState::Settings;
    m_menu.resetFocus(GameState::Settings);
    m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                            m_stateBeforeSettings);
  } else if (actionId == 3) {
    if (m_gameSettings.gameDifficulty == GameDifficulty::Easy)
      m_gameSettings.gameDifficulty = GameDifficulty::Normal;
    else if (m_gameSettings.gameDifficulty == GameDifficulty::Normal)
      m_gameSettings.gameDifficulty = GameDifficulty::Hard;
    else
      m_gameSettings.gameDifficulty = GameDifficulty::Easy;
    m_gameSettings.saveToFile("settings.ini");
    m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                            m_stateBeforeSettings);
  } else if (actionId == 4) {
    m_gameSettings.toggleMusicMute();
    applyAllVolumes();
    m_gameSettings.saveToFile("settings.ini");
    m_menu.refreshSliders(m_gameSettings);
  } else if (actionId == 5) {
    m_gameSettings.VSync = !m_gameSettings.VSync;
    applyVSync();
    m_gameSettings.saveToFile("settings.ini");
    m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                            m_stateBeforeSettings);
  } else if (actionId == 6) {
    m_gameSettings.showFps = !m_gameSettings.showFps;
    m_gameSettings.saveToFile("settings.ini");
    m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                            m_stateBeforeSettings);
  } else if (actionId == 7) {
    m_gameSettings.showHitbox = !m_gameSettings.showHitbox;
    m_gameSettings.saveToFile("settings.ini");
    m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                            m_stateBeforeSettings);
  } else if (actionId == 8) {
    if (m_sliderDirtySave) {
      m_gameSettings.saveToFile("settings.ini");
      m_sliderDirtySave = false;
    }
    if (m_currentGameState == GameState::Controls) {
      m_currentGameState = GameState::Settings;
      m_menu.resetFocus(GameState::Settings);
    } else {
      m_currentGameState = m_stateBeforeSettings;
      m_menu.resetFocus(m_currentGameState);
      m_menu.setFocusedButtonIndex(1);
    }
    m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                            m_stateBeforeSettings);
  } else if (actionId == 9) {
    if (!m_isFadingIn && !m_isFadingOut) {
      if (m_currentGameState == GameState::MainMenu) {
        m_gameWindow.clear(sf::Color::Black);
        m_gameWindow.setView(m_gameView);
        m_menu.draw(m_gameWindow, m_currentGameState);
        m_gameWindow.display();
        while (m_audio.menuButtonSound().getStatus() ==
               sf::Sound::Status::Playing) {
          sf::sleep(sf::milliseconds(5));
        }
        m_gameWindow.close();
      } else {
        startFadeOutToMenu();
      }
    }
  } else if (actionId == 10) {
    m_gameSettings.ukrainianLanguage = !m_gameSettings.ukrainianLanguage;
    m_gameSettings.saveToFile("settings.ini");
    m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                            m_stateBeforeSettings);
  } else if (actionId == 11) {
    m_currentGameState = GameState::Controls;
    m_menu.resetFocus(GameState::Controls);
    m_menu.setupMenuButtons(m_currentGameState, VW, VH, m_gameSettings,
                            m_stateBeforeSettings);
  } else if (actionId == 12) {
    m_gameSettings.toggleSfxMute();
    applyAllVolumes();
    m_gameSettings.saveToFile("settings.ini");
    m_menu.refreshSliders(m_gameSettings);
  }
}

