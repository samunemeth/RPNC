#include <gint/bfile.h>
#include <gint/display.h>
#include <gint/gint.h>
#include <gint/keyboard.h>
#include <gint/std/stdio.h>
#include <gint/std/stdlib.h>
#include <math.h>
#include <stdlib.h>

#include "pile.c"

// The size of all the buffers that will store strings.
// This is the maximum width of the display +1 for the null terminator.
#define TEXT_BUFFER_LENGTH 22

// The maximum size of the pile.
#define PILE_SIZE 6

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

// Operations on key codes.
char keyToNumber(key_event_t o);
char keyIsNumber(key_event_t o);
unsigned char keyToOpcode(key_event_t event);

// Conversion operations.
double str2double(char *str, int len);
void long2buffer(unsigned long long nb, char *b);
void double2buffer(double nb, char *buffer);

void doOp(Pile *p, unsigned char op, double r);
void display(Pile *p, char inputSign, char *inputBuffer);
void resetBuffer(char *buffer);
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

// Do an operation on the given right hand side and bottom element of pile.
void doOp(Pile *p, unsigned char op, double r) {
  double tmp;

  // Determine if the operation is binary or unary.
  char binaryOperation = 0;
  switch (op) {
  case KEY_ADD:
  case KEY_SUB:
  case KEY_MUL:
  case KEY_DIV:
  case KEY_POWER:
  case KEY_EXP:
  case KEY_ROTN:
    binaryOperation = 1;
  }

  if (binaryOperation) {

    // For binary operations we have to get an extra value from the pile.
    double l = pilePop(p);
    switch (op) {
    case KEY_ADD:
      pilePush(p, l + r);
      break;
    case KEY_SUB:
      pilePush(p, l - r);
      break;
    case KEY_MUL:
      pilePush(p, l * r);
      break;
    case KEY_DIV:
      if (r != 0.0)
        pilePush(p, l / r);
      else
        pilePush(p, NAN);
      break;
    case KEY_POWER:
      pilePush(p, pow(l, r));
      break;
    case KEY_EXP:
      pilePush(p, l * pow(10, r));
      break;
    case KEY_ROTN:
      if (l >= 0)
        pilePush(p, pow(l, 1. / r));
      else {
        tmp = -pow(-l, 1. / r);
        if ((pow(tmp, r) * l) < 0)
          pilePush(p, NAN);
        else
          pilePush(p, tmp);
      }
      break;
    }

  } else {

    // For unary function we can always just use the given value and push at the
    // end to the pile.
    switch (op) {
    case KEY_SIN:
      pilePush(p, sin(r));
      break;
    case KEY_COS:
      pilePush(p, cos(r));
      break;
    case KEY_TAN:
      pilePush(p, tan(r));
      break;
    case KEY_SQUARE:
      pilePush(p, r * r);
      break;
    case KEY_LOG:
      pilePush(p, log10(r));
      break;
    case KEY_LN:
      pilePush(p, log(r));
      break;
    case KEY_SQRT:
      pilePush(p, pow(r, 0.5));
      break;
    case KEY_10PX:
      pilePush(p, pow(10, r));
      break;
    case KEY_EXPO:
      pilePush(p, pow(2.71828182846, r));
      break;
    case KEY_ASIN:
      pilePush(p, asin(r));
      break;
    case KEY_ACOS:
      pilePush(p, acos(r));
      break;
    case KEY_ATAN:
      pilePush(p, atan(r));
      break;
    case KEY_ROT3:
      tmp = pow(fabs(r), 1.0 / 3);
      if (r < 0)
        tmp *= -1;
      pilePush(p, tmp);
      break;
    case KEY_INVE:
      if (r != 0.0)
        pilePush(p, 1. / r);
      else
        pilePush(p, NAN);
      break;
    }
  }
}

// Draw the current user input and the pile.
void display(Pile *p, char inputSign, char *inputBuffer) {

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

  // Display the pile up to 6 elements.
  char buffer[TEXT_BUFFER_LENGTH];
  for (int i = 0; i < p->count && i < 6; i++) {
    if (p->items[i] == p->items[i]) {
      double2buffer(p->items[i], buffer);
    } else {
      buffer[0] = 'N';
      buffer[1] = 'A';
      buffer[2] = 'N';
      buffer[3] = '\0';
    }
    dtext(2, HEIGHT - (9 * i + 19), C_BLACK, buffer);
  }

  // Update the display.
  dupdate();
}

void resetBuffer(char *buffer) {
  for (int i = 0; i < TEXT_BUFFER_LENGTH; i++) {
    buffer[i] = '\0';
  }
}

int main() {
  Pile p = pileCreate(PILE_SIZE);
  char *inputBuffer = malloc(TEXT_BUFFER_LENGTH * sizeof(char));
  if (p.items == NULL || inputBuffer == NULL)
    return EXIT_FAILURE;
  // A number coding for the operation. 0: nothing
  unsigned char op = 0;
  // Sign of the input. 1 for plus and -1 for minus.
  char inputSign = 1;
  unsigned char inputIndex = 0;
  resetBuffer(inputBuffer);

  // Main drawing and key handling block.
  for (;;) {

    // Display the new result after a key press.
    display(&p, inputSign, inputBuffer);

    // Wait for a new key press. This function hangs and keeps the loop from
    // proceeding without a key press.
    key_event_t o = getkey_opt(0b11010111, NULL);

    // If the key event is a number key, add the number to the buffer.
    if (keyIsNumber(o)) {
      inputBuffer[inputIndex] = keyToNumber(o) + '0';
      inputBuffer[inputIndex + 1] = '\0';
      inputIndex++;
      continue;
    }

    // Get the opcode of the key.
    op = keyToOpcode(o);

    // Operations that do not need the input buffer as a number.
    if (op == KEY_DOT) {
      inputBuffer[inputIndex] = '.';
      inputBuffer[inputIndex + 1] = '\0';
      inputIndex++;
      continue;
    }
    if (op == KEY_DEL && inputIndex > 0) {
      inputIndex--;
      inputBuffer[inputIndex] = '\0';
      continue;
    }
    if (op == KEY_DEL) {
      pilePop(&p);
      continue;
    }
    if (op == KEY_NEG) {
      inputSign = -inputSign;
      continue;
    }
    if (op == KEY_EXIT || op == KEY_MENU) {
      gint_osmenu();
      continue;
    }
    if (op == KEY_POFF) {
      gint_poweroff(1);
      break;
    }
    if (op == KEY_LEFTP) {
      pileRotateUp(&p);
      continue;
    }
    if (op == KEY_RIGHTP) {
      pileRotateDown(&p);
      continue;
    }
    if (op == KEY_FRAC) {
      pileSwapBottom(&p);
      continue;
    }
    if (op == KEY_IMPI) {
      pilePush(&p, 3.14159265358979323846264338);
      continue;
    }
    if (op == KEY_ACON) {
      pileReset(&p);
      resetBuffer(inputBuffer);
      inputSign = 1;
      inputIndex = 0;
      continue;
    }

    // Convert the current buffer to a number.
    double r = str2double(inputBuffer, inputIndex);
    r *= inputSign;

    // Operations that might need the input buffer as a number.
    if (op == KEY_EXE && inputBuffer[0] != '\0') {
      pilePush(&p, r);
      inputSign = 1;
      resetBuffer(inputBuffer);
      inputIndex = 0;
      continue;
    }
    if (op == KEY_EXE && inputBuffer[0] == '\0' && p.count > 0) {
      pilePush(&p, p.items[0]);
      inputSign = 1;
      resetBuffer(inputBuffer);
      inputIndex = 0;
      continue;
    }
    if (op != 0 && inputBuffer[0] == '\0' && p.count > 0) {
      doOp(&p, op, pilePop(&p));
      inputSign = 1;
      resetBuffer(inputBuffer);
      inputIndex = 0;
      continue;
    }
    if (op != 0 && inputBuffer[0] != '\0') {
      doOp(&p, op, r);
      inputSign = 1;
      resetBuffer(inputBuffer);
      inputIndex = 0;
      continue;
    }
  }

  // Free up the allocated memory.
  free(inputBuffer);
  pileDestroy(&p);

  return EXIT_SUCCESS;
}
