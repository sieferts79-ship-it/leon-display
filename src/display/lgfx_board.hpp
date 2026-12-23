#pragma once

#include <LovyanGFX.hpp>

// Panel wiring of the diymore ESP32 board, see docs/hardware.md.
namespace board {
constexpr int kPinMosi = 23;
constexpr int kPinSclk = 18;
constexpr int kPinCs = 15;
constexpr int kPinDc = 2;
constexpr int kPinRst = 4;
constexpr int kPinBacklight = 32;
constexpr int kPinBoot = 0;
}  // namespace board

class BoardDisplay : public lgfx::LGFX_Device {
 public:
  BoardDisplay() {
    {
      auto cfg = bus_.config();
      cfg.spi_host = VSPI_HOST;
      cfg.spi_mode = 0;
      cfg.freq_write = 40000000;
      cfg.spi_3wire = true;
      cfg.use_lock = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = board::kPinSclk;
      cfg.pin_mosi = board::kPinMosi;
      cfg.pin_miso = -1;
      cfg.pin_dc = board::kPinDc;
      bus_.config(cfg);
      panel_.setBus(&bus_);
    }
    {
      auto cfg = panel_.config();
      cfg.pin_cs = board::kPinCs;
      cfg.pin_rst = board::kPinRst;
      cfg.pin_busy = -1;
      cfg.panel_width = 170;
      cfg.panel_height = 320;
      cfg.offset_x = 35;  // 170 px panel centred in the 240 px controller memory
      cfg.offset_y = 0;
      cfg.readable = false;
      cfg.invert = true;
      cfg.rgb_order = false;
      cfg.bus_shared = false;
      panel_.config(cfg);
    }
    {
      auto cfg = light_.config();
      cfg.pin_bl = board::kPinBacklight;
      cfg.invert = false;
      cfg.freq = 5000;
      cfg.pwm_channel = 7;
      light_.config(cfg);
      panel_.setLight(&light_);
    }
    setPanel(&panel_);
  }

 private:
  lgfx::Panel_ST7789 panel_;
  lgfx::Bus_SPI bus_;
  lgfx::Light_PWM light_;
};
