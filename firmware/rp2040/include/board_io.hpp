#pragma once

#include <cstdint>

#include "bsp/board_api.h"
#include "fkm_config.h"
#include "hardware/gpio.h"
#include "hardware/timer.h"
#include "pico/bootrom.h"

inline auto io_init() -> void {
#ifdef FKM_BUTTON_PIN
  gpio_init(FKM_BUTTON_PIN);
  gpio_set_dir(FKM_BUTTON_PIN, GPIO_IN);
  gpio_pull_up(FKM_BUTTON_PIN);
#endif
}

inline auto button_pressed() -> bool {
#ifdef FKM_BUTTON_PIN
  // The boot-entry diode (D2) couples every falling edge of the flash
  // chip-select onto this pin, pulling it low for a few microseconds.  Only
  // trust a low level that is still there after that glitch has recovered.
  if (gpio_get(FKM_BUTTON_PIN)) {
    return false;
  }
  busy_wait_us_32(50);
  return !gpio_get(FKM_BUTTON_PIN);
#else
  return board_button_read();
#endif
}

// Returns true when a short press is released; a long press enters the
// bootloader.
inline auto button_clicked(uint32_t tick_ms) -> bool {
  constexpr uint32_t long_press_ms = FKM_LONG_PRESS_MS;
  constexpr int debounce_samples = 2;
  static uint32_t held_ms = 0;
  static int low_samples = 0;

  if (button_pressed()) {
    if (++low_samples < debounce_samples) {
      return false;
    }
    held_ms += tick_ms;
    if (held_ms >= long_press_ms) {
      reset_usb_boot(0, 0);
    }
    return false;
  }

  const bool clicked = held_ms > 0;
  held_ms = 0;
  low_samples = 0;
  return clicked;
}
