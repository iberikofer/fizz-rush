#pragma once
#include "core/Settings.hpp"
#include <SFML/Graphics.hpp>
#include <unordered_map>

enum class InputMode { Mouse, Keyboard, Gamepad };

class Menu {
public:
  Menu(float winWidth, float winHeight);
  void loadAssets(float winWidth, float winHeight);
  void setupMenuButtons(GameState gameState, float winWidth, float winHeight,
                        GameSettings &settings, GameState lastGameState);
  int mouseClickPos(float mouseX, float mouseY, GameState gameState,
                    const GameSettings &settings);

  // Returns true if a slider absorbed the click or drag and changed volume
  bool tryStartSliderDrag(float mouseX, float mouseY, GameState gameState,
                          GameSettings &settings, bool &changedVolume);
  bool updateSliderDrag(float mouseX, GameSettings &settings);
  void endSliderDrag();
  bool isDraggingSlider() const { return m_activeSlider != -1; }

  // Returns true if focused button is a volume slider (Music=4, SFX=5)
  bool isFocusedSlider(GameState state) const;
  void switchSettingsColumn();
  void refreshSliders(const GameSettings &settings);

  void setGlobalAlpha(uint8_t alpha) { m_globalAlpha = alpha; }

  // Navigation
  bool moveFocus2D(int dx, int dy, GameState state);
  int getFocusedButtonClickType(GameState state);
  int getFocusedButtonIndex() const { return m_focusedButtonIndex; }
  int getHoveredButtonIndex() const { return m_hoveredButtonIndex; }
  void setFocusedButtonIndex(int index) { m_focusedButtonIndex = index; }
  sf::Vector2f getButtonPosition(int index, GameState state);
  bool updateMouseHover(float x, float y, GameState state);
  void setInputMode(InputMode mode);
  InputMode getInputMode() const;
  void resetFocus(GameState state);
  void syncFocusFromHover(GameState state);

  const sf::Font &getFont() const { return m_menuFont; }
  const sf::Font &getFontUA() const { return m_menuFontUA; }
  const sf::Sprite &getBgSprite() const { return m_menuBGSprite; }
  void updatePulse(float dtSeconds);
  bool consumeHoverSoundFlag();

  void draw(sf::RenderWindow &window, GameState gameState);

private:
  int buttonCount(GameState state) const;
  void applyFocusOutline(sf::RectangleShape &btn, bool active,
                         bool isPressed = false);
  bool applySliderValueAtX(int sliderId, float mouseX, GameSettings &settings);
  void updateSliderVisuals(const GameSettings &settings);

  InputMode m_inputMode = InputMode::Mouse;
  int m_focusedButtonIndex = 0;
  int m_hoveredButtonIndex = -1;
  int m_lastSettingsColumn = 0;
  float m_pulseTimer = 0.f;
  float m_lastDt = 0.016f;
  std::unordered_map<const sf::RectangleShape *, float> m_hoverFactors;
  std::unordered_map<const sf::RectangleShape *, float> m_pressFactors;
  std::unordered_map<const sf::RectangleShape *, float> m_pulseTimers;

  // -1 none, 0 music, 1 sfx
  int m_activeSlider = -1;

  sf::RectangleShape m_menuBG;
  sf::Texture m_menuBGTexture;
  sf::Sprite m_menuBGSprite;
  sf::Font m_menuFont;
  sf::Font m_menuFontUA;
  sf::Text m_gameNameLogo;

  sf::Text m_playButtonText;
  sf::RectangleShape m_playButton;
  sf::Text m_settingsButtonText;
  sf::RectangleShape m_settingsButton;
  sf::Text m_exitButtonText;
  sf::RectangleShape m_exitButton;

  sf::Text m_difficultyText;
  sf::Text m_difficultyValueText;
  sf::RectangleShape m_difficultyButton;
  sf::Text m_musicText;
  sf::Text m_musicValueText;
  sf::RectangleShape m_musicButton;
  sf::RectangleShape m_musicSliderTrack;
  sf::RectangleShape m_musicSliderFill;
  sf::CircleShape m_musicSliderKnob;
  sf::Text m_vsyncText;
  sf::Text m_vsyncValueText;
  sf::RectangleShape m_vsyncButton;
  sf::Text m_fpsCounterText;
  sf::Text m_fpsCounterValueText;
  sf::RectangleShape m_fpsCounterButton;
  sf::Text m_hitboxText;
  sf::Text m_hitboxValueText;
  sf::RectangleShape m_hitboxButton;
  sf::Text m_languageText;
  sf::Text m_languageValueText;
  sf::RectangleShape m_languageButton;
  sf::Text m_controlsButtonText;
  sf::RectangleShape m_controlsButton;
  sf::Text m_backButtonText;
  sf::RectangleShape m_backButton;
  sf::Text m_sfxText;
  sf::Text m_sfxValueText;
  sf::RectangleShape m_sfxButton;
  sf::RectangleShape m_sfxSliderTrack;
  sf::RectangleShape m_sfxSliderFill;
  sf::CircleShape m_sfxSliderKnob;

  sf::Text m_controlsTitle;
  sf::Text m_controlsContent;
  sf::Text m_controlsBackText;
  sf::RectangleShape m_controlsBackButton;

  bool m_isDifficultyLocked = false;
  bool m_currentUa = false;
  uint8_t m_globalAlpha = 255;
  bool m_wantsToPlayHoverSound = false;
};
