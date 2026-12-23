#include "screens/connection_screen.h"

#include <Arduino.h>

namespace {

using wifi_prov::Phase;
using wifi_prov::SetupStep;

const auto& kTitleFont = fonts::FreeSansBold12pt7b;
const auto& kTextFont = fonts::FreeSans9pt7b;
const auto& kBoldFont = fonts::FreeSansBold9pt7b;
const auto& kSmallFont = fonts::Font2;

void line(BoardDisplay& lcd, const lgfx::IFont& font, int color, int x, int y, const char* text) {
  lcd.setFont(&font);
  lcd.setTextColor(color);
  lcd.drawString(text, x, y);
}

void drawMessage(BoardDisplay& lcd, int color, const char* title, const char* line1, const char* line2) {
  lcd.fillScreen(TFT_BLACK);
  lcd.setTextDatum(textdatum_t::middle_center);
  const int x = lcd.width() / 2;
  line(lcd, kTitleFont, color, x, 50, title);
  line(lcd, kTextFont, TFT_WHITE, x, 92, line1);
  line(lcd, kTextFont, TFT_LIGHTGREY, x, 122, line2);
}

const char* failureText(SetupStep step) {
  switch (step) {
    case SetupStep::kWrongPassword: return "Passwort falsch";
    case SetupStep::kNotFound: return "Nicht gefunden";
    case SetupStep::kFailed: return "Ging nicht";
    default: return nullptr;
  }
}

void drawQrCode(BoardDisplay& lcd, const wifi_prov::Status& status) {
  char payload[96];
  snprintf(payload, sizeof(payload), "{\"ver\":\"v1\",\"name\":\"%s\",\"pop\":\"%s\",\"transport\":\"ble\"}",
           status.deviceName, status.pop);
  lcd.fillScreen(TFT_BLACK);
  const int size = lcd.height();
  lcd.qrcode(payload, 0, 0, size, 1, true);

  lcd.setTextDatum(textdatum_t::top_left);
  const int x = size + 8;
  const char* title = status.hasStoredNetwork ? "WLAN fehlt" : "WLAN-Start";
  const char* hint = failureText(status.step);
  line(lcd, kBoldFont, hint ? TFT_RED : TFT_ORANGE, x, 6, hint ? hint : title);
  line(lcd, kTextFont, TFT_WHITE, x, 32, "Scanne mich");
  line(lcd, kTextFont, TFT_WHITE, x, 52, "mit der App");
  line(lcd, kBoldFont, TFT_CYAN, x, 76, "ESP BLE");
  line(lcd, kBoldFont, TFT_CYAN, x, 96, "Provisioning");
  line(lcd, kSmallFont, TFT_LIGHTGREY, x, 122, "Nur 2,4-GHz-WLAN");
  char manual[32];
  snprintf(manual, sizeof(manual), "Code: %s", status.pop);
  line(lcd, kSmallFont, TFT_LIGHTGREY, x, 138, status.deviceName);
  line(lcd, kSmallFont, TFT_LIGHTGREY, x, 154, manual);
}

void drawSetup(BoardDisplay& lcd, const wifi_prov::Status& status) {
  switch (status.step) {
    case SetupStep::kPhoneConnected:
      drawMessage(lcd, TFT_CYAN, "Handy verbunden", "Such dein WLAN in der App aus", "und gib das Passwort ein");
      break;
    case SetupStep::kTesting:
      drawMessage(lcd, TFT_ORANGE, "Ich probiere es ...", "Verbinde mit dem WLAN", "");
      break;
    case SetupStep::kDone:
      drawMessage(lcd, TFT_GREEN, "Geschafft!", "Das WLAN ist eingerichtet", "");
      break;
    default:
      if (status.phoneConnected && failureText(status.step)) {
        drawMessage(lcd, TFT_RED, failureText(status.step), "Gleich kommt der QR-Code wieder", "Dann noch mal scannen");
        break;
      }
      drawQrCode(lcd, status);
      break;
  }
}

}  // namespace

namespace connection_screen {

void draw(BoardDisplay& lcd, const wifi_prov::Status& status) {
  switch (status.phase) {
    case Phase::kConnecting:
      drawMessage(lcd, TFT_ORANGE, "Verbinde ...", status.ssid, "");
      break;
    case Phase::kSetup:
      drawSetup(lcd, status);
      break;
    case Phase::kConnected:
      drawMessage(lcd, TFT_GREEN, "WLAN verbunden", status.ssid, status.ip);
      break;
    case Phase::kLost:
      drawMessage(lcd, TFT_ORANGE, "WLAN weg", "Ich verbinde mich wieder ...", status.ssid);
      break;
  }
}

void drawResetCountdown(BoardDisplay& lcd, int seconds) {
  char title[32];
  snprintf(title, sizeof(title), "WLAN vergessen in %d", seconds);
  drawMessage(lcd, TFT_RED, title, "Weiter halten: WLAN neu einrichten", "Loslassen: abbrechen");
}

}  // namespace connection_screen
