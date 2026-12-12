#ifndef __VECTOR__HEADER__
#define __VECTOR__HEADER__

#include <omp.h>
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
    vec->data = realloc(vec->data, vec->capacity * sizeof(Entry));
    // if (!data) {
    //   printf("OOM when realloc,aborting...\n");
    //   abort();
    // }
  }
  vec->data[vec->size++] = entry;
}
static inline Vector *mergeVectors(Vector *restrict const lhs,
                                   Vector *restrict const rhs) {
  if (!lhs && !rhs)
    return NULL;
  if (!lhs)
    return rhs;
  if (!rhs)
    return lhs;
  if (lhs->capacity >= lhs->size + rhs->size) {
    const size_t lhsSize = lhs->size;
    const size_t rhsSize = rhs->size;
    Entry *restrict const lhsData = lhs->data;
    const Entry *restrict const rhsData = rhs->data;
#pragma omp parallel for shared(lhsSize, rhsSize, lhsData, rhsData, lhs, rhs)
    for (size_t idx = 0; idx < rhsSize; idx++)
      lhsData[idx + lhsSize] = rhsData[idx];
    lhs->size = lhsSize + rhsSize;
    freeVectorPtr(rhs);
    return lhs;
  } else if (rhs->capacity >= lhs->size + rhs->size) {
    const size_t lhsSize = lhs->size;
    const size_t rhsSize = rhs->size;
    const Entry *restrict const lhsData = lhs->data;
    Entry *restrict const rhsData = rhs->data;
#pragma omp parallel for shared(lhsSize, rhsSize, lhsData, rhsData, lhs, rhs)
    for (size_t idx = 0; idx < lhsSize; idx++)
      rhsData[idx + rhsSize] = lhsData[idx];
    rhs->size = lhsSize + rhsSize;
    freeVectorPtr(lhs);
    return rhs;
  }
  size_t idx = 0;
  const size_t lhsSize = lhs->size;
  const size_t lhsCap = lhs->capacity;
  const size_t rhsSize = rhs->size;
  Entry *restrict const lhsData = lhs->data;
  const Entry *restrict const rhsData = rhs->data;

  for (; idx < lhsCap - lhsSize && idx < rhsSize; idx++)
    lhsData[idx + lhsSize] = rhsData[idx];

  addNode(lhs, rhsData[idx]);

  for (; idx < rhsSize; idx++)
    addNode(lhs, rhsData[idx]);

  freeVectorPtr(rhs);
  return lhs;
}
static inline void freeVector(Vector *restrict const vec) { free(vec->data); }

static inline Vector *createVectorPtr(const size_t initialCapacity) {
  Vector *vec = calloc(1, sizeof(Vector));
  vec->size = 0;
  vec->capacity = initialCapacity;
  vec->data = calloc(initialCapacity, sizeof(Entry));
  return vec;
}
static inline void freeVectorPtr(Vector *restrict const vec) {
  if (vec) {
    free(vec->data);
    free(vec);
  }
}

#endif // !VECTOR
