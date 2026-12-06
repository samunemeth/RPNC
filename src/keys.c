#include <gint/keyboard.h>

#ifndef CODE_KEYS
#define CODE_KEYS

// Some more key codes that do not overlap with the existing ones and are used
// for the keys with shift.
#define KEY_SQRT 0xB1 // x^0.5
#define KEY_ROTN 0xB2 // x^(1/n)
#define KEY_10PX 0xB3 // 10^x
#define KEY_EXPO 0xB4 // exp(x)
#define KEY_ASIN 0xB5 // asin(x)
#define KEY_ACOS 0xB6 // acos(x)
#define KEY_ATAN 0xB7 // atan(x)
#define KEY_ROT3 0xB8 // x^(1/3)
#define KEY_INVE 0xB9 // 1/x
#define KEY_IMPI 0xBA // Pi, 3.14159265359...
#define KEY_POFF 0xBB // Power Off

// Check whether the touch pressed is a number.
char keyIsNumber(key_event_t event) {
  switch (event.key) {
  case KEY_0:
  case KEY_1:
  case KEY_2:
  case KEY_3:
  case KEY_4:
  case KEY_5:
  case KEY_6:
  case KEY_7:
  case KEY_8:
  case KEY_9:
    return 1;
  }
  return 0;
}

// Key event to a number. Should only be used on keys known to be numbers.
char keyToNumber(key_event_t event) {
  switch (event.key) {
  case KEY_0:
    return 0;
  case KEY_1:
    return 1;
  case KEY_2:
    return 2;
  case KEY_3:
    return 3;
  case KEY_4:
    return 4;
  case KEY_5:
    return 5;
  case KEY_6:
    return 6;
  case KEY_7:
    return 7;
  case KEY_8:
    return 8;
  case KEY_9:
    return 9;
  }
  return 0;
}

// Returns the code for the key pressed taking into account shift modifiers.
unsigned char keyToOpcode(key_event_t event) {
  if (event.shift) {
    switch (event.key) {
    case KEY_SQUARE:
      return KEY_SQRT;
    case KEY_POWER:
      return KEY_ROTN;
    case KEY_LOG:
      return KEY_10PX;
    case KEY_LN:
      return KEY_EXPO;
    case KEY_SIN:
      return KEY_ASIN;
    case KEY_COS:
      return KEY_ACOS;
    case KEY_TAN:
      return KEY_ATAN;
    case KEY_LEFTP:
      return KEY_ROT3;
    case KEY_RIGHTP:
      return KEY_INVE;
    case KEY_EXP:
      return KEY_IMPI;
    case KEY_ACON:
      return KEY_POFF;
    }
  }
  return event.key;
}

#endif
