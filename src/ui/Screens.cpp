#include "ui/Screens.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace Screens {
void drawDisclaimerScreen(sf::RenderWindow &window, float viewW, float viewH,
                          const GameSettings &settings, const sf::Font &fontEN,
                          const sf::Font &fontUA, InputMode inputMode,
                          float uiPulseTime) {
  bool ua = settings.ukrainianLanguage;
  const sf::Font &font = ua ? fontUA : fontEN;

  std::string warningStr;
  std::string disclaimerStr;
  std::string dodgeStr;

  if (ua) {
    warningStr = "!!! УВАГА: ФОТОЧУТЛИВІСТЬ !!!\n"
                 "Ця гра містить спалахи світла та яскраві кольори,\n"
                 "які можуть вплинути на людей з епілепсією.\n"
                 "Якщо ви схильні до нападів - проконсультуйтесь з лікарем.\n";

    disclaimerStr =
        "КАТСЦЕНИ:\n"
        "Сюжетні відео-катсцени програються прямо всередині гри перед\n"
        "кожним епізодом. Їх можна пропустити, затиснувши Enter або A (PS: X).\n\n"
        "МЕДІА-МАТЕРІАЛИ:\n"
        "Всі фони та відео були згенеровані за допомогою штучного "
        "інтелекту.\n\n"
        "КЕРУВАННЯ:\n"
        "В кожному епізоді буде РІЗНА механіка керування.";

    dodgeStr = "ГОЛОВНЕ, ЩО ВАМ ТРЕБА ЗНАТИ: УХИЛЯЙТЕСЬ!";
  } else {
    warningStr = "!!! WARNING: PHOTOSENSITIVITY !!!\n"
                 "This game contains flashing lights and bright colors\n"
                 "that may affect people with epilepsy or photosensitivity.\n"
                 "If you are prone to seizures, please consult a doctor.\n";

    disclaimerStr =
        "CUTSCENES:\n"
        "Story cutscenes play directly inside the game before each episode.\n"
        "You can skip them by holding Enter or Button A (PS: X).\n\n"
        "MEDIA CONTENT:\n"
        "All backgrounds and videos were generated using artificial "
        "intelligence.\n\n"
        "CONTROLS:\n"
        "Each episode will have a DIFFERENT gameplay mechanic.";

    dodgeStr = "THE MAIN THING TO KNOW: DODGE!";
  }

  sf::Text warningText(font);
  warningText.setCharacterSize(32);
  warningText.setFillColor(sf::Color(255, 230, 80));
  warningText.setString(
      sf::String::fromUtf8(warningStr.begin(), warningStr.end()));
  warningText.setLineSpacing(1.3f);
  sf::FloatRect wBounds = warningText.getLocalBounds();
  warningText.setOrigin(
      {wBounds.position.x + wBounds.size.x / 2.f, wBounds.position.y});
  warningText.setPosition({viewW / 2.f, 40.f});
  window.draw(warningText);

  sf::Text mainText(font);
  mainText.setCharacterSize(30);
  mainText.setFillColor(sf::Color::White);
  mainText.setString(
      sf::String::fromUtf8(disclaimerStr.begin(), disclaimerStr.end()));
  mainText.setLineSpacing(1.3f);
  sf::FloatRect bounds = mainText.getLocalBounds();
  mainText.setOrigin(
      {bounds.position.x + bounds.size.x / 2.f, bounds.position.y});
  mainText.setPosition({viewW / 2.f, 40.f + wBounds.size.y + 15.f});
  window.draw(mainText);

  std::string confirmStr;
  if (inputMode == InputMode::Gamepad) {
    confirmStr =
        ua ? "[ Щоб продовжити натисніть Кнопку A (PlayStation: X) ]\n"
             "[ Щоб повернутись в меню натисніть Кнопку B (PlayStation: O) ]"
           : "[ To continue press Button A (PlayStation: X) ]\n"
             "[ To return to menu press Button B (PlayStation: O) ]";
  } else {
    confirmStr = ua ? "[ Щоб продовжити натисніть Enter ]\n"
                      "[ Щоб повернутись в меню натисніть Escape ]"
                    : "[ To continue press Enter ]\n"
                      "[ To return to menu press Escape ]";
  }

  sf::Text confirmText(font);
  confirmText.setCharacterSize(28);
  confirmText.setLineSpacing(1.3f);
  float pulse = std::sin(uiPulseTime * 3.0f) * 0.5f + 0.5f;
  uint8_t ca = static_cast<uint8_t>(160 + pulse * 95);
  confirmText.setFillColor(sf::Color(255, 220, 100, ca));
  confirmText.setString(
      sf::String::fromUtf8(confirmStr.begin(), confirmStr.end()));

  sf::FloatRect cBounds = confirmText.getLocalBounds();
  confirmText.setOrigin({cBounds.position.x + cBounds.size.x / 2.f,
                         cBounds.position.y + cBounds.size.y});
  confirmText.setPosition({viewW / 2.f, viewH - 30.f});

  sf::Text dodgeText(font);
  dodgeText.setCharacterSize(30);
  dodgeText.setFillColor(sf::Color::White);
  dodgeText.setString(sf::String::fromUtf8(dodgeStr.begin(), dodgeStr.end()));
  sf::FloatRect dBounds = dodgeText.getLocalBounds();
  dodgeText.setOrigin({dBounds.position.x + dBounds.size.x / 2.f,
                       dBounds.position.y + dBounds.size.y / 2.f});

  float mainTextBottom = mainText.getPosition().y + bounds.size.y;
  float confirmTextTop = confirmText.getPosition().y - cBounds.size.y;
  float middleY = mainTextBottom + (confirmTextTop - mainTextBottom) / 2.f;
  dodgeText.setPosition({viewW / 2.f, middleY});

  window.draw(dodgeText);
  window.draw(confirmText);
}

void drawStoryScreen(sf::RenderWindow &window, float viewW, float viewH,
                     const GameSettings &settings, const sf::Font &fontEN,
                     const sf::Font &fontUA, const sf::String &fullText,
                     const sf::String &visibleText, bool typewriterDone,
                     InputMode inputMode, float uiPulseTime) {
  bool ua = settings.ukrainianLanguage;
  const sf::Font &font = ua ? fontUA : fontEN;

  sf::Text storyText(font);
  storyText.setCharacterSize(26);
  storyText.setFillColor(sf::Color::White);
  storyText.setString(visibleText);
  storyText.setLineSpacing(1.4f);

  sf::Text fullMeasure(font);
  fullMeasure.setCharacterSize(26);
  fullMeasure.setString(fullText);
  fullMeasure.setLineSpacing(1.4f);

  sf::FloatRect fullBounds = fullMeasure.getLocalBounds();
  storyText.setOrigin(
      {fullBounds.position.x + fullBounds.size.x / 2.f, fullBounds.position.y});
  storyText.setPosition({viewW / 2.f, 80.f});
  window.draw(storyText);

  if (typewriterDone) {
    std::string continueStr;
    if (inputMode == InputMode::Gamepad) {
      continueStr =
          ua ? "[ Натисніть Кнопку A (PlayStation: X), щоб продовжити ]"
             : "[ Press Button A (PlayStation: X) to continue ]";
    } else {
      continueStr = ua ? "[ Натисніть Enter, щоб продовжити ]"
                       : "[ Press Enter to continue ]";
    }

    sf::Text continueText(font);
    continueText.setCharacterSize(26);
    float pulse = std::sin(uiPulseTime * 3.0f) * 0.5f + 0.5f;
    uint8_t ca = static_cast<uint8_t>(160 + pulse * 95);
    continueText.setFillColor(sf::Color(255, 220, 100, ca));
    continueText.setString(
        sf::String::fromUtf8(continueStr.begin(), continueStr.end()));

    sf::FloatRect cBounds = continueText.getLocalBounds();
    continueText.setOrigin({cBounds.position.x + cBounds.size.x / 2.f,
                            cBounds.position.y + cBounds.size.y});
    continueText.setPosition({viewW / 2.f, viewH - 40.f});
    window.draw(continueText);
  }
}

void drawSkipCutscenePrompt(sf::RenderWindow &window, float viewW, float viewH,
                            const GameSettings &settings,
                            const sf::Font &fontEN, const sf::Font &fontUA,
                            InputMode inputMode, bool skipped,
                            bool animating, float animTimer, float holdTimer) {
  bool ua = settings.ukrainianLanguage;
  sf::Text skipText(ua ? fontUA : fontEN);
  skipText.setCharacterSize(22);
  skipText.setFillColor(sf::Color(200, 200, 200, 200));
  skipText.setOutlineColor(sf::Color::Black);
  skipText.setOutlineThickness(2.0f);

  sf::String str;
  if (inputMode == InputMode::Gamepad) {
    str = ua ? U"[Затисніть кнопку A (PlayStation: X), щоб пропустити катсцену]"
             : U"[Hold Button A (PlayStation: X) to skip cutscene]";
  } else {
    str = ua ? U"[Затисніть Enter, щоб пропустити катсцену]"
             : U"[Hold Enter to skip cutscene]";
  }

  if (skipped || (animating && animTimer >= 2.0f)) {
    str = ua ? U"[Катсцена буде пропущена]" : U"[Cutscene will be skipped]";
    skipText.setFillColor(sf::Color(255, 200, 100, 235));
  }

  skipText.setString(str);
  sf::FloatRect skipBounds = skipText.getLocalBounds();
  skipText.setOrigin({skipBounds.position.x + skipBounds.size.x,
                      skipBounds.position.y + skipBounds.size.y});
  skipText.setPosition({viewW - 30.f, viewH - 45.f});
  window.draw(skipText);

  if (animating && !skipped && animTimer < 2.0f) {
    float progress = std::min(holdTimer / 1.0f, 1.0f);
    float barWidth = skipBounds.size.x;
    float barHeight = 6.f;

    sf::RectangleShape barBg({barWidth, barHeight});
    barBg.setOrigin({barWidth, 0.f});
    barBg.setPosition({viewW - 30.f, viewH - 35.f});
    barBg.setFillColor(sf::Color::Transparent);
    barBg.setOutlineThickness(1.f);
    barBg.setOutlineColor(sf::Color(200, 200, 200, 200));

    sf::RectangleShape barFill({barWidth * progress, barHeight});
    barFill.setPosition({viewW - 30.f - barWidth, viewH - 35.f});
    barFill.setFillColor(sf::Color(255, 220, 100, 235));

    window.draw(barBg);
    window.draw(barFill);
  }
}
} // namespace Screens

