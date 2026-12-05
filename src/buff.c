#include <gint/gint.h>
#include <gint/std/stdio.h>
#include <gint/std/stdlib.h>
#include <math.h>

// WARN: Length includes the null terminator.
typedef struct {
  char *str;
  unsigned int length;
  unsigned int capacity;
} Buffer;

typedef struct {
  unsigned int digitsBeforeSci;
  unsigned int fractionDigits;
  unsigned int wholeDigitsBeforeSci;
  char displayPositiveSign;
  char omitMantissaForWhole;
  char showRedundantExponent;
} NumberStyle;

Buffer bufferCreate(unsigned int capacity) {
  Buffer p = {0};
  // WARN: This may fail.
  p.str = malloc(capacity * sizeof(*p.str));
  p.str[0] = '\0';
  p.length = 1;
  p.capacity = capacity;
  return p;
}

void bufferDestroy(Buffer *b) {
  free(b->str);
  b->str = NULL;
  b->length = 0;
  b->capacity = 0;
}

char bufferIsEmpty(Buffer *b) { return b->length <= 1; }

void bufferReset(Buffer *b) {
  b->str[0] = '\0';
  b->length = 1;
}

void bufferAdd(Buffer *b, char c) {
  // WARN: Addition is ignored if buffer is full.
  if (b->length >= b->capacity)
    return;
  b->str[b->length - 1] = c;
  b->length++;
  b->str[b->length - 1] = '\0';
}

void bufferAppend(Buffer *b, char *str) {
  // WARN: Appending is cut off when the buffer is full.
  for (int i = 0; str[i] != '\0' && b->length < b->capacity; i++) {
    b->str[b->length - 1] = str[i];
    b->length++;
  }
  b->str[b->length - 1] = '\0';
}

void bufferRemove(Buffer *b) {
  // WARN: Operation is ignored if buffer is empty.
  if (b->length <= 1)
    return;
  b->length--;
  b->str[b->length - 1] = '\0';
}

double bufferToDouble(Buffer *b) {
  // WARN: Zero is returned if buffer is empty.
  if (b->length <= 1)
    return 0;

  // This algorithm is used instead of c-style string reading as this method
  // reduces the size of the executable by about 20KiB.
  double res = 0;
  char ent = 1;
  int exp = 0;
  for (unsigned int i = 0; i < b->length - 1; i++) {
    if (b->str[i] == '.') {
      ent = 0;
      continue;
    } else {
      if (ent) {
        res *= 10;
        res += b->str[i] - '0';
      } else {
        exp--;
        res += (b->str[i] - '0') * pow(10, exp);
      }
    }
  }
  return res;
}

// Append a long integer to the buffer.
void bufferAppendLong(Buffer *b, unsigned long long val, unsigned int padTo,
                      char padWith) {
  if (val == 0) {
    for (unsigned int i = 0; i + 1 < padTo; i++)
      bufferAdd(b, padWith);
    bufferAdd(b, '0');
    return;
  }
  unsigned int o = b->length - 1;
  unsigned int r = 0;
  for (; val > 0; r++) {
    bufferAdd(b, '0' + val % 10);
    val = val / 10;
  }

  for (; r < padTo; r++)
    bufferAdd(b, padWith);

  char tmp;
  for (unsigned int i = 0; i < r / 2; i++) {
    tmp = b->str[o + i];
    b->str[o + i] = b->str[o + r - 1 - i];
    b->str[o + r - 1 - i] = tmp;
  }
}

// Append a double to the buffer.
void bufferAppendDouble(Buffer *b, double val, NumberStyle *style) {

  char sign = (val > 0) - (val < 0);
  val = fabs(val);

  if (sign < 0)
    bufferAdd(b, '-');
  else if (style->displayPositiveSign)
    bufferAdd(b, '+');
  else
    bufferAdd(b, ' ');

  if (round(val) == val && style->omitMantissaForWhole &&
      val / pow(10, style->wholeDigitsBeforeSci) < 1) {
    bufferAppendLong(b, (unsigned long long)val, 21 - 2, ' ');
    return;
  }

  int exp = 0;
  if (val >= pow(10, style->digitsBeforeSci)) {
    while (val >= 10 && exp < 255) {
      val /= 10;
      exp++;
    }
    if (val >= 10) {
      bufferAppend(b, "OVERFLOW");
      return;
    }
  }

  if (val < 1. && val > 0) {
    while (val < 1 && exp > -255) {
      val *= 10;
      exp--;
    }
    if (val < 1) {
      val = 0;
      exp = 0;
    }
  }

  unsigned long long scale = pow(10, style->fractionDigits);
  unsigned long long ent = val;
  unsigned long long dec = round((1 + val - (double)ent) * scale);

  // Roll over the rounding of the mantissa.
  if (dec / (2 * scale) > 0) {
    if (ent == 9) {
      ent = 1;
      exp++;
    } else {
      ent++;
    }
  }

  bufferAppendLong(b, ent, 0, 0);
  int point = b->length - 1;
  bufferAppendLong(b, dec, 0, 0);
  b->str[point] = '.';

  if (exp == 0 && !style->showRedundantExponent)
    return;
  if (exp >= 0) {
    bufferAppend(b, "e+");
    bufferAppendLong(b, exp, 2, '0');
  } else if (exp < 0) {
    bufferAppend(b, "e-");
    bufferAppendLong(b, abs(exp), 2, '0');
  }
}
