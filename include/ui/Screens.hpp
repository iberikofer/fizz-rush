#pragma once
#include "core/Settings.hpp"
#include "ui/Menu.hpp"
#include <SFML/Graphics.hpp>

namespace Screens {
void drawDisclaimerScreen(sf::RenderWindow &window, float viewW, float viewH,
                          const GameSettings &settings, const sf::Font &fontEN,
                          const sf::Font &fontUA, InputMode inputMode,
                          float uiPulseTime);

void drawStoryScreen(sf::RenderWindow &window, float viewW, float viewH,
                     const GameSettings &settings, const sf::Font &fontEN,
                     const sf::Font &fontUA, const sf::String &fullText,
                     const sf::String &visibleText, bool typewriterDone,
                     InputMode inputMode, float uiPulseTime);

void drawSkipCutscenePrompt(sf::RenderWindow &window, float viewW, float viewH,
                            const GameSettings &settings,
                            const sf::Font &fontEN, const sf::Font &fontUA,
                            InputMode inputMode, bool skipped,
                            bool animating, float animTimer, float holdTimer);
} // namespace Screens

