#ifndef FKM_CONFIG_H
#define FKM_CONFIG_H

#define FKM_USB_VID 0xCAFE
#define FKM_USB_PID 0x4004
#define FKM_MANUFACTURER "Dell"
#define FKM_PRODUCT "Dell Wired Mouse"

#define FKM_REPORT_ID_KEYBOARD 1
#define FKM_REPORT_ID_MOUSE 2

#define FKM_TICK_MS 75
#define FKM_LONG_PRESS_MS 2000

#define FKM_SCREEN_WIDTH 1920
#define FKM_SCREEN_HEIGHT 1080

#define FKM_KEY(letter) ((letter) - 'a' + 0x04)  // 'a'..'z'
#define FKM_KEY_ENTER 0x28
#define FKM_KEY_SPACE 0x2C
#define FKM_KEY_CAPS_LOCK 0x39

#define FKM_KEY_SEQUENCE                                                     \
  FKM_KEY_CAPS_LOCK, FKM_KEY('t'), FKM_KEY_CAPS_LOCK, FKM_KEY('e'),          \
      FKM_KEY('x'), FKM_KEY('t'), FKM_KEY_SPACE, FKM_KEY('f'), FKM_KEY('r'), \
      FKM_KEY('o'), FKM_KEY('m'), FKM_KEY_SPACE, FKM_KEY('f'), FKM_KEY('a'), \
      FKM_KEY('k'), FKM_KEY('e'), FKM_KEY_SPACE, FKM_KEY('k'), FKM_KEY('e'), \
      FKM_KEY('y'), FKM_KEY('b'), FKM_KEY('o'), FKM_KEY('a'), FKM_KEY('r'),  \
      FKM_KEY('d'), FKM_KEY_ENTER, FKM_KEY_ENTER

#endif
