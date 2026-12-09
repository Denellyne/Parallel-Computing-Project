#ifndef __VECTOR__HEADER__
#define __VECTOR__HEADER__

#include <stdlib.h>
typedef struct _Entry {
  size_t i, j;
  short hunger, proc;
  char procreated;
} Entry;

typedef struct _Vector {
  size_t size;
  size_t capacity;
  Entry *data;
} Vector;

static inline Vector createVector(const size_t initialCapacity) {
  return (Vector){.size = 0,
                  .capacity = initialCapacity,
                  .data = malloc(initialCapacity * sizeof(Entry))};
}
static inline void addNode(Vector *restrict const vec, const Entry entry) {

  if (vec->size == vec->capacity) {
    vec->capacity <<= 1;
    vec->data = realloc(vec->data, vec->capacity * sizeof(Entry));
  }
  vec->data[vec->size++] = entry;
}
static inline void freeVector(Vector *restrict const vec) {
  if (vec->data)
    free(vec->data);
}

static inline Vector *createVectorPtr(const size_t initialCapacity) {
  Vector *vec = malloc(sizeof(Vector));
  vec->size = 0;
  vec->capacity = initialCapacity;
  vec->data = malloc(initialCapacity * sizeof(Entry));
  return vec;
}
static inline void freeVectorPtr(Vector *restrict const vec) {
  if (vec) {
    if (vec->data)
      free(vec->data);
    free(vec);
  }
}

#endif // !VECTOR
