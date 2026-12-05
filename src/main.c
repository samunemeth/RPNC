/*
    Benoît Poreaux
*/

#include <gint/bfile.h>
#include <gint/display.h>
#include <gint/gint.h>
#include <gint/keyboard.h>
#include <gint/std/stdio.h>
#include <gint/std/stdlib.h>
#include <math.h>

// The size of all the buffers that will store strings.
// This is the maximum width of the display +1 for the null terminator.
#define TEXT_BUFFER_LENGTH 22

// The size of the pile. This includes the user input buffer.
#define MAX_PILE 7

// Dimensions of the display.
#define HEIGHT 64
#define WIDTH 128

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

// TODO: Why the FUCK is the pile 1 indexed?

// Operations on key codes.
char keyToNumber(key_event_t o);
char keyIsNumber(key_event_t o);
uint keyToOpcode(key_event_t event);

// Conversion operations.
double str2double(char *str, int len);
void long2buffer(unsigned long long nb, char *b);
void double2buffer(double nb, char *buffer);

// Pile operations.
void pileRotateDown(double *pile, char t);
void pileRotateUp(double *pile, char t);
void pileShiftUp(double *pile);
void pileReset(double *pile);
void pileSwapBottom(double *pile);
void pilePush(double val, double *pile);

void PileSwitchRotations(double *pile, int op, unsigned char lastDisplayed);
void doOp(double nb1, double nb2, unsigned char op, double *pile, char NEntered,
          unsigned char *lastDisplayed);
void dispPile(double *pile, char lastDisplayed, char signeInput,
              char *bufferInput);
void resetBuffer(char *buffer);
void mainLoop();
int main();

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
uint keyToOpcode(key_event_t event) {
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

// Returns the double that is represented in a string
double str2double(char *str, int len) {
  double o = 0;
  char ent = 1;
  char exp = 0;
  for (int i = 0; i < len; i++) {
    if (str[i] == '\0')
      break;
    if (str[i] == '.') {
      ent = 0;
      continue;
    } else {
      if (ent) {
        o *= 10;
        o += str[i] - '0';
      } else {
        exp--;
        o += (str[i] - '0') * pow(10, exp);
      }
    }
  }
  return o;
}

// Put a long int into a string
void long2buffer(unsigned long long nb, char *b) {
  if (nb == 0) {
    b[0] = '0';
    b[1] = '\0';
    return;
  }
  unsigned char r = 0;
  while (nb > 0) {
    b[r] = '0' + nb % 10;
    nb = nb / 10;
    r++;
  }
  char tmp;
  for (int i = 0; i < (r) / 2; i++) {
    tmp = b[i];
    b[i] = b[r - 1 - i];
    b[r - 1 - i] = tmp;
  }
  b[r] = '\0';
}

// Put a double into a string.
void double2buffer(double nb, char *buffer) {
  // Put nb into the string buffer. I use that
  // because it seems that sprintf isn't
  // working for floats and doubles...

  char sign = nb / fabs(nb);
  nb = fabs(nb);

  int exp = 0;

  if (nb >= 1000000000) {
    while (nb >= 10 && exp < 255) {
      nb /= 10;
      exp++;
    }
    if (nb >= 10) {
      buffer[0] = 'O';
      buffer[1] = 'V';
      buffer[2] = 'E';
      buffer[3] = 'R';
      buffer[4] = 'F';
      buffer[5] = 'L';
      buffer[6] = 'O';
      buffer[7] = 'W';
      buffer[8] = '\0';
      return;
    }
  }
  if (nb < 1. && nb > 0) {
    while (nb < 1 && exp > -255) {
      nb *= 10;
      exp--;
    }
    if (nb < 1) {
      nb = 0;
      exp = 0;
    }
  }
  unsigned long long ent = (long)(nb);
  unsigned long long dec =
      (unsigned long long)round(((1 + nb - (double)ent) * pow(10, 8)));
  char *buffer1 = malloc(TEXT_BUFFER_LENGTH * sizeof(char));
  char *buffer2 = malloc(TEXT_BUFFER_LENGTH * sizeof(char));
  long2buffer(dec, buffer2);
  if (buffer2[0] == '2')
    ent += 1;
  long2buffer(ent, buffer1);
  buffer2[0] = '.';
  sprintf(buffer, "+%s%sE%d", buffer1, buffer2, exp);
  if (sign < 0)
    buffer[0] = '-';
  free(buffer1);
  buffer1 = NULL;
  free(buffer2);
  buffer2 = NULL;
}

void pileRotateDown(double *pile, char t) {
  double tmp = pile[1];
  for (int i = 1; i < t - 1; i++) {
    pile[i] = pile[i + 1];
  }
  pile[t - 1] = tmp;
}

void pileRotateUp(double *pile, char t) {
  double tmp = pile[t - 1];
  for (int i = t - 1; i > 1; i--) {
    pile[i] = pile[i - 1];
  }
  pile[1] = tmp;
}

void pileShiftUp(double *pile) {
  for (int i = MAX_PILE - 1; i > 1; i--) {
    pile[i] = pile[i - 1];
  }
  pile[1] = 0.0;
}

void pileSwapBottom(double *pile) {
  double tmp = pile[1];
  pile[1] = pile[2];
  pile[2] = tmp;
}

void pileReset(double *pile) {
  for (int i = 0; i < MAX_PILE; i++) {
    pile[i] = 0.0;
  }
}

void pilePush(double val, double *pile) {
  // add i in the pile
  for (unsigned char j = MAX_PILE - 2; j > 0; j--) {
    pile[j + 1] = pile[j];
  }
  pile[1] = val;
}

void PileSwitchRotations(double *pile, int op, unsigned char lastDisplayed) {
  if (op == KEY_LEFTP) {
    pileRotateDown(pile, lastDisplayed);
    return;
  }
  if (op == KEY_RIGHTP) {
    pileRotateUp(pile, lastDisplayed);
    return;
  }
  if (op == KEY_FRAC && lastDisplayed > 2) {
    pileSwapBottom(pile);
    return;
  }
}

void doOp(double nb1, double nb2, unsigned char op, double *pile, char NEntered,
          unsigned char *lastDisplayed) {
  char m = 1;
  if (op == KEY_ADD && (NEntered || (*lastDisplayed) > 2))
    pile[1] = nb2 + nb1;
  else if (op == KEY_SUB && (NEntered || (*lastDisplayed) > 2))
    pile[1] = nb2 - nb1;
  else if (op == KEY_MUL && (NEntered || (*lastDisplayed) > 2))
    pile[1] = nb2 * nb1;
  else if (op == KEY_DIV && (NEntered || (*lastDisplayed) > 2))
    if (nb1 != 0.0)
      pile[1] = nb2 / nb1;
    else
      pile[1] = NAN;
  else if (op == KEY_POWER && (NEntered || (*lastDisplayed) > 2))
    pile[1] = pow(nb2, nb1);
  else if (op == KEY_EXP && (NEntered || (*lastDisplayed) > 2)) {
    pile[1] = nb2 * pow(10, nb1);
  } else if (op == KEY_ROTN && (NEntered || (*lastDisplayed) > 2))
    if (nb2 >= 0)
      pile[1] = pow(nb2, 1. / nb1);
    else {
      pile[1] = -pow(-nb2, 1. / nb1);
      if ((pow(pile[1], nb1) * nb2) < 0)
        pile[1] = NAN;
    }
  else if (op == KEY_SIN) {
    if (NEntered)
      pileShiftUp(pile);
    pile[1] = sin(nb1);
    m = 0;
  } else if (op == KEY_COS) {
    if (NEntered)
      pileShiftUp(pile);
    pile[1] = cos(nb1);
    m = 0;
  } else if (op == KEY_TAN) {
    if (NEntered)
      pileShiftUp(pile);
    pile[1] = tan(nb1);
    m = 0;
  } else if (op == KEY_SQUARE) {
    if (NEntered)
      pileShiftUp(pile);
    pile[1] = nb1 * nb1;
    m = 0;
  } else if (op == KEY_LOG) {
    if (NEntered)
      pileShiftUp(pile);
    pile[1] = log10(nb1);

    m = 0;
  } else if (op == KEY_LN) {
    if (NEntered)
      pileShiftUp(pile);
    pile[1] = log(nb1);
    m = 0;
  } else if (op == KEY_SQRT) {
    if (NEntered)
      pileShiftUp(pile);
    pile[1] = pow(nb1, 0.5);

    m = 0;
  } else if (op == KEY_10PX) {
    if (NEntered)
      pileShiftUp(pile);
    pile[1] = pow(10, nb1);
    m = 0;
  } else if (op == KEY_EXPO) {
    if (NEntered)
      pileShiftUp(pile);
    pile[1] = pow(2.71828182846, nb1);
    m = 0;
  } else if (op == KEY_ASIN) {
    if (NEntered)
      pileShiftUp(pile);
    pile[1] = asin(nb1);
    m = 0;
  } else if (op == KEY_ACOS) {
    if (NEntered)
      pileShiftUp(pile);
    pile[1] = acos(nb1);
    m = 0;
  } else if (op == KEY_ATAN) {
    if (NEntered)
      pileShiftUp(pile);
    pile[1] = atan(nb1);
    m = 0;
  } else if (op == KEY_ROT3) {
    if (NEntered)
      pileShiftUp(pile);
    pile[1] = pow(fabs(nb1), 1.0 / 3);
    if (nb1 < 0)
      pile[1] *= -1;
    m = 0;
  } else if (op == KEY_INVE) {
    if (NEntered)
      pileShiftUp(pile);
    pile[1] = 1. / nb1;
    m = 0;
  } else {
    m = 0;
  }
  if (m && (!NEntered)) {
    for (int j = 2; j < MAX_PILE - 1; j++)
      pile[j] = pile[j + 1];
  }
  if (m == 0 && NEntered) {
    (*lastDisplayed)++;
  } else if ((!NEntered) && m && (*(lastDisplayed) > 2)) {
    (*lastDisplayed)--;
  }
}

// Draw the current user input and the pile.
void dispPile(double *pile, char t, char inputSign, char *inputBuffer) {

  // Clear the display.
  dclear(C_WHITE);

  // Display the input buffer at the bottom.
  if (inputSign == -1) {
    dprint(2, HEIGHT - 7, C_BLACK, "-%s", inputBuffer);
  } else {
    dprint(2, HEIGHT - 7, C_BLACK, "+%s", inputBuffer);
  }

  // Dividing line between user input and stack.
  dline(0, HEIGHT - 10, 127, HEIGHT - 10, C_BLACK);

  // Display the pile up to a point.
  char buffer[TEXT_BUFFER_LENGTH];
  for (int i = 1; i < MAX_PILE; i++) {
    if (i < t) {

      if (pile[i] == pile[i]) {
        double2buffer(pile[i], buffer);
      } else {
        buffer[0] = 'N';
        buffer[1] = 'A';
        buffer[2] = 'N';
        buffer[3] = '\0';
      }
      dtext(2, HEIGHT - (9 * (i + 1) + 1), C_BLACK, buffer);
    }
  }

  // Update the display.
  dupdate();
}

void resetBuffer(char *buffer) {
  for (int i = 0; i < TEXT_BUFFER_LENGTH; i++) {
    buffer[i] = '\0';
  }
}

void mainLoop() {
  double *pile = malloc(MAX_PILE * sizeof(double));
  char *bufferInput = malloc(TEXT_BUFFER_LENGTH * sizeof(char));
  if (pile == NULL || bufferInput == NULL)
    return;
  for (int i = 0; i < MAX_PILE; i++) {
    pile[i] = 0;
  }
  // A number coding for the operation. 0: nothing
  unsigned char op = 0;
  // Has a number been entered since the last calculation or EXE?
  char NEntered = 0;
  // Sign of the input. 1 for plus and -1 for minus.
  char signeInput = 1;
  unsigned char itInput = 0;
  resetBuffer(bufferInput);
  unsigned char lastDisplayed = 1;
  while (1) {
    dispPile(pile, lastDisplayed, signeInput, bufferInput);
    op = 0;
    key_event_t o;
    // The event of the key pressed goes into o. KEY_MENU does not call
    // gint_os_menu
    o = getkey_opt(0b11010111, NULL);
    if (keyIsNumber(o)) {
      bufferInput[itInput] = keyToNumber(o) + '0';
      bufferInput[itInput + 1] = '\0';
      itInput++;
      continue;
    }
    // op is the value of the operation
    op = keyToOpcode(o);
    if (op == KEY_DOT) {
      bufferInput[itInput] = '.';
      bufferInput[itInput + 1] = '\0';
      itInput++;
      continue;
    }
    if (op == KEY_DEL) {
      if (itInput > 0) {
        itInput--;
        bufferInput[itInput] = '\0';
      } else if (lastDisplayed > 1) {
        for (int c = 1; c <= lastDisplayed; c++) {
          pile[c] = pile[c + 1];
        }
        pile[lastDisplayed] = 0;
        lastDisplayed--;
      }
      continue;
    }
    if (op == KEY_NEG) {
      signeInput = -signeInput;
      op = 0;
      continue;
    }
    pile[0] = str2double(bufferInput, itInput);
    pile[0] *= signeInput;
    if (itInput > 0)
      NEntered = 1;
    else
      NEntered = 0;
    if (op == KEY_EXIT || op == KEY_MENU) {
      gint_osmenu();
      continue;
    }
    if (op == KEY_POFF) {
      gint_poweroff(1);
      break;
    }
    if (op == KEY_FRAC || op == KEY_LEFTP || op == KEY_RIGHTP) {
      PileSwitchRotations(pile, op, lastDisplayed);
      continue;
    }
    if (op == KEY_IMPI) {
      pilePush(3.14159265358979323846264338, pile);
      lastDisplayed++;
      continue;
    }
    if ((op == KEY_EXE) && (bufferInput[0] != '\0')) {
      pilePush(pile[0], pile);
      pile[0] = 0;
      NEntered = 0;
      signeInput = 1;
      if (lastDisplayed < MAX_PILE)
        lastDisplayed++;
      resetBuffer(bufferInput);
      itInput = 0;
      continue;
    }
    if ((lastDisplayed >= 2) && op == KEY_EXE && (bufferInput[0] == '\0')) {
      pilePush(pile[1], pile);
      pile[0] = 0;
      NEntered = 0;
      signeInput = 1;
      if (lastDisplayed < MAX_PILE)
        lastDisplayed++;
      resetBuffer(bufferInput);
      itInput = 0;
      continue;
    }
    if (op == KEY_ACON) {
      pileReset(pile);
      lastDisplayed = 1;
      resetBuffer(bufferInput);
      signeInput = 1;
      itInput = 0;
      continue;
    }
    if ((lastDisplayed >= 2) && op != 0 && (bufferInput[0] == '\0')) {
      doOp(pile[1], pile[2], op, pile, NEntered, &lastDisplayed);
      op = 0;
      NEntered = 0;
      signeInput = 1;
      resetBuffer(bufferInput);
      itInput = 0;
      continue;
    }
    if ((lastDisplayed >= 1) && op != 0 && (bufferInput[0] != '\0')) {
      doOp(pile[0], pile[1], op, pile, NEntered, &lastDisplayed);
      op = 0;
      NEntered = 0;
      pile[0] = 0;
      signeInput = 1;
      resetBuffer(bufferInput);
      itInput = 0;
      continue;
    }
  }
  free(bufferInput);
  free(pile);
}

int main() {
  mainLoop();
  return EXIT_SUCCESS;
}
