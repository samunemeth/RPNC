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

  double d = 0;
  sscanf(b->str, "%lf", &d);
  return d;
}
