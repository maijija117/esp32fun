#pragma once
#include <LovyanGFX.hpp>

class LGFX : public lgfx::LGFX_Device {
public:
  lgfx::Panel_ST7789 _panel;
  lgfx::Bus_Parallel8 _bus;

  LGFX(void) {
    { // Bus config
      auto cfg = _bus.config();
      cfg.freq_write = 40000000;
      cfg.pin_wr  = 8;
      cfg.pin_rd  = 9;
      cfg.pin_rs  = 7;

      cfg.pin_d0 = 39;
      cfg.pin_d1 = 40;
      cfg.pin_d2 = 41;
      cfg.pin_d3 = 42;
      cfg.pin_d4 = 45;
      cfg.pin_d5 = 46;
      cfg.pin_d6 = 47;
      cfg.pin_d7 = 48;

      _bus.config(cfg);
      _panel.setBus(&_bus);
    }

    { // Panel config
      auto cfg = _panel.config();
      cfg.pin_cs   = 6;
      cfg.pin_rst  = 5;
      cfg.panel_width  = 170;
      cfg.panel_height = 320;
      cfg.offset_x = 35;
      cfg.offset_y = 0;
      cfg.invert = true;

      _panel.config(cfg);
    }

    setPanel(&_panel);
  }
};
