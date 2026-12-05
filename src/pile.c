#include <gint/gint.h>
#include <gint/std/stdio.h>
#include <gint/std/stdlib.h>

typedef struct {
  double *items;
  unsigned int count;
  unsigned int capacity;
} Pile;

Pile pileCreate(char capacity) {
  Pile p = {0};
  // WARN: This may fail.
  p.items = malloc(capacity * sizeof(*p.items));
  p.count = 0;
  p.capacity = capacity;
  return p;
}

void pileDestroy(Pile *p) {
  free(p->items);
  p->items = NULL;
  p->count = 0;
  p->capacity = 0;
}

void pileRotateDown(Pile *p) {
  if (p->count < 2)
    return;
  double tmp = p->items[0];
  for (int i = 0; i < p->count - 1; i++) {
    p->items[i] = p->items[i + 1];
  }
  p->items[p->count - 1] = tmp;
}

void pileRotateUp(Pile *p) {
  if (p->count < 2)
    return;
  double tmp = p->items[p->count - 1];
  for (int i = p->count - 1; i > 0; i--) {
    p->items[i] = p->items[i - 1];
  }
  p->items[0] = tmp;
}

void pilePush(Pile *p, double val) {
  // WARN: Values can fall off from the top of the pile.
  if (p->count < p->capacity)
    p->count++;
  for (int i = p->count - 1; i > 0; i--) {
    p->items[i] = p->items[i - 1];
  }
  p->items[0] = val;
}

double pilePop(Pile *p) {
  // WARN: Zero is returned if the pile is empty.
  if (p->count < 1)
    return 0;
  double tmp = p->items[0];
  for (int i = 0; i < p->count - 1; i++) {
    p->items[i] = p->items[i + 1];
  }
  p->count--;
  return tmp;
}

void pileSwapBottom(Pile *p) {
  if (p->count < 2)
    return;
  double tmp = p->items[0];
  p->items[0] = p->items[1];
  p->items[1] = tmp;
}

void pileReset(Pile *p) { p->count = 0; }

char pileIsEmpty(Pile *p) { return p->count == 0; }

double pilePeek(Pile *p) {
  // WARN: Zero is returned if the pile is empty.
  if (p->count < 1)
    return 0;
  return p->items[0];
}
