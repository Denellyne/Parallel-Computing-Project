#ifndef __VECTOR__HEADER__
#define __VECTOR__HEADER__

#include <stdio.h>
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

static inline void freeVectorPtr(Vector *restrict const vec);
static inline Vector createVector(const size_t initialCapacity) {
  return (Vector){.size = 0,
                  .capacity = initialCapacity,
                  .data = calloc(initialCapacity, sizeof(Entry))};
}
static inline void addNode(Vector *restrict const vec, const Entry entry) {

  if (vec->size == vec->capacity) {
    vec->capacity <<= 1;
    Entry *data = realloc(vec->data, vec->capacity * sizeof(Entry));
    if (!data) {
      printf("OOM when realloc,aborting...\n");
      abort();
    }
    vec->data = data;
  }
  vec->data[vec->size++] = entry;
}
static inline Vector *mergeVectors(Vector *lhs, Vector *rhs) {
  if (!lhs)
    return rhs;
  if (!rhs)
    return lhs;
  if (!lhs && !rhs)
    return NULL;
  if (lhs->capacity >= lhs->size + rhs->size) {
    for (size_t idx = 0; idx < rhs->size; idx++)
      lhs->data[idx + lhs->size] = rhs->data[idx];
    lhs->size = lhs->size + rhs->size;
    freeVectorPtr(rhs);
    return lhs;
  } else if (rhs->capacity >= lhs->size + rhs->size) {
    for (size_t idx = 0; idx < lhs->size; idx++)
      rhs->data[idx + rhs->size] = lhs->data[idx];
    rhs->size = lhs->size + rhs->size;
    freeVectorPtr(lhs);
    return rhs;
  }

  for (size_t idx = 0; idx < rhs->size; idx++)
    addNode(lhs, rhs->data[idx]);

  freeVectorPtr(rhs);
  return lhs;
}
static inline void freeVector(Vector *restrict const vec) {
  if (vec->data)
    free(vec->data);
}

static inline Vector *createVectorPtr(const size_t initialCapacity) {
  Vector *vec = calloc(1, sizeof(Vector));
  vec->size = 0;
  vec->capacity = initialCapacity;
  vec->data = calloc(initialCapacity, sizeof(Entry));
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
