#include <gint/display.h>

#ifndef CODE_DISP
#define CODE_DISP

// clang-format off
unsigned char upArrow[8] = {
  0b00001000,
  0b00011100,
  0b00101010,
  0b00001000,
  0b00001000,
  0b00001000,
  0b00001000,
  0b00000000,
};
unsigned char downArrow[8] = {
  0b00000000,
  0b00001000,
  0b00001000,
  0b00001000,
  0b00001000,
  0b00101010,
  0b00011100,
  0b00001000,
};
// clang-format on

// WARN: Matrix must be 8x8.
void dblit(unsigned char *matrix, int x, int y, int color) {
  for (int j = 0; j < 8; j++) {
    for (int i = 0; i < 8; i++) {
      if ((matrix[j] << i) & 0b10000000)
        dpixel(x + i, y + j, color);
    }
  };
}

#endif
