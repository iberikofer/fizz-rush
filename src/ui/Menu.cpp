#include "ui/Menu.hpp"
#include "core/Logger.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace {
int snapVolume(float normalized) {
  int raw = static_cast<int>(std::round(std::clamp(normalized, 0.0f, 1.0f) * 20.0f)) * 5;
  return std::clamp(raw, 0, 100);
}

sf::String formatVolumeLabel(int volume, bool ua) {
  if (volume <= 0)
    return ua ? U"ВИМК" : U"OFF";
  return sf::String(std::to_string(volume) + "%");
}
} // namespace

Menu::Menu(float winWidth, float winHeight)
    : m_menuBG({winWidth, winHeight}), m_menuBGSprite(m_menuBGTexture),
      m_gameNameLogo(m_menuFont), m_playButtonText(m_menuFont),
      m_settingsButtonText(m_menuFont), m_exitButtonText(m_menuFont),
      m_difficultyText(m_menuFont), m_difficultyValueText(m_menuFont),
      m_musicText(m_menuFont), m_musicValueText(m_menuFont),
      m_vsyncText(m_menuFont), m_vsyncValueText(m_menuFont),
      m_fpsCounterText(m_menuFont), m_fpsCounterValueText(m_menuFont),
      m_hitboxText(m_menuFont), m_hitboxValueText(m_menuFont),
      m_languageText(m_menuFont), m_languageValueText(m_menuFont),
      m_controlsButtonText(m_menuFont), m_backButtonText(m_menuFont),
      m_sfxText(m_menuFont), m_sfxValueText(m_menuFont),
      m_controlsTitle(m_menuFont), m_controlsContent(m_menuFont),
      m_controlsBackText(m_menuFont) {
  m_playButtonText.setCharacterSize(60);
  m_playButtonText.setFillColor(sf::Color(255, 220, 0));
  m_playButtonText.setOutlineColor(sf::Color::Black);
  m_playButtonText.setOutlineThickness(4.0f);

  auto initBtn = [](sf::RectangleShape &btn) {
    btn.setFillColor(sf::Color(0, 255, 0, 100));
    btn.setOutlineColor(sf::Color::White);
    btn.setOutlineThickness(5.0f);
  };
  initBtn(m_playButton);
  initBtn(m_settingsButton);
  initBtn(m_exitButton);
}

void Menu::loadAssets(float winWidth, float winHeight) {
  if (!m_menuBGTexture.loadFromFile("assets/images/bg_menu.png"))
    Logger::error("bg_menu.png load error!");
  else
    m_menuBGSprite.setTexture(m_menuBGTexture, true);

  m_menuBGSprite.setColor(sf::Color(255, 255, 255, 150));
  sf::Vector2u textureSize = m_menuBGTexture.getSize();
  if (textureSize.x > 0 && textureSize.y > 0) {
    m_menuBGSprite.setScale({winWidth / static_cast<float>(textureSize.x),
                             winHeight / static_cast<float>(textureSize.y)});
  }
  m_menuBGSprite.setPosition({0.0f, 0.0f});

  if (!m_menuFont.openFromFile("assets/fonts/Lilita_One.ttf"))
    Logger::error("Lilita_One.ttf load error!");
  if (!m_menuFontUA.openFromFile("assets/fonts/Russo_One.ttf"))
    Logger::error("Russo_One.ttf load error!");
}

void Menu::setInputMode(InputMode mode) { m_inputMode = mode; }
InputMode Menu::getInputMode() const { return m_inputMode; }

void Menu::updatePulse(float dtSeconds) {
  m_pulseTimer += dtSeconds;
  m_lastDt = dtSeconds;
}

bool Menu::consumeHoverSoundFlag() {
  bool ret = m_wantsToPlayHoverSound;
  m_wantsToPlayHoverSound = false;
  return ret;
}

int Menu::buttonCount(GameState state) const {
  if (state == GameState::MainMenu || state == GameState::Paused)
    return 3;
  if (state == GameState::GameOver)
    return 2;
  if (state == GameState::Settings)
    return 9;
  if (state == GameState::Controls)
    return 1;
  return 0;
}

void Menu::resetFocus(GameState) {
  m_focusedButtonIndex = 0;
  m_hoveredButtonIndex = -1;
  m_activeSlider = -1;
}

void Menu::syncFocusFromHover(GameState) {
  m_focusedButtonIndex = (m_hoveredButtonIndex != -1) ? m_hoveredButtonIndex : 0;
}

bool Menu::isFocusedSlider(GameState state) const {
  return state == GameState::Settings &&
         (m_focusedButtonIndex == 4 || m_focusedButtonIndex == 5);
}

void Menu::switchSettingsColumn() {
  if (m_focusedButtonIndex < 4)
    m_focusedButtonIndex += 4;
  else if (m_focusedButtonIndex < 8)
    m_focusedButtonIndex -= 4;
}

bool Menu::moveFocus2D(int dx, int dy, GameState state) {
  int oldIndex = m_focusedButtonIndex;
  int count = buttonCount(state);
  if (count == 0)
    return false;

  if (state == GameState::Settings) {
    if (dx != 0) {
      switchSettingsColumn();
    }
    if (dy != 0) {
      if (dy < 0) {
        if (m_focusedButtonIndex == 0 || m_focusedButtonIndex == 4) {
          m_lastSettingsColumn = (m_focusedButtonIndex == 0) ? 0 : 1;
          m_focusedButtonIndex = 8;
        } else if (m_focusedButtonIndex == 8) {
          m_focusedButtonIndex = (m_lastSettingsColumn == 0) ? 3 : 7;
        } else {
          m_focusedButtonIndex--;
        }
      } else {
        if (m_focusedButtonIndex == 3 || m_focusedButtonIndex == 7) {
          m_lastSettingsColumn = (m_focusedButtonIndex == 3) ? 0 : 1;
          m_focusedButtonIndex = 8;
        } else if (m_focusedButtonIndex == 8) {
          m_focusedButtonIndex = (m_lastSettingsColumn == 0) ? 0 : 4;
        } else {
          m_focusedButtonIndex++;
        }
      }
    }
  } else {
    int dir = dy != 0 ? dy : dx;
    m_focusedButtonIndex = (m_focusedButtonIndex + dir + count) % count;
  }
  return m_focusedButtonIndex != oldIndex;
}

int Menu::getFocusedButtonClickType(GameState state) {
  if (state == GameState::MainMenu || state == GameState::Paused) {
    int ids[] = {1, 2, 9};
    return ids[m_focusedButtonIndex];
  }
  if (state == GameState::GameOver) {
    int ids[] = {1, 9};
    return ids[m_focusedButtonIndex];
  }
  if (state == GameState::Settings) {
    int ids[] = {10, 11, 3, 5, 4, 12, 6, 7, 8};
    if (m_focusedButtonIndex == 2 && m_isDifficultyLocked)
      return 0;
    return ids[m_focusedButtonIndex];
  }
  if (state == GameState::Controls)
    return 8;
  return 0;
}

sf::Vector2f Menu::getButtonPosition(int index, GameState state) {
  if (state == GameState::MainMenu || state == GameState::Paused) {
    sf::RectangleShape *btns[] = {&m_playButton, &m_settingsButton,
                                  &m_exitButton};
    if (index >= 0 && index < 3)
      return btns[index]->getPosition();
  }
  if (state == GameState::GameOver) {
    sf::RectangleShape *btns[] = {&m_playButton, &m_exitButton};
    if (index >= 0 && index < 2)
      return btns[index]->getPosition();
  }
  if (state == GameState::Settings) {
    sf::RectangleShape *btns[] = {
        &m_languageButton,   &m_controlsButton, &m_difficultyButton,
        &m_vsyncButton,      &m_musicButton,    &m_sfxButton,
        &m_fpsCounterButton, &m_hitboxButton,   &m_backButton};
    if (index >= 0 && index < 9)
      return btns[index]->getPosition();
  }
  if (state == GameState::Controls)
    return m_controlsBackButton.getPosition();
  return {0.f, 0.f};
}

bool Menu::updateMouseHover(float x, float y, GameState state) {
  int oldHover = m_hoveredButtonIndex;
  m_hoveredButtonIndex = -1;
  sf::Vector2f pos(x, y);

  auto check = [&](sf::RectangleShape &btn, int idx) {
    if (btn.getGlobalBounds().contains(pos))
      m_hoveredButtonIndex = idx;
  };

  if (state == GameState::MainMenu || state == GameState::Paused) {
    check(m_playButton, 0);
    check(m_settingsButton, 1);
    check(m_exitButton, 2);
  } else if (state == GameState::GameOver) {
    check(m_playButton, 0);
    check(m_exitButton, 1);
  } else if (state == GameState::Settings) {
    check(m_languageButton, 0);
    check(m_controlsButton, 1);
    check(m_difficultyButton, 2);
    check(m_vsyncButton, 3);
    check(m_musicButton, 4);
    check(m_sfxButton, 5);
    check(m_fpsCounterButton, 6);
    check(m_hitboxButton, 7);
    check(m_backButton, 8);
  } else if (state == GameState::Controls) {
    check(m_controlsBackButton, 0);
  }
  return m_hoveredButtonIndex != oldHover && m_hoveredButtonIndex != -1;
}

bool Menu::applySliderValueAtX(int sliderId, float mouseX,
                               GameSettings &settings) {
  const sf::RectangleShape &track =
      (sliderId == 0) ? m_musicSliderTrack : m_sfxSliderTrack;
  sf::FloatRect tb = track.getGlobalBounds();
  if (tb.size.x <= 1.0f)
    return false;

  float normalized = (mouseX - tb.position.x) / tb.size.x;
  int newVol = snapVolume(normalized);
  int oldVol = (sliderId == 0) ? settings.musicVolume : settings.sfxVolume;
  if (newVol == oldVol)
    return false;

  if (sliderId == 0)
    settings.setMusicVolume(newVol);
  else
    settings.setSfxVolume(newVol);

  updateSliderVisuals(settings);
  return true;
}

bool Menu::tryStartSliderDrag(float mouseX, float mouseY, GameState gameState,
                              GameSettings &settings, bool &changedVolume) {
  changedVolume = false;
  if (gameState != GameState::Settings)
    return false;

  sf::FloatRect musicHit = m_musicSliderTrack.getGlobalBounds();
  musicHit.position.y -= 16.0f;
  musicHit.size.y += 32.0f;
  musicHit.position.x -= 12.0f;
  musicHit.size.x += 24.0f;

  sf::FloatRect sfxHit = m_sfxSliderTrack.getGlobalBounds();
  sfxHit.position.y -= 16.0f;
  sfxHit.size.y += 32.0f;
  sfxHit.position.x -= 12.0f;
  sfxHit.size.x += 24.0f;

  if (musicHit.contains({mouseX, mouseY})) {
    m_activeSlider = 0;
    changedVolume = applySliderValueAtX(0, mouseX, settings);
    return true;
  }
  if (sfxHit.contains({mouseX, mouseY})) {
    m_activeSlider = 1;
    changedVolume = applySliderValueAtX(1, mouseX, settings);
    return true;
  }
  return false;
}

bool Menu::updateSliderDrag(float mouseX, GameSettings &settings) {
  if (m_activeSlider == -1)
    return false;
  return applySliderValueAtX(m_activeSlider, mouseX, settings);
}

void Menu::endSliderDrag() { m_activeSlider = -1; }

void Menu::refreshSliders(const GameSettings &settings) {
  updateSliderVisuals(settings);
}

void Menu::updateSliderVisuals(const GameSettings &settings) {
  auto apply = [&](sf::RectangleShape &track, sf::RectangleShape &fill,
                   sf::CircleShape &knob, sf::Text &label, sf::Text &valueText,
                   int vol, const sf::String &name) {
    sf::Color col = (vol > 0) ? sf::Color::Green : sf::Color::Red;
    float frac = static_cast<float>(vol) / 100.0f;
    sf::Vector2f tSize = track.getSize();
    sf::Vector2f tPos = track.getPosition();

    fill.setSize({tSize.x * frac, tSize.y});
    fill.setFillColor(vol > 0 ? sf::Color(80, 230, 80) : sf::Color(200, 60, 60));
    knob.setPosition({tPos.x + tSize.x * frac, tPos.y + tSize.y / 2.0f});
    knob.setFillColor(vol > 0 ? sf::Color(255, 220, 0) : sf::Color(180, 180, 180));

    label.setString(name + U":");
    label.setFillColor(col);
    valueText.setString(formatVolumeLabel(vol, m_currentUa));
    valueText.setFillColor(col);
  };

  apply(m_musicSliderTrack, m_musicSliderFill, m_musicSliderKnob, m_musicText,
        m_musicValueText, settings.musicVolume,
        m_currentUa ? U"Музика" : U"Music");
  apply(m_sfxSliderTrack, m_sfxSliderFill, m_sfxSliderKnob, m_sfxText,
        m_sfxValueText, settings.sfxVolume,
        m_currentUa ? U"Звуки" : U"Sound");
}

void Menu::applyFocusOutline(sf::RectangleShape &btn, bool active,
                             bool isPressed) {
  float &hoverFactor = m_hoverFactors[&btn];
  float &pressFactor = m_pressFactors[&btn];
  float &pulseTimer = m_pulseTimers[&btn];
  constexpr float hoverSpeed = 10.0f;
  constexpr float pressSpeed = 20.0f;

  if (active) {
    bool wasLessThanOne = (hoverFactor < 1.0f);
    if (hoverFactor == 0.0f)
      pulseTimer = 0.0f;
    pulseTimer += m_lastDt;
    hoverFactor += m_lastDt * hoverSpeed;
    if (hoverFactor >= 1.0f) {
      hoverFactor = 1.0f;
      if (wasLessThanOne)
        m_wantsToPlayHoverSound = true;
    }
  } else {
    hoverFactor = std::max(0.0f, hoverFactor - m_lastDt * hoverSpeed);
  }

  if (active && isPressed)
    pressFactor = std::min(1.0f, pressFactor + m_lastDt * pressSpeed);
  else
    pressFactor = std::max(0.0f, pressFactor - m_lastDt * pressSpeed);

  sf::Color outColor = sf::Color::White;
  float thickness = 3.0f;
  float scale = 1.0f;

  if (hoverFactor > 0.0f) {
    float pulse = 0.5f + 0.5f * std::cos(pulseTimer * 5.0f);
    sf::Color activeColor(255, 220, 0, 255);
    float activeThickness = 2.0f + 4.0f * pulse;
    float activeScale = 1.05f;

    outColor.r = static_cast<uint8_t>(
        outColor.r + hoverFactor * (activeColor.r - outColor.r));
    outColor.g = static_cast<uint8_t>(
        outColor.g + hoverFactor * (activeColor.g - outColor.g));
    outColor.b = static_cast<uint8_t>(
        outColor.b + hoverFactor * (activeColor.b - outColor.b));
    outColor.a = static_cast<uint8_t>(
        (outColor.a + hoverFactor * (activeColor.a - outColor.a)) *
        m_globalAlpha / 255);

    thickness += hoverFactor * (activeThickness - thickness);
    scale += hoverFactor * (activeScale - scale);
  } else {
    outColor.a = static_cast<uint8_t>(outColor.a * m_globalAlpha / 255);
  }

  if (pressFactor > 0.0f) {
    sf::Color pressColor(150, 100, 0, 255);
    outColor.r = static_cast<uint8_t>(
        outColor.r + pressFactor * (pressColor.r - outColor.r));
    outColor.g = static_cast<uint8_t>(
        outColor.g + pressFactor * (pressColor.g - outColor.g));
    outColor.b = static_cast<uint8_t>(
        outColor.b + pressFactor * (pressColor.b - outColor.b));
    outColor.a = static_cast<uint8_t>(
        (outColor.a + pressFactor * (pressColor.a - outColor.a)) *
        m_globalAlpha / 255);
    thickness += pressFactor * (4.0f - thickness);
    scale += pressFactor * (0.95f - scale);
  }

  btn.setOutlineColor(outColor);
  btn.setOutlineThickness(thickness);
  btn.setScale({scale, scale});
}

void Menu::setupMenuButtons(GameState gameState, float winWidth,
                            float winHeight, GameSettings &settings,
                            GameState lastGameState) {
  bool ua = settings.ukrainianLanguage;
  m_currentUa = ua;
  sf::Font &activeFont = ua ? m_menuFontUA : m_menuFont;

  m_gameNameLogo.setFont(m_menuFontUA);
  m_playButtonText.setFont(activeFont);
  m_settingsButtonText.setFont(activeFont);
  m_exitButtonText.setFont(activeFont);
  m_difficultyText.setFont(activeFont);
  m_difficultyValueText.setFont(activeFont);
  m_musicText.setFont(activeFont);
  m_musicValueText.setFont(activeFont);
  m_vsyncText.setFont(activeFont);
  m_vsyncValueText.setFont(activeFont);
  m_fpsCounterText.setFont(activeFont);
  m_fpsCounterValueText.setFont(activeFont);
  m_hitboxText.setFont(activeFont);
  m_hitboxValueText.setFont(activeFont);
  m_sfxText.setFont(activeFont);
  m_sfxValueText.setFont(activeFont);
  m_languageText.setFont(activeFont);
  m_languageValueText.setFont(activeFont);
  m_controlsButtonText.setFont(activeFont);
  m_backButtonText.setFont(activeFont);
  m_controlsTitle.setFont(activeFont);
  m_controlsContent.setFont(activeFont);
  m_controlsBackText.setFont(activeFont);

  auto alignTexts = [](sf::Text &nameText, sf::Text &valText, float centerX,
                       float centerY, float gap = -1.0f) {
    sf::FloatRect nRect = nameText.getLocalBounds();
    sf::FloatRect vRect = valText.getLocalBounds();
    float totalW = nRect.size.x + gap + vRect.size.x;
    float startX = centerX - totalW / 2.0f;
    nameText.setOrigin({nRect.position.x, 0.f});
    valText.setOrigin({vRect.position.x, 0.f});
    float baselineY = centerY - (nRect.position.y + nRect.size.y / 2.0f);
    nameText.setPosition({startX, baselineY});
    valText.setPosition({startX + nRect.size.x + gap, baselineY});
  };

  if (gameState == GameState::Controls) {
    m_menuBG.setFillColor(sf::Color(0, 0, 80, 255));
    m_controlsTitle.setString(ua ? U"КЕРУВАННЯ" : U"CONTROLS");
    m_controlsTitle.setCharacterSize(130);
    m_controlsTitle.setFillColor(sf::Color(255, 220, 0));
    m_controlsTitle.setOutlineColor(sf::Color(150, 100, 0));
    m_controlsTitle.setOutlineThickness(4.0f);
    sf::FloatRect tr = m_controlsTitle.getLocalBounds();
    m_controlsTitle.setOrigin(
        {tr.position.x + tr.size.x / 2.f, tr.position.y + tr.size.y / 2.f});
    m_controlsTitle.setPosition({winWidth / 2.f, winHeight / 2.f - 340.f});

    sf::String content;
    if (ua) {
      content =
          U"Рух у грі: WASD / Стрілки / Лівий стік\n"
          U"Навігація меню: Миша / Стрілки / Лівий стік / Хрестовина\n"
          U"Гучність: Стрілки Вліво/Вправо / A-D / D-Pad / Перетягування мишею\n"
          U"Зміна колонки налаштувань: Q/E або LB/RB (PS: L1/R1)\n"
          U"Підтвердити: Клік миші / Enter / A (PlayStation: X)\n"
          U"Назад/Пауза: Esc / B (PlayStation: O) / Start\n"
          U"Повний екран: F11";
    } else {
      content =
          U"Movement: WASD / Arrow Keys / Left Stick\n"
          U"Menu Navigation: Mouse / Arrows / Left Stick / D-Pad\n"
          U"Volume Sliders: Left/Right / A-D / D-Pad / Mouse Drag\n"
          U"Switch Settings Column: Q/E or LB/RB (PS: L1/R1)\n"
          U"Confirm/Select: Mouse Click / Enter / Button A (PS: X)\n"
          U"Back/Pause: Esc / Button B (PS: O) / Button Start\n"
          U"Fullscreen: F11";
    }
    m_controlsContent.setString(content);
    m_controlsContent.setCharacterSize(38);
    m_controlsContent.setFillColor(sf::Color::White);
    m_controlsContent.setOutlineColor(sf::Color::Black);
    m_controlsContent.setOutlineThickness(2.5f);
    m_controlsContent.setLineSpacing(1.55f);
    sf::FloatRect cr = m_controlsContent.getLocalBounds();
    m_controlsContent.setOrigin(
        {cr.position.x + cr.size.x / 2.f, cr.position.y});
    m_controlsContent.setPosition({winWidth / 2.f, winHeight / 2.f - 210.f});

    m_controlsBackText.setString(ua ? U"Назад" : U"Back");
    m_controlsBackText.setCharacterSize(55);
    m_controlsBackText.setFillColor(sf::Color::Yellow);
    m_controlsBackText.setOutlineColor(sf::Color::Black);
    m_controlsBackText.setOutlineThickness(3.f);
    sf::FloatRect br = m_controlsBackText.getLocalBounds();
    m_controlsBackText.setOrigin(
        {br.position.x + br.size.x / 2.f, br.position.y + br.size.y / 2.f});
    m_controlsBackText.setPosition({winWidth / 2.f, winHeight / 2.f + 360.f});

    m_controlsBackButton.setSize({br.size.x + 40.f, br.size.y + 20.f});
    m_controlsBackButton.setOrigin({m_controlsBackButton.getSize().x / 2.f,
                                    m_controlsBackButton.getSize().y / 2.f});
    m_controlsBackButton.setPosition(m_controlsBackText.getPosition());
    m_controlsBackButton.setFillColor(sf::Color(255, 50, 50, 150));
    m_controlsBackButton.setOutlineColor(sf::Color::White);
    m_controlsBackButton.setOutlineThickness(5.f);
    return;
  }

  if (gameState == GameState::Settings) {
    m_gameNameLogo.setString(ua ? U"НАЛАШТУВАННЯ:" : U"SETTINGS:");
    m_gameNameLogo.setLetterSpacing(ua ? 1.6f : 1.3f);
    m_gameNameLogo.setCharacterSize(150);
    m_gameNameLogo.setFillColor(sf::Color(255, 220, 0));
    m_gameNameLogo.setOutlineColor(sf::Color(150, 100, 0));
    m_gameNameLogo.setOutlineThickness(4.0f);
    sf::FloatRect logoRect = m_gameNameLogo.getLocalBounds();
    m_gameNameLogo.setOrigin({logoRect.position.x + logoRect.size.x / 2.0f,
                              logoRect.position.y + logoRect.size.y / 2.0f});
    m_gameNameLogo.setPosition({winWidth / 2.0f, winHeight / 2.0f - 350.0f});

    m_menuBG.setFillColor(lastGameState == GameState::MainMenu
                              ? sf::Color(0, 0, 120, 255)
                              : sf::Color(0, 0, 50, 220));

    float uniformWidth = ua ? 760.0f : 650.0f;
    float startY = winHeight / 2.0f - 140.0f;
    float gap = 120.0f;
    float yRow0 = startY + gap * 0;
    float yRow1 = startY + gap * 1;
    float yRow2 = startY + gap * 2;
    float yRow3 = startY + gap * 3;
    float yBack = startY + gap * 4.2f;

    float leftX = winWidth / 2.0f - (ua ? 430.0f : 380.0f);
    float rightX = winWidth / 2.0f + (ua ? 430.0f : 380.0f);

    auto makeSettingsBtn = [&](sf::RectangleShape &btn, float cx, float cy,
                               bool isLocked = false) {
      btn.setSize({uniformWidth, 74.f});
      btn.setOrigin({btn.getSize().x / 2.f, btn.getSize().y / 2.f});
      btn.setPosition({cx, cy});
      btn.setFillColor(isLocked ? sf::Color(100, 100, 100, 150)
                                : sf::Color(0, 100, 255, 150));
      btn.setOutlineColor(sf::Color::White);
      btn.setOutlineThickness(5.f);
    };

    // Language
    m_languageText.setString(ua ? U"Мова" : U"Language");
    m_languageValueText.setString(ua ? U": УКР/АНГЛ" : U": ENG/UKR");
    m_languageText.setCharacterSize(46);
    m_languageText.setFillColor(sf::Color::White);
    m_languageText.setOutlineColor(sf::Color::Black);
    m_languageText.setOutlineThickness(3.f);
    m_languageValueText.setCharacterSize(46);
    m_languageValueText.setFillColor(sf::Color::White);
    m_languageValueText.setOutlineColor(sf::Color::Black);
    m_languageValueText.setOutlineThickness(3.f);
    alignTexts(m_languageText, m_languageValueText, leftX, yRow0);
    makeSettingsBtn(m_languageButton, leftX, yRow0);

    // Controls
    m_controlsButtonText.setString(ua ? U"Керування" : U"Controls");
    m_controlsButtonText.setCharacterSize(46);
    m_controlsButtonText.setFillColor(sf::Color::White);
    m_controlsButtonText.setOutlineColor(sf::Color::Black);
    m_controlsButtonText.setOutlineThickness(3.f);
    sf::FloatRect ctrlRect = m_controlsButtonText.getLocalBounds();
    m_controlsButtonText.setOrigin(
        {ctrlRect.position.x + ctrlRect.size.x / 2.f,
         ctrlRect.position.y + ctrlRect.size.y / 2.f});
    m_controlsButtonText.setPosition({leftX, yRow1});
    makeSettingsBtn(m_controlsButton, leftX, yRow1);

    // Difficulty
    m_difficultyText.setString(ua ? U"Складність" : U"Difficulty");
    sf::String diffValue = U": ";
    sf::Color diffColor;
    if (settings.gameDifficulty == GameDifficulty::Easy) {
      diffValue += ua ? U"Легко (^-^)" : U"Easy (^-^)";
      diffColor = sf::Color(0, 168, 0);
    } else if (settings.gameDifficulty == GameDifficulty::Normal) {
      diffValue += ua ? U"Нормально (._.)" : U"Normal (._.)";
      diffColor = sf::Color(255, 100, 0);
    } else {
      diffValue += ua ? U"Важко (0_0)" : U"Hard (0_0)";
      diffColor = sf::Color(160, 0, 0);
    }
    m_difficultyValueText.setString(diffValue);
    m_difficultyText.setCharacterSize(46);
    m_difficultyText.setFillColor(diffColor);
    m_difficultyText.setOutlineColor(sf::Color::Black);
    m_difficultyText.setOutlineThickness(3.f);
    m_difficultyValueText.setCharacterSize(46);
    m_difficultyValueText.setFillColor(diffColor);
    m_difficultyValueText.setOutlineColor(sf::Color::Black);
    m_difficultyValueText.setOutlineThickness(3.f);
    alignTexts(m_difficultyText, m_difficultyValueText, leftX, yRow2);
    m_isDifficultyLocked = (lastGameState == GameState::Paused);
    makeSettingsBtn(m_difficultyButton, leftX, yRow2, m_isDifficultyLocked);

    // VSync
    m_vsyncText.setString("VSync");
    m_vsyncValueText.setString(
        sf::String(U": ") +
        (settings.VSync ? (ua ? U"УВІМКНЕНО" : U"ON")
                        : (ua ? U"ВИМКНЕНО" : U"OFF")));
    sf::Color vsyncColor = settings.VSync ? sf::Color::Green : sf::Color::Red;
    m_vsyncText.setCharacterSize(46);
    m_vsyncText.setFillColor(vsyncColor);
    m_vsyncText.setOutlineColor(sf::Color::Black);
    m_vsyncText.setOutlineThickness(3.f);
    m_vsyncValueText.setCharacterSize(46);
    m_vsyncValueText.setFillColor(vsyncColor);
    m_vsyncValueText.setOutlineColor(sf::Color::Black);
    m_vsyncValueText.setOutlineThickness(3.f);
    alignTexts(m_vsyncText, m_vsyncValueText, leftX, yRow3);
    makeSettingsBtn(m_vsyncButton, leftX, yRow3);

    // Music & SFX Sliders
    auto setupSliderRow = [&](sf::RectangleShape &btn, sf::Text &label,
                              sf::RectangleShape &track,
                              sf::RectangleShape &fill, sf::CircleShape &knob,
                              sf::Text &valText, float cy,
                              const sf::String &name) {
      makeSettingsBtn(btn, rightX, cy);
      float btnLeft = rightX - uniformWidth / 2.0f;

      label.setString(name + U":");
      label.setCharacterSize(42);
      label.setOutlineColor(sf::Color::Black);
      label.setOutlineThickness(3.f);
      sf::FloatRect lRect = label.getLocalBounds();
      label.setOrigin({lRect.position.x, lRect.position.y + lRect.size.y / 2.f});
      label.setPosition({btnLeft + 26.0f, cy});

      float trackWidth = ua ? 270.0f : 260.0f;
      float trackHeight = 14.0f;
      float trackX = rightX + uniformWidth / 2.0f - trackWidth - 135.0f;
      track.setSize({trackWidth, trackHeight});
      track.setPosition({trackX, cy - trackHeight / 2.0f});
      track.setFillColor(sf::Color(20, 20, 40, 230));
      track.setOutlineColor(sf::Color::White);
      track.setOutlineThickness(2.0f);

      fill.setPosition(track.getPosition());

      knob.setRadius(14.0f);
      knob.setOrigin({14.0f, 14.0f});
      knob.setOutlineColor(sf::Color::Black);
      knob.setOutlineThickness(2.0f);

      valText.setCharacterSize(34);
      valText.setOutlineColor(sf::Color::Black);
      valText.setOutlineThickness(2.5f);
      valText.setString("100%");
      sf::FloatRect vRect = valText.getLocalBounds();
      valText.setOrigin(
          {vRect.position.x + vRect.size.x, vRect.position.y + vRect.size.y / 2.f});
      valText.setPosition({rightX + uniformWidth / 2.0f - 22.0f, cy});
    };

    setupSliderRow(m_musicButton, m_musicText, m_musicSliderTrack,
                   m_musicSliderFill, m_musicSliderKnob, m_musicValueText,
                   yRow0, ua ? U"Музика" : U"Music");
    setupSliderRow(m_sfxButton, m_sfxText, m_sfxSliderTrack, m_sfxSliderFill,
                   m_sfxSliderKnob, m_sfxValueText, yRow1,
                   ua ? U"Звуки" : U"Sound");
    updateSliderVisuals(settings);

    // FPS
    m_fpsCounterText.setString(ua ? U"Показати FPS" : U"Show FPS");
    m_fpsCounterValueText.setString(
        sf::String(U": ") +
        (settings.showFps ? (ua ? U"УВІМКНЕНО" : U"ON")
                          : (ua ? U"ВИМКНЕНО" : U"OFF")));
    sf::Color fpsColor = settings.showFps ? sf::Color::Green : sf::Color::Red;
    m_fpsCounterText.setCharacterSize(46);
    m_fpsCounterText.setFillColor(fpsColor);
    m_fpsCounterText.setOutlineColor(sf::Color::Black);
    m_fpsCounterText.setOutlineThickness(3.f);
    m_fpsCounterValueText.setCharacterSize(46);
    m_fpsCounterValueText.setFillColor(fpsColor);
    m_fpsCounterValueText.setOutlineColor(sf::Color::Black);
    m_fpsCounterValueText.setOutlineThickness(3.f);
    alignTexts(m_fpsCounterText, m_fpsCounterValueText, rightX, yRow2);
    makeSettingsBtn(m_fpsCounterButton, rightX, yRow2);

    // Hitbox
    m_hitboxText.setString(ua ? U"Хітбокси" : U"Show Hitboxes");
    m_hitboxValueText.setString(
        sf::String(U": ") +
        (settings.showHitbox ? (ua ? U"УВІМКНЕНО" : U"ON")
                             : (ua ? U"ВИМКНЕНО" : U"OFF")));
    sf::Color hitboxColor =
        settings.showHitbox ? sf::Color::Green : sf::Color::Red;
    m_hitboxText.setCharacterSize(46);
    m_hitboxText.setFillColor(hitboxColor);
    m_hitboxText.setOutlineColor(sf::Color::Black);
    m_hitboxText.setOutlineThickness(3.f);
    m_hitboxValueText.setCharacterSize(46);
    m_hitboxValueText.setFillColor(hitboxColor);
    m_hitboxValueText.setOutlineColor(sf::Color::Black);
    m_hitboxValueText.setOutlineThickness(3.f);
    alignTexts(m_hitboxText, m_hitboxValueText, rightX, yRow3);
    makeSettingsBtn(m_hitboxButton, rightX, yRow3);

    // Back
    m_backButtonText.setString(ua ? U"Назад" : U"Back");
    m_backButtonText.setCharacterSize(50);
    m_backButtonText.setFillColor(sf::Color::Yellow);
    m_backButtonText.setOutlineColor(sf::Color::Black);
    m_backButtonText.setOutlineThickness(3.f);
    sf::FloatRect backRect = m_backButtonText.getLocalBounds();
    m_backButtonText.setOrigin({backRect.position.x + backRect.size.x / 2.f,
                                backRect.position.y + backRect.size.y / 2.f});
    m_backButtonText.setPosition({winWidth / 2.f, yBack});
    m_backButton.setSize({backRect.size.x + 40.f, backRect.size.y + 20.f});
    m_backButton.setOrigin(
        {m_backButton.getSize().x / 2.f, m_backButton.getSize().y / 2.f});
    m_backButton.setPosition(m_backButtonText.getPosition());
    m_backButton.setFillColor(sf::Color(255, 50, 50, 150));
    m_backButton.setOutlineColor(sf::Color::White);
    m_backButton.setOutlineThickness(5.f);
    return;
  }

  if (gameState == GameState::GameOver) {
    m_menuBG.setFillColor(sf::Color::Transparent);
    m_gameNameLogo.setString(ua ? U"ВАМ ГАПЛИК :(" : U"GAME OVER :(");
    m_gameNameLogo.setCharacterSize(150);
    m_gameNameLogo.setFillColor(sf::Color(255, 0, 0));
    m_gameNameLogo.setOutlineColor(sf::Color::Yellow);
    m_gameNameLogo.setOutlineThickness(4.0f);
    sf::FloatRect logoRect = m_gameNameLogo.getLocalBounds();
    m_gameNameLogo.setOrigin({logoRect.position.x + logoRect.size.x / 2.0f,
                              logoRect.position.y + logoRect.size.y / 2.0f});
    m_gameNameLogo.setPosition({winWidth / 2.0f, winHeight / 2.0f - 200.0f});

    m_playButtonText.setString(ua ? U"Нова гра" : U"Start new game");
    m_playButtonText.setCharacterSize(60);
    m_playButtonText.setFillColor(sf::Color(255, 220, 0));
    m_playButtonText.setOutlineColor(sf::Color::Black);
    m_playButtonText.setOutlineThickness(4.0f);
    sf::FloatRect playRect = m_playButtonText.getLocalBounds();
    m_playButtonText.setOrigin(
        {playRect.position.x + playRect.size.x / 2.f,
         playRect.position.y + playRect.size.y / 2.f});

    m_exitButtonText.setString(ua ? U"Вийти до меню" : U"Exit to menu");
    m_exitButtonText.setCharacterSize(60);
    m_exitButtonText.setFillColor(sf::Color(255, 220, 0));
    m_exitButtonText.setOutlineColor(sf::Color::Black);
    m_exitButtonText.setOutlineThickness(4.0f);
    sf::FloatRect exitRect = m_exitButtonText.getLocalBounds();
    m_exitButtonText.setOrigin(
        {exitRect.position.x + exitRect.size.x / 2.f,
         exitRect.position.y + exitRect.size.y / 2.f});

    float maxBtnWidth = std::max(playRect.size.x, exitRect.size.x) + 40.f;
    float maxBtnHeight = std::max(playRect.size.y, exitRect.size.y) + 40.f;
    float offsetX = maxBtnWidth / 2.f + 20.f;

    m_playButtonText.setPosition(
        {winWidth / 2.f - offsetX, winHeight / 2.f + 100.f});
    m_exitButtonText.setPosition(
        {winWidth / 2.f + offsetX, winHeight / 2.f + 100.f});

    m_playButton.setSize({maxBtnWidth, maxBtnHeight});
    m_playButton.setOrigin(
        {m_playButton.getSize().x / 2.f, m_playButton.getSize().y / 2.f});
    m_playButton.setPosition(m_playButtonText.getPosition());
    m_playButton.setFillColor(sf::Color(0, 255, 0, 100));
    m_playButton.setOutlineColor(sf::Color::White);
    m_playButton.setOutlineThickness(5.f);

    m_exitButton.setSize({maxBtnWidth, maxBtnHeight});
    m_exitButton.setOrigin(
        {m_exitButton.getSize().x / 2.f, m_exitButton.getSize().y / 2.f});
    m_exitButton.setPosition(m_exitButtonText.getPosition());
    m_exitButton.setFillColor(sf::Color(0, 255, 0, 100));
    m_exitButton.setOutlineColor(sf::Color::White);
    m_exitButton.setOutlineThickness(5.f);
    return;
  }

  m_gameNameLogo.setString("FIZZ RUSH!");
  m_gameNameLogo.setLetterSpacing(1.3f);
  m_gameNameLogo.setCharacterSize(200);
  m_gameNameLogo.setFillColor(sf::Color(255, 220, 0));
  m_gameNameLogo.setOutlineColor(sf::Color(150, 100, 0));
  m_gameNameLogo.setOutlineThickness(4.0f);
  sf::FloatRect gameNameText = m_gameNameLogo.getLocalBounds();
  m_gameNameLogo.setOrigin(
      {gameNameText.position.x + gameNameText.size.x / 2.f,
       gameNameText.position.y + gameNameText.size.y / 2.f});
  m_gameNameLogo.setPosition({winWidth / 2.f, winHeight / 2.f - 350.f});

  if (gameState == GameState::MainMenu) {
    m_playButtonText.setString(ua ? U"Розпочати гру" : U"Start the game");
    m_menuBG.setFillColor(sf::Color(0, 0, 120, 255));
    m_exitButtonText.setString(ua ? U"Вийти з гри" : U"Exit the game");
  } else if (gameState == GameState::Paused) {
    m_playButtonText.setString(ua ? U"Продовжити" : U"Resume");
    m_menuBG.setFillColor(sf::Color(0, 0, 120, 180));
    m_exitButtonText.setString(ua ? U"Вийти до меню" : U"Exit to menu");
  }

  m_playButtonText.setFillColor(sf::Color(255, 220, 0));
  sf::FloatRect playPos = m_playButtonText.getLocalBounds();
  m_playButtonText.setOrigin({playPos.position.x + playPos.size.x / 2.f,
                              playPos.position.y + playPos.size.y / 2.f});
  m_playButtonText.setPosition({winWidth / 2.f, winHeight / 2.f - 100.f});
  m_playButton.setSize({playPos.size.x + 20.f, playPos.size.y + 20.f});
  m_playButton.setOrigin(
      {m_playButton.getSize().x / 2.f, m_playButton.getSize().y / 2.f});
  m_playButton.setPosition(m_playButtonText.getPosition());
  m_playButton.setFillColor(sf::Color(0, 255, 0, 100));
  m_playButton.setOutlineColor(sf::Color::White);
  m_playButton.setOutlineThickness(5.f);

  m_settingsButtonText.setString(ua ? U"Налаштування" : U"Settings");
  m_settingsButtonText.setCharacterSize(60);
  m_settingsButtonText.setFillColor(sf::Color(255, 220, 0));
  m_settingsButtonText.setOutlineColor(sf::Color::Black);
  m_settingsButtonText.setOutlineThickness(4.0f);
  sf::FloatRect settingsPos = m_settingsButtonText.getLocalBounds();
  m_settingsButtonText.setOrigin(
      {settingsPos.position.x + settingsPos.size.x / 2.f,
       settingsPos.position.y + settingsPos.size.y / 2.f});
  m_settingsButtonText.setPosition({winWidth / 2.f, winHeight / 2.f + 75.f});
  m_settingsButton.setSize(
      {settingsPos.size.x + 20.f, settingsPos.size.y + 20.f});
  m_settingsButton.setOrigin(
      {m_settingsButton.getSize().x / 2.f, m_settingsButton.getSize().y / 2.f});
  m_settingsButton.setPosition(m_settingsButtonText.getPosition());
  m_settingsButton.setFillColor(sf::Color(0, 255, 0, 100));
  m_settingsButton.setOutlineColor(sf::Color::White);
  m_settingsButton.setOutlineThickness(5.f);

  m_exitButtonText.setCharacterSize(60);
  m_exitButtonText.setFillColor(sf::Color(255, 220, 0));
  m_exitButtonText.setOutlineColor(sf::Color::Black);
  m_exitButtonText.setOutlineThickness(4.0f);
  sf::FloatRect exitPos = m_exitButtonText.getLocalBounds();
  m_exitButtonText.setOrigin({exitPos.position.x + exitPos.size.x / 2.f,
                              exitPos.position.y + exitPos.size.y / 2.f});
  m_exitButtonText.setPosition({winWidth / 2.f, winHeight / 2.f + 250.f});
  m_exitButton.setSize({exitPos.size.x + 20.f, exitPos.size.y + 20.f});
  m_exitButton.setOrigin(
      {m_exitButton.getSize().x / 2.f, m_exitButton.getSize().y / 2.f});
  m_exitButton.setPosition(m_exitButtonText.getPosition());
  m_exitButton.setFillColor(sf::Color(0, 255, 0, 100));
  m_exitButton.setOutlineColor(sf::Color::White);
  m_exitButton.setOutlineThickness(5.f);
}

int Menu::mouseClickPos(float mouseX, float mouseY, GameState gameState,
                        const GameSettings &) {
  sf::Vector2f pos(mouseX, mouseY);
  if (gameState == GameState::MainMenu || gameState == GameState::Paused) {
    if (m_playButton.getGlobalBounds().contains(pos))
      return 1;
    if (m_settingsButton.getGlobalBounds().contains(pos))
      return 2;
    if (m_exitButton.getGlobalBounds().contains(pos))
      return 9;
    return 0;
  }
  if (gameState == GameState::Settings) {
    if (m_languageButton.getGlobalBounds().contains(pos))
      return 10;
    if (m_controlsButton.getGlobalBounds().contains(pos))
      return 11;
    if (m_difficultyButton.getGlobalBounds().contains(pos))
      return m_isDifficultyLocked ? 0 : 3;
    if (m_vsyncButton.getGlobalBounds().contains(pos))
      return 5;
    if (m_musicButton.getGlobalBounds().contains(pos))
      return 4;
    if (m_sfxButton.getGlobalBounds().contains(pos))
      return 12;
    if (m_fpsCounterButton.getGlobalBounds().contains(pos))
      return 6;
    if (m_hitboxButton.getGlobalBounds().contains(pos))
      return 7;
    if (m_backButton.getGlobalBounds().contains(pos))
      return 8;
    return 0;
  }
  if (gameState == GameState::GameOver) {
    if (m_playButton.getGlobalBounds().contains(pos))
      return 1;
    if (m_exitButton.getGlobalBounds().contains(pos))
      return 9;
    return 0;
  }
  if (gameState == GameState::Controls) {
    if (m_controlsBackButton.getGlobalBounds().contains(pos))
      return 8;
    return 0;
  }
  return 0;
}

void Menu::draw(sf::RenderWindow &window, GameState gameState) {
  window.draw(m_menuBG);

  bool showBGSprite =
      (gameState == GameState::MainMenu || gameState == GameState::Paused ||
       gameState == GameState::Settings || gameState == GameState::Controls);
  if (showBGSprite)
    window.draw(m_menuBGSprite);

  int activeIdx = (m_inputMode == InputMode::Mouse) ? m_hoveredButtonIndex
                                                    : m_focusedButtonIndex;

  bool isPressed = false;
  if (m_inputMode == InputMode::Mouse) {
    isPressed = window.hasFocus() &&
                sf::Mouse::isButtonPressed(sf::Mouse::Button::Left) &&
                m_activeSlider == -1;
  } else {
    isPressed = window.hasFocus() &&
                (sf::Joystick::isButtonPressed(0, 0) ||
                 sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter));
  }

  auto drawBtn = [&](sf::RectangleShape &btn, bool isActive,
                     bool isBtnPressed) {
    applyFocusOutline(btn, isActive, isBtnPressed);
    sf::Color origFill = btn.getFillColor();
    sf::Color fill = origFill;
    fill.a = static_cast<uint8_t>((fill.a * m_globalAlpha) / 255);
    btn.setFillColor(fill);

    sf::Color origOut = btn.getOutlineColor();
    sf::Color out = origOut;
    out.a = static_cast<uint8_t>((out.a * m_globalAlpha) / 255);
    btn.setOutlineColor(out);

    window.draw(btn);
    if (isActive && isBtnPressed) {
      sf::RectangleShape overlay = btn;
      overlay.setFillColor(
          sf::Color(0, 0, 0, static_cast<uint8_t>(100 * m_globalAlpha / 255)));
      overlay.setOutlineColor(sf::Color::Transparent);
      window.draw(overlay);
    }

    btn.setFillColor(origFill);
    btn.setOutlineColor(origOut);
  };

  auto drawBtnText = [&](const sf::RectangleShape &btn, sf::Text &t1,
                         sf::Text *t2 = nullptr) {
    sf::Color origC1 = t1.getFillColor();
    sf::Color c1 = origC1;
    c1.a = static_cast<uint8_t>((c1.a * m_globalAlpha) / 255);
    t1.setFillColor(c1);

    sf::Color origOc1 = t1.getOutlineColor();
    sf::Color oc1 = origOc1;
    oc1.a = static_cast<uint8_t>((oc1.a * m_globalAlpha) / 255);
    t1.setOutlineColor(oc1);

    sf::Color origC2, origOc2;
    if (t2) {
      origC2 = t2->getFillColor();
      sf::Color c2 = origC2;
      c2.a = static_cast<uint8_t>((c2.a * m_globalAlpha) / 255);
      t2->setFillColor(c2);

      origOc2 = t2->getOutlineColor();
      sf::Color oc2 = origOc2;
      oc2.a = static_cast<uint8_t>((oc2.a * m_globalAlpha) / 255);
      t2->setOutlineColor(oc2);
    }

    sf::Vector2f pos = btn.getPosition();
    sf::Vector2f s = btn.getScale();
    sf::RenderStates states;
    states.transform.translate(pos).scale(s).translate(-pos);
    window.draw(t1, states);
    if (t2)
      window.draw(*t2, states);

    t1.setFillColor(origC1);
    t1.setOutlineColor(origOc1);
    if (t2) {
      t2->setFillColor(origC2);
      t2->setOutlineColor(origOc2);
    }
  };

  auto drawSliderRow = [&](sf::RectangleShape &btn, sf::Text &label,
                           sf::RectangleShape &track, sf::RectangleShape &fill,
                           sf::CircleShape &knob, sf::Text &valText,
                           bool isActive) {
    drawBtn(btn, isActive, isPressed && m_activeSlider == -1);
    sf::Vector2f pos = btn.getPosition();
    sf::Vector2f s = btn.getScale();
    sf::RenderStates states;
    states.transform.translate(pos).scale(s).translate(-pos);

    drawBtnText(btn, label, &valText);
    window.draw(track, states);
    window.draw(fill, states);
    window.draw(knob, states);

    if (isActive && m_inputMode != InputMode::Mouse) {
      sf::Text hint(m_currentUa ? m_menuFontUA : m_menuFont);
      hint.setCharacterSize(24);
      hint.setFillColor(sf::Color(255, 220, 100));
      hint.setOutlineColor(sf::Color::Black);
      hint.setOutlineThickness(2.0f);
      hint.setString("< >");
      sf::FloatRect hb = hint.getLocalBounds();
      hint.setOrigin({hb.position.x + hb.size.x / 2.f, hb.position.y + hb.size.y / 2.f});
      hint.setPosition(
          {track.getPosition().x + track.getSize().x / 2.f,
           track.getPosition().y - 20.f});
      window.draw(hint, states);
    }
  };

  if (gameState == GameState::Controls) {
    window.draw(m_controlsTitle);
    window.draw(m_controlsContent);
    drawBtn(m_controlsBackButton, activeIdx == 0, isPressed);
    drawBtnText(m_controlsBackButton, m_controlsBackText);
    return;
  }

  window.draw(m_gameNameLogo);

  if (gameState == GameState::Settings) {
    struct Item {
      sf::RectangleShape *btn;
      sf::Text *t1;
      sf::Text *t2;
      int idx;
    };
    Item items[] = {
        {&m_languageButton, &m_languageText, &m_languageValueText, 0},
        {&m_controlsButton, &m_controlsButtonText, nullptr, 1},
        {&m_difficultyButton, &m_difficultyText, &m_difficultyValueText, 2},
        {&m_vsyncButton, &m_vsyncText, &m_vsyncValueText, 3},
        {&m_fpsCounterButton, &m_fpsCounterText, &m_fpsCounterValueText, 6},
        {&m_hitboxButton, &m_hitboxText, &m_hitboxValueText, 7},
        {&m_backButton, &m_backButtonText, nullptr, 8},
    };
    for (auto &item : items) {
      drawBtn(*item.btn, activeIdx == item.idx, isPressed);
      drawBtnText(*item.btn, *item.t1, item.t2);
    }

    drawSliderRow(m_musicButton, m_musicText, m_musicSliderTrack,
                  m_musicSliderFill, m_musicSliderKnob, m_musicValueText,
                  activeIdx == 4);
    drawSliderRow(m_sfxButton, m_sfxText, m_sfxSliderTrack, m_sfxSliderFill,
                  m_sfxSliderKnob, m_sfxValueText, activeIdx == 5);
  } else if (gameState == GameState::GameOver) {
    drawBtn(m_playButton, activeIdx == 0, isPressed);
    drawBtn(m_exitButton, activeIdx == 1, isPressed);
    drawBtnText(m_playButton, m_playButtonText);
    drawBtnText(m_exitButton, m_exitButtonText);
  } else {
    drawBtn(m_playButton, activeIdx == 0, isPressed);
    drawBtn(m_settingsButton, activeIdx == 1, isPressed);
    drawBtn(m_exitButton, activeIdx == 2, isPressed);
    drawBtnText(m_playButton, m_playButtonText);
    drawBtnText(m_settingsButton, m_settingsButtonText);
    drawBtnText(m_exitButton, m_exitButtonText);
  }
}
