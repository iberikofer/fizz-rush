#pragma once

enum class PadBtn {
  A = 0,
  B = 1,
  X = 2,
  Y = 3,
  LB = 4,
  RB = 5,
  Select = 6,
  Start = 7
};

namespace InputManager {
PadBtn mapJoystickButtonToPadBtn(unsigned int joystickId,
                                 unsigned int buttonId);
bool isPadButtonPressed(unsigned int joystickId, PadBtn btn);
void setVibration(float left, float right);
} // namespace InputManager

