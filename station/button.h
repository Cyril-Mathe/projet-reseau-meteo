#pragma once

enum class ButtonEvent { None, ShortPress, ResetHold };

void setupButton();
ButtonEvent handleButton();
bool isButtonDown();
