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

typedef struct {
  size_t nBunnies;
  size_t nFoxes;
  size_t totalSpace;
} PartitionInfo;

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

  PartitionInfo info;

  CutAxis creationAxis : 1;
  TypeTree tag : 1;
} BST;

typedef struct _Maybe {
  unsigned short hasValue : 1;
  SizeTPairPair value;
} Maybe;

// -------------------------------------------------------------------------------
// //

SizeTPair newSizeTPair(size_t first, size_t second);

SizeTPairPair newSizeTPairPair(SizeTPair first, SizeTPair second);

size_t fstSizeTPair(SizeTPair pair);

size_t sndSizeTPair(SizeTPair pair);

SizeTPair fstSizeTPairPair(SizeTPairPair pair);

SizeTPair sndSizeTPairPair(SizeTPairPair pair);

void printSizeTPair(SizeTPair pair);

void printSizeTPairPair(SizeTPairPair pair);

BST *newBST(SizeTPair leftPair, SizeTPair rightPair, CutAxis axis);
BST *newLeaf(SizeTPair leftPair, SizeTPair rightPair, CutAxis axis);
BST *newLeafVec(SizeTPair leftPair, SizeTPair rightPair, CutAxis axis,
                Vector *vec);

BST *init(const size_t maxSize, const char *restrict const board);

void freeBST(BST *root);

void mergeBST(BST *root);

void splitBST(BST *root, SizeTPair fstCoord, SizeTPair sndCoord);

void printBST(BST *root);

size_t min(size_t x, size_t y);

size_t max(size_t x, size_t y);

size_t calculateEntropy(PartitionInfo info);

Maybe selectCutNaive(SizeTPair topLeft, SizeTPair botRight, CutAxis axis);

Maybe selectCutBalancedEntropy(SizeTPair topLeft, SizeTPair botRight,
                               CutAxis axis, PartitionInfo info);

void updateBST(BST *root, const char *restrict const board, const size_t cols);

Maybe selectCutRandom(SizeTPair topLeft, SizeTPair botRight, CutAxis axis);

void searchBorderBST(BST *root, SizeTPair fstCoord, SizeTPair sndCoord,
                     size_t isVerti);

#endif // !TREE
