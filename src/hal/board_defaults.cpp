#include "hal/board.h"

#include <iterator>

// What most boards answer. A board overrides one by defining it in its HAL
// (a strong definition wins over these weak ones).
namespace board {

__attribute__((weak)) bool hasSound() { return true; }
__attribute__((weak)) const char* backupPlaceName() { return "SD card"; }
__attribute__((weak)) bool hasVolume() { return false; }
__attribute__((weak)) void setVolume(uint8_t) {}
__attribute__((weak)) bool systemKeyboard() { return false; }
__attribute__((weak)) void showSystemKeyboard(bool) {}
__attribute__((weak)) void textField(rc::TextKind) {}
__attribute__((weak)) bool systemTextEdit() { return false; }
__attribute__((weak)) void textState(const std::u32string*, size_t, size_t, bool, uint32_t) {}
__attribute__((weak)) void alert(const char*, const std::string&, int64_t) {}
__attribute__((weak)) void accountChanged(bool) {}
__attribute__((weak)) bool checkNow() { return false; }
__attribute__((weak)) bool systemScreen() { return false; }
__attribute__((weak)) bool bigLoginForm() { return false; }
__attribute__((weak)) int roomInputRows() { return 1; }
__attribute__((weak)) bool canOpenUrl() { return false; }
__attribute__((weak)) void openUrl(const char*) {}
__attribute__((weak)) bool emojiKeyOpensActions() { return false; }
__attribute__((weak)) bool fixedTextSize(rc::TextSize&) { return false; }
__attribute__((weak)) bool hasLargeText() { return true; }
__attribute__((weak)) bool tallTouchBar() { return false; }
__attribute__((weak)) bool homeStatus() { return false; }
__attribute__((weak)) bool systemStatus() { return false; }
__attribute__((weak)) bool largerText() { return false; }
__attribute__((weak)) int homeUnreadLines() { return 1; }
__attribute__((weak)) bool postButton() { return false; }
__attribute__((weak)) bool canZoom() { return false; }
__attribute__((weak)) void setZoom(uint8_t) {}
__attribute__((weak)) bool panelSizeChanged() { return false; }
__attribute__((weak)) bool pointerIsMouse() { return false; }
__attribute__((weak)) bool quitHold(uint32_t&, uint32_t&) { return false; }
__attribute__((weak)) float batteryVolts() { return 0.0f; }
__attribute__((weak)) bool setRedraw(void (*)()) { return false; }
__attribute__((weak)) bool hasHaptic() { return false; }
__attribute__((weak)) void haptic(int) {}
__attribute__((weak)) uint8_t defaultRotation() { return 0; }
__attribute__((weak)) bool hasTilt() { return false; }
__attribute__((weak)) bool readTilt(float&, float&, float&) { return false; }
__attribute__((weak)) bool hasPowerLight() { return false; }
__attribute__((weak)) void powerLight(uint8_t) {}
__attribute__((weak)) bool hasCmailLight() { return false; }
__attribute__((weak)) void cmailLight(uint8_t) {}
__attribute__((weak)) const char* cmailLightName() { return "C-Mail light"; }
__attribute__((weak)) bool hasFeedLight() { return false; }
__attribute__((weak)) void feedLight(uint8_t) {}
__attribute__((weak)) const char* feedLightName() { return "Feed light"; }
__attribute__((weak)) bool hasWifiLight() { return false; }
__attribute__((weak)) void wifiLight(uint8_t) {}
__attribute__((weak)) bool hasLedLevel() { return false; }
__attribute__((weak)) bool keysPeek() { return true; }
__attribute__((weak)) const char32_t* menuKeyName() { return U"ctrl"; }
__attribute__((weak)) void ledLevel(uint8_t) {}
__attribute__((weak)) const rc::FunctionKey* functionKeys(size_t& count) {
  count = std::size(rc::kFunctionKeys);
  return rc::kFunctionKeys;
}

}  // namespace board
