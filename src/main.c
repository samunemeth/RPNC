#include <gint/bfile.h>
#include <gint/display.h>
#include <gint/gint.h>
#include <gint/keyboard.h>
#include <gint/std/stdio.h>
#include <gint/std/stdlib.h>
#include <math.h>

#include "buff.c"
#include "keys.c"
#include "pile.c"

// WARN: TEMP
#define TEXT_BUFFER_LENGTH 22

// TODO: Make this dynamic.
// The maximum size of the pile.
#define PILE_SIZE 6

// Dimensions of the display.
#define HEIGHT 64
#define WIDTH 128

// The size of the display in terms of text.
#define COLUMNS 21
#define ROWS 7

// Conversion operations.
void long2buffer(unsigned long long nb, char *b);
void double2buffer(double nb, char *buffer);

void doOp(Pile *p, unsigned char op, double r);
void display(Pile *p, Buffer *b, char inputSign);

void resetBuffer(char *buffer);
int main();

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
void display(Pile *p, Buffer *b, char inputSign) {

  // Clear the display.
  dclear(C_WHITE);

  // Display the input buffer at the bottom.
  if (inputSign == -1) {
    dprint(2, HEIGHT - 7, C_BLACK, "-%s", b->str);
  } else {
    dprint(2, HEIGHT - 7, C_BLACK, "+%s", b->str);
  }

  // Dividing line between user input and stack.
  dline(0, HEIGHT - 10, 127, HEIGHT - 10, C_BLACK);

  // Display the pile up to 6 elements.
  char buffer[TEXT_BUFFER_LENGTH];
  for (int i = 0; i < p->count && i < ROWS - 1; i++) {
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

  // Create a pile of predefined size.
  Pile p = pileCreate(PILE_SIZE);
  if (p.items == NULL)
    return EXIT_FAILURE;

  // Create an input buffer with COLUMNS-1 space for characters, as the input
  // is always prepended with a + or - sign. Note that +1 length is required
  // for the null terminator.
  Buffer b = bufferCreate(COLUMNS);
  if (b.str == NULL)
    return EXIT_FAILURE;

  // Fail if the memory allocations fail.

  // Sign of the input. 1 for plus and -1 for minus.
  char inputSign = 1;

  // Main drawing and key handling block.
  for (;;) {

    // Display the new result after a key press.
    display(&p, &b, inputSign);

    // Wait for a new key press. This function hangs and keeps the loop from
    // proceeding without a key press.
    key_event_t o = getkey_opt(0b11010111, NULL);

    // If the key event is a number key, add the number to the buffer.
    if (keyIsNumber(o)) {
      bufferAdd(&b, keyToNumber(o) + '0');
      continue;
    }

    // Get the opcode of the key.
    unsigned char op = keyToOpcode(o);

    // Operations that do not need the input buffer as a number.
    if (op == KEY_DOT) {
      bufferAdd(&b, '.');
      continue;
    }
    if (op == KEY_DEL && !bufferIsEmpty(&b)) {
      bufferRemove(&b);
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
      bufferReset(&b);
      inputSign = 1;
      continue;
    }

    // Convert the current buffer to a number.
    double r = bufferToDouble(&b);
    r *= inputSign;

    // Operations that might need the input buffer as a number.
    if (op == KEY_EXE && !bufferIsEmpty(&b)) {
      pilePush(&p, r);
      bufferReset(&b);
      inputSign = 1;
      continue;
    }
    if (op == KEY_EXE && bufferIsEmpty(&b) && p.count > 0) {
      pilePush(&p, p.items[0]);
      bufferReset(&b);
      inputSign = 1;
      continue;
    }
    if (op != 0 && bufferIsEmpty(&b) && p.count > 0) {
      doOp(&p, op, pilePop(&p));
      bufferReset(&b);
      inputSign = 1;
      continue;
    }
    if (op != 0 && !bufferIsEmpty(&b)) {
      doOp(&p, op, r);
      bufferReset(&b);
      inputSign = 1;
      continue;
    }
  }

  // Free up the allocated memory.
  bufferDestroy(&b);
  pileDestroy(&p);

  return EXIT_SUCCESS;
}
