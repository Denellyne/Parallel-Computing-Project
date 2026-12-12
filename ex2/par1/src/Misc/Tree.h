#ifndef __TREE__HEADER__
#define __TREE__HEADER__

#include "Vector.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

// -------------------------------------------------------------------------------
// //

// These implementatins were not made with optimization in mind.

// For safety, pairs that are attributed to nodes within a tree
// are always copied. This can be easily changed.

// Less flexibility is more.
// Negative freedom is key for a group project.

// Also, do excuse my code structure.
// It may seem strange at first.
// But fret not. It has its own advantages.

// -------------------------------------------------------------------------------
// //

// The order in which sections of code can be found is as follows.

// First, the basic code for the data structures can be found.

// Next, the code for decision-making based on entropy values
// can be found.

// -------------------------------------------------------------------------------
// //
// -------------------------------------------------------------------------------
// //

// The code sections begin here.

// -------------------------------------------------------------------------------
// //
// -------------------------------------------------------------------------------
// //

// The code section for entropy-based decision-making follows.

// -------------------------------------------------------------------------------
// //

// For pairs of integers.
typedef struct SizeTPair {
  size_t fst;
  size_t snd;
} SizeTPair;

typedef struct SizeTPairPair {
  SizeTPair fst;
  SizeTPair snd;
} SizeTPairPair;

// -------------------------------------------------------------------------------
// //

typedef enum { CutHori, CutVerti } CutAxis;

// For Binary Search Trees.
// The left and right members refer
// to child nodes.

// The topLeftCorner and botRightCorner
// refer to the bottom left and the top
// right corners of each partition, which
// alone can identify the borders of their
// respective partition.

typedef enum _TypeTree { Leaf, Root } TypeTree;

typedef struct BST {
  SizeTPair topLeftCorner;
  SizeTPair botRightCorner;
  union {
    struct {
      struct BST *left;
      struct BST *right;
    };

    Vector *vec;
  };

  CutAxis creationAxis : 1;
  TypeTree tag : 1;
} BST;

typedef struct _Maybe {
  unsigned short hasValue : 1;
  SizeTPairPair value;
} Maybe;

// -------------------------------------------------------------------------------
// //

SizeTPair newSizeTPair(const size_t first, const size_t second);

SizeTPairPair newSizeTPairPair(const SizeTPair first, const SizeTPair second);

size_t fstSizeTPair(const SizeTPair *restrict const pair);

size_t sndSizeTPair(const SizeTPair *restrict const pair);

SizeTPair *fstSizeTPairPair(SizeTPairPair *restrict pair);

SizeTPair *sndSizeTPairPair(SizeTPairPair *restrict pair);

void printSizeTPair(SizeTPair pair);

void printSizeTPairPair(SizeTPairPair pair);

BST *newBST(const SizeTPair leftPair, const SizeTPair rightPair,
            const CutAxis axis);
BST *newLeaf(const SizeTPair leftPair, SizeTPair rightPair, const CutAxis axis);
BST *newLeafVec(const SizeTPair leftPair, const SizeTPair rightPair,
                const CutAxis axis, Vector *restrict vec);

BST *init(const size_t maxSize, const char *restrict const board,
          size_t (*queryRabbit)(const size_t, const size_t *, const size_t,
                                const size_t, const size_t, const size_t),
          size_t (*queryFox)(const size_t, const size_t *, const size_t,
                             const size_t, const size_t, const size_t),
          const size_t c, const size_t *restrict rabbitCumulativeSumsM,
          const size_t *restrict foxCumulativeSumsM);

void freeBST(BST *restrict root);

void mergeBST(BST *restrict root);

void splitBST(BST *restrict root, SizeTPair *restrict const fstCoord,
              SizeTPair *restrict const sndCoord);

void printBST(BST *root);

size_t min(const size_t x, const size_t y);

size_t max(const size_t x, const size_t y);

size_t calculateEntropy(const size_t, const size_t);

Maybe selectCutNaive(SizeTPair *restrict topLeft, SizeTPair *restrict botRight,
                     const CutAxis axis);

Maybe selectCutBalancedEntropy(
    SizeTPair *restrict const topLeft, SizeTPair *restrict const botRight,
    const CutAxis axis,
    size_t (*queryRabbit)(const size_t, const size_t *, const size_t,
                          const size_t, const size_t, const size_t),
    size_t (*queryFox)(const size_t, const size_t *, const size_t, const size_t,
                       const size_t, const size_t),
    const size_t c, const size_t *restrict rabbitCumulativeSumsM,
    const size_t *restrict foxCumulativeSumsM);

void updateBST(BST *restrict const root, const char *restrict const board,
               const size_t cols,
               size_t (*queryRabbit)(const size_t, const size_t *, const size_t,
                                     const size_t, const size_t, const size_t),
               size_t (*queryFox)(const size_t, const size_t *, const size_t,
                                  const size_t, const size_t, const size_t),
               const size_t c, const size_t *restrict rabbitCumulativeSumsM,
               const size_t *restrict foxCumulativeSumsM);

Maybe selectCutRandom(SizeTPair *restrict const topLeft,
                      SizeTPair *restrict const botRight, const CutAxis axis);

void searchBorderBST(const BST *restrict const root,
                     const SizeTPair *restrict const fstCoord,
                     const SizeTPair *restrict const sndCoord,
                     const size_t isVerti);

#endif // !TREE
