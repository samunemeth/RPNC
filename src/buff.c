#include <gint/gint.h>
#include <gint/std/stdio.h>
#include <gint/std/stdlib.h>
#include <math.h>

// WARN: Length includes the null terminator.
typedef struct {
  char *str;
  char length;
  char capacity;
} Buffer;

Buffer bufferCreate(char capacity) {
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
  char exp = 0;
  for (int i = 0; i < b->length - 1; i++) {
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

