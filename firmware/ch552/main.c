/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2025 David Alvarez Rosa (david.alvarezrosa.com)
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 *
 */

#include <stdint.h>

#include "ch552.h"
#include "fkm_config.h"

#if !defined(FKM_KEYBOARD) && !defined(FKM_MOUSE)
#error "Define FKM_KEYBOARD and/or FKM_MOUSE"
#endif

#define EP0_SIZE 64
#define EP1_SIZE 16

__xdata __at(0x0000) uint8_t ep0_buf[EP0_SIZE];
__xdata __at(0x0040) uint8_t ep1_buf[EP1_SIZE];

static volatile uint16_t ms_ticks;

void timer0_isr(void) __interrupt(INT_NO_TMR0) {
  TH0 = (65536 - 1000) >> 8;
  TL0 = (65536 - 1000) & 0xFF;
  ++ms_ticks;
}

static uint16_t millis(void) {
  uint16_t t;
  ET0 = 0;
  t = ms_ticks;
  ET0 = 1;
  return t;
}

static void delay_ms(uint16_t ms) {
  uint16_t start = millis();
  while ((uint16_t)(millis() - start) < ms) {
  }
}

#define LE16(x) (x) & 0xFF, (x) >> 8

static __code const uint8_t desc_device[] = {
    18, 0x01, 0x00, 0x02, 0x00, 0x00, 0x00, EP0_SIZE,
    // VID, PID, version, string indexes, configurations
    LE16(FKM_USB_VID), LE16(FKM_USB_PID), 0x00, 0x01, 1, 2, 0, 1};

static __code const uint8_t desc_hid_report[] = {
    // Keyboard
    0x05, 0x01, 0x09, 0x06, 0xA1, 0x01, 0x85, FKM_REPORT_ID_KEYBOARD, 0x05,
    0x07, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00, 0x25, 0x01, 0x95, 0x08, 0x75,
    0x01, 0x81, 0x02, 0x95, 0x01, 0x75, 0x08, 0x81, 0x01, 0x05, 0x08, 0x19,
    0x01, 0x29, 0x05, 0x95, 0x05, 0x75, 0x01, 0x91, 0x02, 0x95, 0x01, 0x75,
    0x03, 0x91, 0x01, 0x05, 0x07, 0x19, 0x00, 0x2A, 0xFF, 0x00, 0x15, 0x00,
    0x26, 0xFF, 0x00, 0x95, 0x06, 0x75, 0x08, 0x81, 0x00, 0xC0,
    // Mouse
    0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x85, FKM_REPORT_ID_MOUSE, 0x09, 0x01,
    0xA1, 0x00, 0x05, 0x09, 0x19, 0x01, 0x29, 0x05, 0x15, 0x00, 0x25, 0x01,
    0x95, 0x05, 0x75, 0x01, 0x81, 0x02, 0x95, 0x01, 0x75, 0x03, 0x81, 0x01,
    0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08,
    0x95, 0x02, 0x81, 0x06, 0x09, 0x38, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08,
    0x95, 0x01, 0x81, 0x06, 0x05, 0x0C, 0x0A, 0x38, 0x02, 0x15, 0x81, 0x25,
    0x7F, 0x75, 0x08, 0x95, 0x01, 0x81, 0x06, 0xC0, 0xC0};

#define CONFIG_TOTAL_LEN (9 + 9 + 9 + 7)
#define HID_DESC_OFFSET 18

static __code const uint8_t desc_config[] = {
    9, 0x02, CONFIG_TOTAL_LEN, 0, 1, 1, 0, 0xA0, 50,
    // Interface 0: HID, no boot protocol
    9, 0x04, 0, 0, 1, 0x03, 0x00, 0x00, 0,
    // HID descriptor
    9, 0x21, 0x11, 0x01, 0, 1, 0x22, LE16(sizeof(desc_hid_report)),
    // Endpoint 1 IN, interrupt, 5 ms
    7, 0x05, 0x81, 0x03, EP1_SIZE, 0, 5};

static __code const char str_manufacturer[] = FKM_MANUFACTURER;
static __code const char str_product[] = FKM_PRODUCT;

_Static_assert(sizeof(desc_hid_report) < 256 &&
                   sizeof(desc_hid_report) % EP0_SIZE != 0,
               "ep0 code assumes 8-bit lengths and no trailing ZLP");
_Static_assert(sizeof(str_product) * 2 < EP0_SIZE &&
                   sizeof(str_manufacturer) * 2 < EP0_SIZE,
               "string descriptors must fit one ep0 packet");

static __code const uint8_t* ep0_src;
static uint8_t ep0_left;
static uint8_t dev_addr;
static uint8_t config_value;
static __bit remote_wakeup_en;
static __bit suspended;

#define EP0_ARM (bUEP_R_TOG | bUEP_T_TOG | UEP_R_RES_ACK | UEP_T_RES_ACK)

static void ep0_load_next(void) {
  uint8_t n = ep0_left > EP0_SIZE ? EP0_SIZE : ep0_left;
  for (uint8_t i = 0; i < n; ++i) {
    ep0_buf[i] = ep0_src[i];
  }
  ep0_src += n;
  ep0_left -= n;
  UEP0_T_LEN = n;
}

static void ep1_reset(void) { UEP1_CTRL = bUEP_AUTO_TOG | UEP_T_RES_NAK; }

static void handle_setup(void) {
  const uint8_t type = ep0_buf[0];
  const uint8_t request = ep0_buf[1];
  const uint8_t value_l = ep0_buf[2];
  const uint8_t length = ep0_buf[7] ? 255 : ep0_buf[6];
  uint8_t n = 0;
  __code const char* str;

  ep0_left = 0;
  if (USB_RX_LEN != 8) {
    goto stall;
  }
  if ((type & 0x60) == 0x20) {  // HID class
    if (request != 0x09 && request != 0x0A) {
      goto stall;
    }
  } else if ((type & 0x60) != 0) {
    goto stall;
  } else {
    switch (request) {
      case 0x00:  // GET_STATUS
        ep0_buf[0] = (type == 0x80 && remote_wakeup_en) ? 0x02 : 0;
        ep0_buf[1] = 0;
        n = 2;
        break;
      case 0x01:                             // CLEAR_FEATURE
      case 0x03:                             // SET_FEATURE
        if (type == 0x00 && value_l == 1) {  // DEVICE_REMOTE_WAKEUP
          remote_wakeup_en = request == 0x03;
        } else if (type == 0x02 && request == 0x01 && value_l == 0) {
          ep1_reset();  // ENDPOINT_HALT
        } else {
          goto stall;
        }
        break;
      case 0x05:  // SET_ADDRESS
        dev_addr = value_l & 0x7F;
        break;
      case 0x06:  // GET_DESCRIPTOR
        switch (ep0_buf[3]) {
          case 0x01:
            ep0_src = desc_device;
            n = sizeof(desc_device);
            break;
          case 0x02:
            ep0_src = desc_config;
            n = sizeof(desc_config);
            break;
          case 0x03:  // string
            if (value_l > 2) {
              goto stall;
            }
            ep0_buf[2] = 0x09;
            ep0_buf[3] = 0x04;
            n = 4;
            if (value_l) {
              str = value_l == 1 ? str_manufacturer : str_product;
              for (n = 2; *str; ++str) {
                ep0_buf[n++] = *str;
                ep0_buf[n++] = 0;
              }
            }
            ep0_buf[0] = n;
            ep0_buf[1] = 0x03;
            goto send_buf;
          case 0x21:
            ep0_src = desc_config + HID_DESC_OFFSET;
            n = 9;
            break;
          case 0x22:
            ep0_src = desc_hid_report;
            n = sizeof(desc_hid_report);
            break;
          default:
            goto stall;
        }
        ep0_left = n < length ? n : length;
        ep0_load_next();
        UEP0_CTRL = EP0_ARM;
        return;
      case 0x08:  // GET_CONFIGURATION
        ep0_buf[0] = config_value;
        n = 1;
        break;
      case 0x09:  // SET_CONFIGURATION
        if (value_l > 1) {
          goto stall;
        }
        config_value = value_l;
        ep1_reset();
        break;
      default:
        goto stall;
    }
  }
send_buf:
  UEP0_T_LEN = n < length ? n : length;
  UEP0_CTRL = EP0_ARM;
  return;
stall:
  UEP0_CTRL = bUEP_R_TOG | bUEP_T_TOG | UEP_R_RES_STALL | UEP_T_RES_STALL;
}

static void usb_bus_reset(void) {
  USB_DEV_AD = 0;
  UEP0_CTRL = UEP_R_RES_ACK | UEP_T_RES_NAK;
  ep1_reset();
  ep0_left = 0;
  dev_addr = 0;
  config_value = 0;
  remote_wakeup_en = 0;
  suspended = 0;
}

static void usb_poll(void) {
  if (UIF_TRANSFER) {
    switch (USB_INT_ST & (MASK_UIS_TOKEN | MASK_UIS_ENDP)) {
      case UIS_TOKEN_SETUP:
        handle_setup();
        break;
      case UIS_TOKEN_IN:
        if (ep0_left) {
          ep0_load_next();
          UEP0_CTRL ^= bUEP_T_TOG;
        } else {
          USB_DEV_AD = dev_addr;
          UEP0_CTRL = bUEP_R_TOG | UEP_R_RES_ACK | UEP_T_RES_NAK;
        }
        break;
      case UIS_TOKEN_IN | 1:
        UEP1_CTRL |= UEP_T_RES_NAK;
        break;
    }
    UIF_TRANSFER = 0;
  }
  if (UIF_BUS_RST) {
    usb_bus_reset();
    UIF_BUS_RST = 0;
  }
  if (UIF_SUSPEND) {  // also raised on resume
    suspended = (USB_MIS_ST & bUMS_SUSPEND) != 0;
    UIF_SUSPEND = 0;
  }
}

static void usb_init(void) {
  UEP0_DMA_L = (uint16_t)ep0_buf & 0xFF;
  UEP0_DMA_H = (uint16_t)ep0_buf >> 8;
  UEP1_DMA_L = (uint16_t)ep1_buf & 0xFF;
  UEP1_DMA_H = (uint16_t)ep1_buf >> 8;
  UEP4_1_MOD = bUEP1_TX_EN;
  usb_bus_reset();
  UDEV_CTRL = bUD_PD_DIS;
  USB_CTRL = bUC_DEV_PU_EN | bUC_INT_BUSY | bUC_DMA_EN;
  UDEV_CTRL |= bUD_PORT_EN;
  USB_INT_FG = 0xFF;
}

static void usb_remote_wakeup(void) {
  UDEV_CTRL |= bUD_LOW_SPEED;
  delay_ms(5);
  UDEV_CTRL &= ~bUD_LOW_SPEED;
}

static __bit hid_send(const uint8_t* report, uint8_t len) {
  if (!config_value || (UEP1_CTRL & MASK_UEP_T_RES) == UEP_T_RES_ACK) {
    return 0;
  }
  for (uint8_t i = 0; i < len; ++i) {
    ep1_buf[i] = report[i];
  }
  UEP1_T_LEN = len;
  UEP1_CTRL &= ~MASK_UEP_T_RES;
  return 1;
}

static void enter_bootloader(void) {
  P1_4 = 0;
  USB_CTRL = bUC_RESET_SIE | bUC_CLR_ALL;
  UDEV_CTRL = bUD_PD_DIS;
  delay_ms(100);  // let the host see the disconnect
  IE = 0;
  __asm__("ljmp 0x3800");
}

static __bit button_clicked(void) {
  static uint8_t held;
  __bit clicked;

  if (P1_5) {
    if (++held > FKM_LONG_PRESS_MS / FKM_TICK_MS + 1) {
      enter_bootloader();
    }
    return 0;
  }
  clicked = held >= 2;
  held = 0;
  return clicked;
}

static uint16_t rng_state = 0xACE1;

static uint16_t rnd(void) {
  rng_state ^= rng_state << 7;
  rng_state ^= rng_state >> 9;
  rng_state ^= rng_state << 8;
  return rng_state;
}

#ifdef FKM_KEYBOARD
static __code const uint8_t text[] = {FKM_KEY_SEQUENCE};
static uint8_t text_step;
static __bit key_release_pending;

static __bit send_key(uint8_t keycode) {
  uint8_t report[9] = {FKM_REPORT_ID_KEYBOARD, 0, 0, 0, 0, 0, 0, 0, 0};
  report[3] = keycode;
  return hid_send(report, sizeof(report));
}
#endif

#ifdef FKM_MOUSE
// sin(deg) * 127 for deg = 0..90
static __code const int8_t sin_table[91] = {
    0,   2,   4,   7,   9,   11,  13,  15,  18,  20,  22,  24,  26,
    29,  31,  33,  35,  37,  39,  41,  43,  45,  48,  50,  52,  54,
    56,  58,  60,  62,  64,  65,  67,  69,  71,  73,  75,  76,  78,
    80,  82,  83,  85,  87,  88,  90,  91,  93,  94,  96,  97,  99,
    100, 101, 103, 104, 105, 106, 108, 109, 110, 111, 112, 113, 114,
    115, 116, 117, 118, 119, 119, 120, 121, 121, 122, 123, 123, 124,
    124, 125, 125, 125, 126, 126, 126, 127, 127, 127, 127, 127, 127};

static int8_t sin_deg(int16_t deg) {
  if (deg >= 360) deg -= 360;
  if (deg <= 90) return sin_table[deg];
  if (deg <= 180) return sin_table[180 - deg];
  if (deg <= 270) return -sin_table[deg - 180];
  return -sin_table[360 - deg];
}

static int16_t clamp16(int16_t v, int16_t hi) {
  return v < 0 ? 0 : (v > hi ? hi : v);
}

static int16_t heading;
static int16_t mouse_x = FKM_SCREEN_WIDTH / 2;
static int16_t mouse_y = FKM_SCREEN_HEIGHT / 2;
static __bit mouse_pending;
static uint8_t mouse_report[6] = {FKM_REPORT_ID_MOUSE, 0, 0, 0, 0, 0};

static void mouse_step(void) {
  int16_t step, dx, dy;

  heading = (heading + (int16_t)(rnd() % 61) + 330) % 360;
  step =
      (rnd() % 4 == 0) ? (int16_t)(rnd() % 40 + 20) : (int16_t)(rnd() % 16 + 4);
  // |dx|, |dy| <= 59 + 48, so they always fit the int8 report fields.
  dx = (int16_t)sin_deg(heading + 90) * step / 127 +
       (FKM_SCREEN_WIDTH / 2 - mouse_x) / 20;
  dy = (int16_t)sin_deg(heading) * step / 127 +
       (FKM_SCREEN_HEIGHT / 2 - mouse_y) / 20;

  mouse_x = clamp16(mouse_x + dx, FKM_SCREEN_WIDTH - 1);
  mouse_y = clamp16(mouse_y + dy, FKM_SCREEN_HEIGHT - 1);
  mouse_report[2] = (uint8_t)dx;
  mouse_report[3] = (uint8_t)dy;
  mouse_pending = 1;
}
#endif

static void clock_init(void) {
  SAFE_MOD = 0x55;
  SAFE_MOD = 0xAA;
  CLOCK_CFG = (CLOCK_CFG & ~MASK_SYS_CK_SEL) | SYS_CK_12MHZ;
  SAFE_MOD = 0x00;
}

static void timer_init(void) {
  TMOD = (TMOD & 0xF0) | 0x01;  // Fsys/12 = 1 MHz
  TH0 = (65536 - 1000) >> 8;
  TL0 = (65536 - 1000) & 0xFF;
  TR0 = 1;
  ET0 = 1;
  EA = 1;
}

static void gpio_init(void) {
  P1_MOD_OC &= ~0x30;
  P1_DIR_PU = (P1_DIR_PU | 0x10) & ~0x20;
}

void main(void) {
  uint16_t last_tick = 0;
  __bit running = 1;
#ifdef FKM_KEYBOARD
  uint8_t warmup = 1000 / FKM_TICK_MS;
#endif

  clock_init();
  timer_init();
  delay_ms(5);
  gpio_init();
  usb_init();

  while (1) {
    usb_poll();

#ifdef FKM_KEYBOARD
    if (key_release_pending && send_key(0)) {
      key_release_pending = 0;
    }
#endif
#ifdef FKM_MOUSE
    if (mouse_pending && hid_send(mouse_report, sizeof(mouse_report))) {
      mouse_pending = 0;
    }
#endif

    if ((uint16_t)(millis() - last_tick) < FKM_TICK_MS) {
      continue;
    }
    last_tick += FKM_TICK_MS;

    if (button_clicked()) {
      running = !running;
    }
    P1_4 = running;

    if (suspended) {
      if (running && remote_wakeup_en) {
        usb_remote_wakeup();
      }
      continue;
    }
    if (!running || !config_value) {
      continue;
    }

#ifdef FKM_KEYBOARD
    if (warmup) {
      --warmup;
    } else if (!key_release_pending && send_key(text[text_step])) {
      key_release_pending = 1;
      if (++text_step == sizeof(text)) {
        text_step = 0;
      }
    }
#endif
#ifdef FKM_MOUSE
    if (!mouse_pending) {
      mouse_step();
    }
#endif
  }
}
