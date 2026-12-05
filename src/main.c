#include <gint/bfile.h>
#include <gint/display.h>
#include <gint/drivers/keydev.h>
#include <gint/gint.h>
#include <gint/keyboard.h>
#include <gint/std/stdio.h>
#include <gint/std/stdlib.h>
#include <math.h>
#include <stdlib.h>

#include "buff.c"
#include "disp.c"
#include "keys.c"
#include "pile.c"

// Dimensions of the display.
#define HEIGHT 64
#define WIDTH 128

// The size of the display in terms of text.
#define COLUMNS 21
#define ROWS 7

// An integer of bit lags.
#define KEYBOARD_CONFIG 0x057F
#define FIRST_DELAY_MS 500
#define REPEAT_DELAY_MS 200

// Do an operation on the given right hand side and bottom element of pile.
char doOp(Pile *p, unsigned char op, double r) {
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
    // If there is no extra value, we cannot carry out the operation.
    if (pileIsEmpty(p))
      return 0;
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
    default:
      return 0;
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
    case KEY_XOT:
      pilePush(p, -1 * r);
      break;
    default:
      return 0;
    }
  }

  return 1;
}

// Draw the current user input and the pile.
void display(Pile *p, Buffer *b, char inputSign, NumberStyle *style,
             unsigned int offset) {

  // Clear the display.
  dclear(C_WHITE);

  // Display the input buffer at the bottom.
  if (inputSign == -1)
    dprint(2, HEIGHT - 7, C_BLACK, "-%s", b->str);
  else if (style->displayPositiveSign && !bufferIsEmpty(b))
    dprint(2, HEIGHT - 7, C_BLACK, "+%s", b->str);
  else
    dprint(2, HEIGHT - 7, C_BLACK, ":%s", b->str);

  // Dividing line between user input and stack.
  dhline(HEIGHT - 10, C_BLACK);

  // Display the pile up to 6 elements. We leave the last column empty.
  Buffer t = bufferCreate(COLUMNS);
  for (int i = 0; i + offset < p->count && i < ROWS - 1; i++) {
    bufferReset(&t);
    if (p->items[i + offset] == p->items[i + offset]) {
      bufferAppendDouble(&t, p->items[i + offset], style);
    } else {
      bufferAppend(&t, "NAN");
    }
    dtext(2, HEIGHT - (9 * i + 19), C_BLACK, t.str);
  }

  // Display an arrow that indicates that there is more on the stack.
  if (p->count > ROWS - 1 + offset)
    dblit(upArrow, WIDTH - 8, 0, C_BLACK);
  if (offset > 0)
    dblit(downArrow, WIDTH - 8, HEIGHT - 20, C_BLACK);

  // Update the display.
  dupdate();
}

int main() {

  // If the application exits, allow the system to restart it.
  gint_setrestart(1);

  // Set the keyboard repetition rate.
  keydev_set_standard_repeats(keydev_std(), FIRST_DELAY_MS * 1000,
                              REPEAT_DELAY_MS * 1000);

  // Create a pile of predefined size.
  Pile p = pileCreate();
  if (p.items == NULL)
    return EXIT_FAILURE;

  // Create an input buffer with COLUMNS-1 space for characters, as the input
  // is always prepended with a + or - sign. Note that +1 length is required
  // for the null terminator.
  Buffer b = bufferCreate(COLUMNS);
  if (b.str == NULL)
    return EXIT_FAILURE;

  NumberStyle style = {
      .digitsBeforeSci = 1,
      .fractionDigits = 13,
      .wholeDigitsBeforeSci = 20,
      .displayPositiveSign = 1,
      .omitMantissaForWhole = 0,
      .showRedundantExponent = 1,
  };

  // Sign of the input. 1 for plus and -1 for minus.
  char inputSign = 1;

  // The visual offset of the stack when viewing further back items.
  unsigned int visualOffset = 0;

  // Main drawing and key handling block.
  for (;;) {

    // Display the new result after a key press.
    display(&p, &b, inputSign, &style, visualOffset);

    // Wait for a new key press. This function hangs and keeps the loop from
    // proceeding without a key press.
    key_event_t o = getkey_opt(KEYBOARD_CONFIG, NULL);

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
      visualOffset = 0;
      continue;
    }
    if (op == KEY_NEG) {
      inputSign = -inputSign;
      continue;
    }
    if (op == KEY_LEFTP) {
      pileRotateUp(&p);
      visualOffset = 0;
      continue;
    }
    if (op == KEY_RIGHTP) {
      pileRotateDown(&p);
      visualOffset = 0;
      continue;
    }
    if (op == KEY_FRAC) {
      pileSwapBottom(&p);
      visualOffset = 0;
      continue;
    }
    if (op == KEY_IMPI) {
      pilePush(&p, 3.14159265358979323846264338);
      visualOffset = 0;
      continue;
    }
    if (op == KEY_ACON && !bufferIsEmpty(&b)) {
      bufferReset(&b);
      inputSign = 1;
      continue;
    }
    if (op == KEY_ACON) {
      pileReset(&p);
      bufferReset(&b);
      inputSign = 1;
      visualOffset = 0;
      continue;
    }
    if (op == KEY_ARROW) {
      style.displayPositiveSign = 1 - style.displayPositiveSign;
      continue;
    }
    if (op == KEY_FD) {
      style.omitMantissaForWhole = 1 - style.omitMantissaForWhole;
      continue;
    }
    if (op == KEY_UP) {
      if (visualOffset + ROWS - 1 < p.count)
        visualOffset++;
      continue;
    }
    if (op == KEY_DOWN) {
      if (visualOffset > 0)
        visualOffset--;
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
      visualOffset = 0;
      continue;
    }
    if (op == KEY_EXE && bufferIsEmpty(&b) && !pileIsEmpty(&p)) {
      pilePush(&p, pilePeek(&p));
      bufferReset(&b);
      inputSign = 1;
      visualOffset = 0;
      continue;
    }
    if (op != 0 && bufferIsEmpty(&b) && !pileIsEmpty(&p)) {
      double pop = pilePop(&p);
      if (!doOp(&p, op, pop))
        pilePush(&p, pop);
      visualOffset = 0;
      continue;
    }
    if (op != 0 && !bufferIsEmpty(&b)) {
      if (doOp(&p, op, r)) {
        bufferReset(&b);
        inputSign = 1;
      }
      visualOffset = 0;
      continue;
    }
  }

  // Free up the allocated memory.
  bufferDestroy(&b);
  pileDestroy(&p);

  return EXIT_SUCCESS;
}
