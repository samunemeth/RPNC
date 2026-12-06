#include <gint/gint.h>
#include <gint/std/stdio.h>
#include <gint/std/stdlib.h>

#define INITIAL_CAPACITY 8

#ifndef CODE_PILE
#define CODE_PILE

typedef struct {
  double *items;
  unsigned int count;
  unsigned int capacity;
} Pile;

Pile pileCreate() {
  Pile p = {0};
  // WARN: This may fail.
  p.items = malloc(INITIAL_CAPACITY * sizeof(*p.items));
  p.count = 0;
  p.capacity = INITIAL_CAPACITY;
  return p;
}

void pileDestroy(Pile *p) {
  free(p->items);
  p->items = NULL;
  p->count = 0;
  p->capacity = 0;
}

void pileReset(Pile *p) { p->count = 0; }

char pileIsEmpty(Pile *p) { return p->count == 0; }

void pilePush(Pile *p, double val) {
  if (p->count >= p->capacity) {
    p->capacity *= 2;
    // WARN: This may fail.
    p->items = realloc(p->items, p->capacity * sizeof(*p->items));
  }

  p->items[p->count++] = val;
}

// WARN: Zero is returned if the pile is empty.
double pilePop(Pile *p) {
  if (p->count < 1)
    return 0;
  return p->items[--p->count];
}

// WARN: Zero is returned if the pile is empty.
double pilePeek(Pile *p) {
  if (p->count < 1)
    return 0;
  return p->items[p->count - 1];
}

void pileRotateUp(Pile *p) {
  if (p->count < 2)
    return;
  double tmp = p->items[0];
  for (unsigned int i = 0; i < p->count - 1; i++) {
    p->items[i] = p->items[i + 1];
  }
  p->items[p->count - 1] = tmp;
}

void pileRotateDown(Pile *p) {
  if (p->count < 2)
    return;
  double tmp = p->items[p->count - 1];
  for (int i = p->count - 1; i > 0; i--) {
    p->items[i] = p->items[i - 1];
  }
  p->items[0] = tmp;
}

void pileSwapBottom(Pile *p) {
  if (p->count < 2)
    return;
  double tmp = p->items[p->count - 1];
  p->items[p->count - 1] = p->items[p->count - 2];
  p->items[p->count - 2] = tmp;
}

#endif
