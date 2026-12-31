#include "core/InputManager.hpp"
#include <SFML/Window/Joystick.hpp>
#include <cstdint>
#include <string>

#ifdef _WIN32
extern "C" {
struct XINPUT_VIBRATION {
  uint16_t wLeftMotorSpeed;
  uint16_t wRightMotorSpeed;
};
uint32_t __stdcall XInputSetState(uint32_t dwUserIndex,
                                  XINPUT_VIBRATION *pVibration);
}
#endif

namespace InputManager {
namespace {
bool isPlayStationController(unsigned int joystickId) {
  sf::Joystick::Identification id = sf::Joystick::getIdentification(joystickId);
  std::string name = id.name.toAnsiString();
  return (name.find("Sony") != std::string::npos ||
          name.find("DualShock") != std::string::npos ||
          name.find("DualSense") != std::string::npos);
}
} // namespace

PadBtn mapJoystickButtonToPadBtn(unsigned int joystickId,
                                 unsigned int buttonId) {
  if (!sf::Joystick::isConnected(joystickId))
    return static_cast<PadBtn>(buttonId);

  if (isPlayStationController(joystickId)) {
    switch (buttonId) {
    case 1:
      return PadBtn::A;
    case 2:
      return PadBtn::B;
    case 0:
      return PadBtn::X;
    case 3:
      return PadBtn::Y;
    case 4:
      return PadBtn::LB;
    case 5:
      return PadBtn::RB;
    case 8:
      return PadBtn::Select;
    case 9:
      return PadBtn::Start;
    default:
      return static_cast<PadBtn>(buttonId);
    }
  }
  return static_cast<PadBtn>(buttonId);
}

bool isPadButtonPressed(unsigned int joystickId, PadBtn btn) {
  if (!sf::Joystick::isConnected(joystickId))
    return false;

  unsigned int physicalBtn = static_cast<unsigned int>(btn);
  if (isPlayStationController(joystickId)) {
    switch (btn) {
    case PadBtn::A:
      physicalBtn = 1;
      break;
    case PadBtn::B:
      physicalBtn = 2;
      break;
    case PadBtn::X:
      physicalBtn = 0;
      break;
    case PadBtn::Y:
      physicalBtn = 3;
      break;
    case PadBtn::LB:
      physicalBtn = 4;
      break;
    case PadBtn::RB:
      physicalBtn = 5;
      break;
    case PadBtn::Select:
      physicalBtn = 8;
      break;
    case PadBtn::Start:
      physicalBtn = 9;
      break;
    default:
      break;
    }
  }
  return sf::Joystick::isButtonPressed(joystickId, physicalBtn);
}

void setVibration(float left, float right) {
#ifdef _WIN32
  XINPUT_VIBRATION vibration = {0, 0};
  vibration.wLeftMotorSpeed = static_cast<uint16_t>(left * 65535.f);
  vibration.wRightMotorSpeed = static_cast<uint16_t>(right * 65535.f);
  XInputSetState(0, &vibration);
#else
  (void)left;
  (void)right;
#endif
}
} // namespace InputManager

