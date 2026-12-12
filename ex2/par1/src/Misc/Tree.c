#include "Tree.h"
#include <omp.h>
#include <time.h>

#define lowerLimitSize 36
// Simple introduction and elimination forms for
// pairs of integers (elements of the SizeTPair type).

// This function, newSizeTPair, creates a pair out of
// two integers (Introduction form).
SizeTPair newSizeTPair(size_t first, size_t second) {
  return (struct SizeTPair){.fst = first, .snd = second};
}

// The same but for SizeTPairPair.
SizeTPairPair newSizeTPairPair(SizeTPair first, SizeTPair second) {
  return (struct SizeTPairPair){.fst = first, .snd = second};
}

// -------------------------------------------------------------------------------
// //

// The following two functions, fstSizeTPair and sndSizeTPair,
// each extract the first and second element of the given
// pair, respectively (Elimination forms).
inline size_t fstSizeTPair(const SizeTPair *const restrict pair) {
  return pair->fst;
}

inline size_t sndSizeTPair(const SizeTPair *const restrict pair) {
  return pair->snd;
}

// The same but for SizeTPairPair.
inline SizeTPair *fstSizeTPairPair(SizeTPairPair *restrict pair) {
  return &(pair->fst);
}

inline SizeTPair *sndSizeTPairPair(SizeTPairPair *restrict pair) {
  return &(pair->snd);
}

// -------------------------------------------------------------------------------
// //

// The following function, printSizeTPair, prints a given SizeTPair,
// that is, it shows each of its entries as a pair ( fst , snd ).
void printSizeTPair(SizeTPair pair) {
  printf("( %zu , %zu )", fstSizeTPair(&pair), sndSizeTPair(&pair));
}

// The same but for SizeTPairPair.
void printSizeTPairPair(SizeTPairPair pair) {
  printf("(");

  printSizeTPair(*fstSizeTPairPair(&pair));

  printf(" , ");

  printSizeTPair(*sndSizeTPairPair(&pair));

  printf(")");
}

// -------------------------------------------------------------------------------
// //

// Commented out since this is unlikely to be useful.
/* // The following functions, insertLeftSizeTPair and insertRightSizeTPair, */
/* // exist so that insertion into either entry of an SizeTPair is done */
/* // efficiently. Respectively, they insert into the fst and the snd entries.
 */
/* SizeTPair insertFstSizeTPair ( SizeTPair pair , size_t newValueFst ) { */
/*   pair . fst = newValueFst ; */

/*   return pair ; */
/* } */

/* SizeTPair insertSndSizeTPair ( SizeTPair pair , size_t newValueSnd ) { */
/*   pair . snd = newValueSnd ; */

/*   return pair ; */
/* } */

// -------------------------------------------------------------------------------
// //

// This function, newBST, creates a base, single-partition, BST.

// Note that a BST must always refer to some map of the game,
// which is why it requires two arguments (for each corner
// coordinate of the map).

// Also note that the SizeTPair arguments are not passed as
// pointers, as a safety-measure. Every single pair has one
// single owner, this way (as long as only this function is
// the one used for BST creation)
BST *newBST(SizeTPair leftPair, SizeTPair rightPair, CutAxis axis) {
  BST *root = (BST *)(calloc(1, sizeof(BST)));
  root->tag = Root;
  root->left = NULL;
  root->right = NULL;

  root->topLeftCorner = leftPair;
  root->botRightCorner = rightPair;

  root->creationAxis = axis;

  return root;
}

BST *newLeaf(SizeTPair leftPair, SizeTPair rightPair, CutAxis axis) {
  BST *root = (BST *)(calloc(1, sizeof(BST)));

  root->tag = Leaf;
  root->vec = createVectorPtr(32);

  root->topLeftCorner = leftPair;
  root->botRightCorner = rightPair;

  root->creationAxis = axis;

  return root;
}

BST *newLeafVec(SizeTPair leftPair, SizeTPair rightPair, CutAxis axis,
                Vector *vec) {
  BST *root = (BST *)(calloc(1, sizeof(BST)));

  root->tag = Leaf;
  root->vec = vec;

  root->topLeftCorner = leftPair;
  root->botRightCorner = rightPair;

  root->creationAxis = axis;

  return root;
}

BST *initPrivate(BST *root, const char *restrict const board, const size_t cols,
                 size_t (*queryRabbit)(const size_t, const size_t *,
                                       const size_t, const size_t, const size_t,
                                       const size_t),
                 size_t (*queryFox)(const size_t, const size_t *, const size_t,
                                    const size_t, const size_t, const size_t),
                 const size_t c, const size_t *restrict rabbitCumulativeSumsM,
                 const size_t *restrict foxCumulativeSumsM) {

  Maybe cutOpt = selectCutBalancedEntropy(
      &root->topLeftCorner, &root->botRightCorner, root->creationAxis,
      queryRabbit, queryFox, c, rabbitCumulativeSumsM, foxCumulativeSumsM);
  if (!cutOpt.hasValue)
    return root;

  splitBST(root, &cutOpt.value.fst, &cutOpt.value.snd);

#pragma omp taskgroup
  {
#pragma omp task shared(board, cols, queryRabbit, queryFox, c,                 \
                            rabbitCumulativeSumsM, foxCumulativeSumsM)
    initPrivate(root->left, board, cols, queryRabbit, queryFox, c,
                rabbitCumulativeSumsM, foxCumulativeSumsM);

    initPrivate(root->right, board, cols, queryRabbit, queryFox, c,
                rabbitCumulativeSumsM, foxCumulativeSumsM);
  }

  return root;
}

BST *init(const size_t maxSize, const char *restrict const board,
          size_t (*queryRabbit)(const size_t, const size_t *, const size_t,
                                const size_t, const size_t, const size_t),
          size_t (*queryFox)(const size_t, const size_t *, const size_t,
                             const size_t, const size_t, const size_t),
          const size_t c, const size_t *restrict rabbitCumulativeSumsM,
          const size_t *restrict foxCumulativeSumsM) {
  BST *root = (BST *)(calloc(1, sizeof(BST)));
  root->tag = Leaf;
  root->vec = createVectorPtr(32);

  root->topLeftCorner = (SizeTPair){.fst = 0, .snd = 0};
  root->botRightCorner = (SizeTPair){.fst = maxSize - 1, .snd = maxSize - 1};

  root->creationAxis = CutVerti;
#pragma omp parallel
  {
#pragma omp single
    root = initPrivate(root, board, maxSize, queryRabbit, queryFox, c,
                       rabbitCumulativeSumsM, foxCumulativeSumsM);
  }
  return root;
}

// -------------------------------------------------------------------------------
// //

void freeBST(BST *root) {
  if (root != NULL) {
    switch (root->tag) {
    case Leaf:
      freeVectorPtr(root->vec);
      break;
    case Root:
      freeBST(root->left);
      freeBST(root->right);
      break;
    }

    free(root);
  }
}

// -------------------------------------------------------------------------------
// //

// Convenience functions (not necessary but might be convenient).

// Both insertLeftBST and insertRightBST have the purpose of
// enabling the program to "insert" other BSTs into one of
// the sides of an existing tree. Respectively, into the left
// and the right sides.

// Not sure if they are going to be useful.

// void insertLeftBST(BST *root, BST *newLeft) {
//   freeBST(root->left);
//
//   root->left = newLeft;
// }
//
// void insertRightBST(BST *root, BST *newRight) {
//   freeBST(root->right);
//
//   root->right = newRight;
// }

// Inserts into both the left and right child nodes of a
// given tree.
// void insertLeftRightBST(BST *root, BST *newLeft, BST *newRight) {
//   freeBST(root->left);
//   freeBST(root->right);
//
//   root->left = newLeft;
//   root->right = newRight;
// }

// -------------------------------------------------------------------------------
// //

// The following function, mergeBST, takes a tree and merges its
// children. As each node of the tree is an entire partition of
// the map of a game, and its children are two (possibly uneven)
// halves itself, all that needs to be done is get rid of its
// children.

// Feel free to comment out the satefy check. I'd say it's better
// to leave it only when performance actually matters. During
// development, I'd advise against its removal. It can save time.
// The point here is that certain behaviours are meaningless.
void mergeBST(BST *restrict const root) {
  if (root->left->tag != Leaf || root->right->tag != Leaf)
    return;

  BST *lhs = root->left;
  BST *rhs = root->right;
  Vector *vec = lhs->vec;
  lhs->vec = NULL;

  freeBST(lhs);
  freeBST(rhs);
  root->vec = vec;
  root->tag = Leaf;
}

// -------------------------------------------------------------------------------
// //

/**************************************************/
/* Regarding the fstCoord and sndCoord arguments, */
/* the coordinate arguments of the splitBST()	  */
/* functions:					  */
/**************************************************/
/**************************************************/
/* When determining the corners of the resulting  */
/* partitions (from the cut, a pair of two	  */
/* coordinates):				  */
/* 						  */
/* + An horizontal axis cut implies that the	  */
/*   leftmost coordinate of the cut is used as	  */
/*   the top-left corner of the new top side	  */
/*   partition. On the other hand, the rightmost  */
/*   coordinate is used as the bottom-right 	  */
/*   corner of the new bottom side partition.     */
/* + Similarly, a vertical axis cut implies that  */
/*   the topmost coordinate of the cut is used	  */
/*   as the top-left corner of the new left side  */
/*   partition. On the other hand, the bottommost */
/*   coordinate is used as the bottom left corner */
/*   of the new right side partition.		  */
/* 						  */
/* For simplicity and uniformity, we will use	  */
/* the first coordinate argument as both the	  */
/* leftmost coordinate (in the implied case	  */
/* of the horizontal axis cut) and the topmost	  */
/* coordinate (again, in the implied case of	  */
/* the vertical axis cut). The second variable	  */
/* will represent the second (respective)	  */
/* coordinate of the cut, as described above.	  */
/**************************************************/

/*****************************************************/
/* Note that, when searching the tree, the order of  */
/* the partitions is always left-right and top-down. */
/* 						     */
/* Particularly, the left child of a BST node is     */
/* always either going to be the left-side partition */
/* or the top-side partition. Predictably, the right */
/* child of a BST node is always either going to be  */
/* the right-side partition or the bottom-side	     */
/* partition.					     */
/*****************************************************/

// Feel free to comment out the satefy check. I'd say it's better
// to leave it only when performance actually matters. During
// development, I'd advise against its removal. It can save time.
// The point here is that certain behaviours are meaningless.
// As usual, all pairs must be passed as non-pointers.
// Recall that this is merely a safety measure.
// If need be, it can be removed.
void splitBST(BST *restrict const root, SizeTPair *restrict const fstCoord,
              SizeTPair *restrict const sndCoord) {

  Vector *vec = root->vec;
  root->tag = Root;

  root->left =
      newLeafVec(root->topLeftCorner, *sndCoord, !root->creationAxis, vec);

  // DO NOT EVER USE LOWERLIMIT AS LESS THAN 2 PLEASE.
  // (at the cutSelection functions)
  switch (root->creationAxis) {
  case CutHori:
    fstCoord->snd = sndSizeTPair(fstCoord) + 1;
    break;
  case CutVerti:
    fstCoord->fst = fstSizeTPair(fstCoord) + 1;
    break;
    // default:
    //   printf("\n\nERROR at splitBST: invalid axis.\n\n");
    //   abort();
    //   break;
  }
  root->right = newLeaf(*fstCoord, root->botRightCorner, !root->creationAxis);
}

// -------------------------------------------------------------------------------
// //

void printLEAF(BST *root, const int indent) {
  printf("%d ( LEAF ", indent);

  printSizeTPair(root->topLeftCorner);

  printf(" ");

  printSizeTPair(root->botRightCorner);

  printf(" )");
}
void printBSTPriv(BST *root, const int indent) {
  for (int i = 0; i < indent; i++)
    printf("  ");
  if (root == NULL) {
    printf("NullTree");
  } else {
    switch (root->tag) {
    case Leaf:
      printLEAF(root, indent);
      break;
    case Root:

      printf("%d ( BST ", indent);

      printSizeTPair(root->topLeftCorner);

      printf(" ");

      printSizeTPair(root->botRightCorner);

      printf(" \n");

      printBSTPriv(root->left, indent + 1);

      printf(" \n");

      printBSTPriv(root->right, indent + 1);
      break;
    }

    printf(" )");
  }
}
void printBST(BST *root) { printBSTPriv(root, 0); }

// -------------------------------------------------------------------------------
// //
// -------------------------------------------------------------------------------
// //

// The code section for entropy-based decision-making follows.

// -------------------------------------------------------------------------------
// //

// My own 2-ary min/max functions.
static inline size_t min(const size_t x, const size_t y) {
  return x < y ? x : y;
}

static inline size_t max(const size_t x, const size_t y) {
  return x >= y ? x : y;
}

// -------------------------------------------------------------------------------
// //

/************************************************************/
/* Although this structure is predictable, it can take some */
/* getting used to. For smaller expressions it has a clear  */
/* negative effect. I hope that this did not end up looking */
/* too horrid.						    */
/************************************************************/
/************************************************************/
/* In essence, this function is a candidate for		    */
/* determining the entropy. It takes the number of	    */
/* bunnies and foxes, the total space in the partition	    */
/* of relevance, and the amount of steps (iterations)	    */
/* between each entropy recalculation.			    */
/*                                                          */
/* It attempts to predict the growth in the number of	    */
/* entities, by multiplying <nBunnies> - <nFoxes> by 2	    */
/* (thus the left-shift (<<)) <stepIterations> times.	    */
/* <nBunnies> - <nFoxes> may be lower than 0, so we use	    */
/* the max function for making sure it is not lower than 0. */
/*                                                          */
/* Finally, we add the number of foxes since they do not    */
/* usually go away. Finally, using the min function,	    */
/* we make sure this number is never greater than the	    */
/* <totalSpace>, since it is the greatest number of	    */
/* entities in a space. This is merely an heuristic	    */
/* though.						    */
/* 							    */
/* Enteties may cross to other partitions so this is	    */
/* not a great effort at predicting. It is optimistic	    */
/* in some senses and pessimistic in others. We could	    */
/* try tweaking the numbers using floats, but that is	    */
/* overhead on a (possibly) frequent calculation.	    */
/************************************************************/

// min( ( max( nBunnies - nFoxes , 0 ) << stepIterations ) + nFoxes ,
// totalSpace
// )
static inline size_t calculateEntropy(const size_t nRabbits,
                                      const size_t nFoxes) {
  const size_t diff = (nRabbits > nFoxes) ? (nRabbits - nFoxes) : 0;
  return (diff << 2) + nFoxes;
}

void splitEntropy(BST *root, const char *restrict const board,
                  const size_t cols,
                  size_t (*queryRabbit)(const size_t, const size_t *,
                                        const size_t, const size_t,
                                        const size_t, const size_t),
                  size_t (*queryFox)(const size_t, const size_t *, const size_t,
                                     const size_t, const size_t, const size_t),
                  const size_t c, const size_t *restrict rabbitCumulativeSumsM,
                  const size_t *restrict foxCumulativeSumsM) {

  Maybe cutOpt = selectCutBalancedEntropy(
      &root->topLeftCorner, &root->botRightCorner, root->creationAxis,
      queryRabbit, queryFox, c, rabbitCumulativeSumsM, foxCumulativeSumsM);
  if (!cutOpt.hasValue)
    return;

  splitBST(root, &cutOpt.value.fst, &cutOpt.value.snd);

#pragma omp taskgroup
  {
#pragma omp task shared(root, board, cols, queryRabbit, queryFox, c,           \
                            rabbitCumulativeSumsM, foxCumulativeSumsM)
    {
      splitEntropy(root->left, board, cols, queryRabbit, queryFox, c,
                   rabbitCumulativeSumsM, foxCumulativeSumsM);
    }
    splitEntropy(root->right, board, cols, queryRabbit, queryFox, c,
                 rabbitCumulativeSumsM, foxCumulativeSumsM);
  }
}
void updateBST(BST *restrict const root, const char *restrict const board,
               const size_t cols,
               size_t (*queryRabbit)(const size_t, const size_t *, const size_t,
                                     const size_t, const size_t, const size_t),
               size_t (*queryFox)(const size_t, const size_t *, const size_t,
                                  const size_t, const size_t, const size_t),
               const size_t c, const size_t *restrict rabbitCumulativeSumsM,
               const size_t *restrict foxCumulativeSumsM) {
  switch (root->tag) {
  case Leaf:
    splitEntropy(root, board, cols, queryRabbit, queryFox, c,
                 rabbitCumulativeSumsM, foxCumulativeSumsM);

    break;
  case Root:
    if (calculateEntropy(
            queryRabbit(c, rabbitCumulativeSumsM, root->topLeftCorner.snd,
                        root->topLeftCorner.fst, root->botRightCorner.snd,
                        root->botRightCorner.fst),
            queryFox(c, foxCumulativeSumsM, root->topLeftCorner.snd,
                     root->topLeftCorner.fst, root->botRightCorner.snd,
                     root->botRightCorner.fst)) < lowerLimitSize)
      mergeBST(root);

    break;
  }
}

// -------------------------------------------------------------------------------
// //

// The following functions might require access to stuff at main.c
// (and possibly more).

// -------------------------------------------------------------------------------
// //

/* // The return type is not likely to just be an SizeTPair. */
/* // Info could be stored in the BST nodes. This can be dangerous, */
/* // since info can become outdated. */
/* // Another solution for this is the usage of a vector for */
/* // taking note of the positions of each kind of entity, */
/* // and then merely looking for enteties that satisfy a */
/* // given restriction. It would also be possible to pass */
/* // down copies of sub-vectors that only include possibly */
/* // valid entities for the partition. At the cost of memory, */
/* // we might spend less time. The memory cost for this can be */
/* // big though, since this would require recursive calls. */
/* SizeTPair collect( BST* root ) { */
/*   // recursively going down the tree */
/*   // it seems likely that each node should hold */
/*   // information */
/* } */

// -------------------------------------------------------------------------------
// //

Maybe selectCutNaive(SizeTPair *restrict const topLeft,
                     SizeTPair *restrict const botRight, const CutAxis axis) {
  // Just cut it evenly, a simple division by 2 across both axes.

  const size_t lowerLimit = 64;
  size_t mid;
  size_t hasCut;
  Maybe result = (Maybe){.hasValue = 0};

  switch (axis) {
  case CutHori:
    hasCut =
        (sndSizeTPair(botRight) - sndSizeTPair(topLeft)) >> 1 >= lowerLimit;

    if (hasCut) {
      mid = (sndSizeTPair(topLeft) + sndSizeTPair(botRight)) >> 1;

      result.value =
          newSizeTPairPair(newSizeTPair(fstSizeTPair(topLeft), mid),
                           newSizeTPair(fstSizeTPair(botRight), mid));
      result.hasValue = 1;
    }

    break;

  case CutVerti:
    hasCut =
        (fstSizeTPair(botRight) - fstSizeTPair(topLeft)) >> 1 >= lowerLimit;

    if (hasCut) {

      mid = (fstSizeTPair(topLeft) + fstSizeTPair(botRight)) >> 1;
      result.value =
          newSizeTPairPair(newSizeTPair(mid, sndSizeTPair(topLeft)),
                           newSizeTPair(mid, sndSizeTPair(botRight)));
      result.hasValue = 1;
    }

    break;

    // default:
    //   printf("\n\nERROR at selectCutNaive: invalid axis.\n\n");
    //
    //   abort();
    //
    //   break;
  }

  return result;
}

Maybe selectCutBalancedEntropy(
    SizeTPair *restrict const topLeft, SizeTPair *restrict const botRight,
    const CutAxis axis,
    size_t (*queryRabbit)(const size_t, const size_t *, const size_t,
                          const size_t, const size_t, const size_t),
    size_t (*queryFox)(const size_t, const size_t *, const size_t, const size_t,
                       const size_t, const size_t),
    const size_t c, const size_t *restrict rabbitCumulativeSumsM,
    const size_t *restrict foxCumulativeSumsM) {
  // drag a ruler, from one side to the other,
  // until the ratio of entropy between the sides
  // shifts in proportion (from >0.5 to <=0.5, or vice-versa).

  // this is O(n)*C, where C is the cost of determining the entropy.
  // the calculation for the entropy should be rather low, so no big
  // worries.

  // it is O(n) since "dragging the ruler" means iterating through
  // the entities from one side to the other, and recalculating
  // the new entropy value for each side as it goes.
  // hopefully, it is not expensive to be able to iterate through
  // the entities.

  // unfortunately, each generation getting the data for the entropy
  // is n * m.
  // hopefully this does not ruin the performance by itself.
  size_t start, end, bestCut, bestDifference = SIZE_MAX;
  const size_t lowerLimitEntropy = 0.375 * lowerLimitSize;
  size_t hasCut = 0;
  Maybe result = (Maybe){.hasValue = 0};
  const size_t topLeftFst = topLeft->fst;
  const size_t topLeftSnd = topLeft->snd;
  const size_t botRightFst = botRight->fst;
  const size_t botRightSnd = botRight->snd;
  size_t (*qRabbits)(const size_t, const size_t *, const size_t, const size_t,
                     const size_t, const size_t) = queryRabbit;
  size_t (*qFoxes)(const size_t, const size_t *, const size_t, const size_t,
                   const size_t, const size_t) = queryFox;
  const size_t *const restrict foxCum = foxCumulativeSumsM;
  const size_t *const restrict rabbitCum = rabbitCumulativeSumsM;

  switch (axis) {
  case CutHori:
    start = topLeftSnd;
    end = botRightSnd;

    break;

  case CutVerti:
    start = topLeftFst;
    end = botRightFst;

    break;

    // default:
    //   printf("\n\nERROR at selectCutRandom: invalid axis.\n\n");
    //
    //   abort();
    //
    //   break;
  }

  end = (end < lowerLimitSize) ? 0 : end - lowerLimitSize;
  for (size_t pos = start + lowerLimitSize; pos <= end; pos++) {
    size_t entropyLeft, entropyRight;
    switch (axis) {
    case CutHori:
      entropyLeft = calculateEntropy(
          qRabbits(c, rabbitCum, topLeftSnd, topLeftFst, pos, botRightFst),
          qFoxes(c, foxCum, topLeftSnd, topLeftFst, pos, botRightFst));
      entropyRight = calculateEntropy(
          qRabbits(c, rabbitCum, pos + 1, topLeftFst, botRightSnd, botRightFst),
          qFoxes(c, foxCum, pos + 1, topLeftFst, botRightSnd, botRightFst));
      break;

    case CutVerti:
      entropyLeft = calculateEntropy(
          qRabbits(c, rabbitCum, topLeftSnd, topLeftFst, botRightSnd, pos),
          qFoxes(c, foxCum, topLeftSnd, topLeftFst, botRightSnd, pos));
      entropyRight = calculateEntropy(
          qRabbits(c, rabbitCum, topLeftSnd, pos + 1, botRightSnd, botRightFst),
          qFoxes(c, foxCum, topLeftSnd, pos + 1, botRightSnd, botRightFst));
      break;

      // default:
      //   printf("\n\nERROR at selectCutBalancedEntropy: invalid axis.\n\n");
      //
      //   abort();
      //
      //   break;
    }
    const size_t difference = entropyLeft > entropyRight
                                  ? entropyLeft - entropyRight
                                  : entropyRight - entropyLeft;

    if (difference < bestDifference && entropyLeft >= lowerLimitEntropy &&
        entropyRight >= lowerLimitEntropy) {
      bestDifference = difference;
      bestCut = pos;
      hasCut = 1;
    }
  }

  switch (axis) {
  case CutHori:
    if (hasCut) {
      result.value = newSizeTPairPair(newSizeTPair(topLeftFst, bestCut),
                                      newSizeTPair(botRightFst, bestCut));
      result.hasValue = 1;
    }

    break;

  case CutVerti:
    if (hasCut) {
      result.value =
          newSizeTPairPair(newSizeTPair(bestCut, sndSizeTPair(topLeft)),
                           newSizeTPair(bestCut, sndSizeTPair(botRight)));
      result.hasValue = 1;
    }

    break;

    // default:
    //   printf("\n\nERROR at selectCutBalancedEntropy: invalid axis.\n\n");
    //
    //   abort();
    //
    //   break;
  }

  if (!hasCut)
    return selectCutRandom(topLeft, botRight, axis);

  return result;
}

Maybe selectCutRandom(SizeTPair *restrict const topLeft,
                      SizeTPair *restrict const botRight, const CutAxis axis) {
  // Randomized cut.

  size_t cutCoord;
  Maybe result = (Maybe){.hasValue = 0};
  size_t randomNumber;
  const size_t lowerLimit = 64;
  size_t hasCut;

  switch (axis) {
  case CutHori:
    if (sndSizeTPair(botRight) - sndSizeTPair(topLeft) + 1 <= 2 * lowerLimit)
      break;
    randomNumber = (rand() % (sndSizeTPair(botRight) - sndSizeTPair(topLeft) +
                              1 - (2 * lowerLimit))) +
                   lowerLimit;

    hasCut =
        (sndSizeTPair(botRight) - sndSizeTPair(topLeft)) >> 1 >= lowerLimit &&
        randomNumber >= lowerLimit + sndSizeTPair(botRight) &&
        sndSizeTPair(topLeft) >= lowerLimit + randomNumber;

    if (hasCut) {
      cutCoord =
          (sndSizeTPair(topLeft) +
           (rand() % (sndSizeTPair(botRight) - sndSizeTPair(topLeft) + 1)));

      result.value =
          newSizeTPairPair(newSizeTPair(fstSizeTPair(topLeft), cutCoord),
                           newSizeTPair(fstSizeTPair(botRight), cutCoord));
      result.hasValue = 1;
    }

    break;

  case CutVerti:
    if (fstSizeTPair(botRight) - fstSizeTPair(topLeft) + 1 <= 2 * lowerLimit)
      break;
    randomNumber = (rand() % (fstSizeTPair(botRight) - fstSizeTPair(topLeft) +
                              1 - (2 * lowerLimit))) +
                   lowerLimit;

    hasCut =
        (sndSizeTPair(botRight) - sndSizeTPair(topLeft)) >> 1 >= lowerLimit &&
        randomNumber >= 5 + fstSizeTPair(botRight) &&
        fstSizeTPair(topLeft) >= 5 + randomNumber;

    if (hasCut) {
      cutCoord =
          (fstSizeTPair(topLeft) +
           (rand() % (fstSizeTPair(botRight) - fstSizeTPair(topLeft) + 1)));

      result.value =
          newSizeTPairPair(newSizeTPair(cutCoord, sndSizeTPair(topLeft)),
                           newSizeTPair(cutCoord, sndSizeTPair(botRight)));
      result.hasValue = 1;
    }

    break;

    // default:
    //   printf("\n\nERROR at selectCutNaive: invalid axis.\n\n");
    //
    //   abort();
    //
    //   break;
  }

  // if (!hasCut) {
  //   result = selectCutNaive(topLeft, botRight, axis);
  // }

  return result;
}

// -------------------------------------------------------------------------------
// //

/* void decisionMakingLeaf ( BST* root ) { */
/*   // check searchBorderBST, in particular the first */
/*   // part of the inner if-statement */

/*   // or, more generically, just play the game for this */
/*   // particular section. */
/* } */

/* void decisionMakingNonLeaf ( BST* root ) { */
/*   // check searchBorderBST, in particular the second */
/*   // part of the inner if-statement   */

/*   // or, more generically, just play the game for this */
/*   // particular section. */
/* } */

// -------------------------------------------------------------------------------
// //

/* // This function must use openMP. */
/* // The fstCoord is always either the leftmost or the topmost coord, and the
 */
/* // sndCoord is always either the rightmost or the bottommost coord. */
/* // Where is the coord (0, 0)? Top-left? Bottom-right? Neither? This must be
 * checked. */
/* // I assume it is on the top-left. */
// void searchBorderBST(BST *root, SizeTPair fstCoord, SizeTPair sndCoord,
//                      size_t isVerti) {
//   if (root == NULL) {
//     printf("ERROR: Attempted to searchBorderBST for root == NULL!");
//     abort();
//   }
//   // this (isVerti) should be computed beforehand, as follows. */
//   // size_t isVerti = fstCoord . first - sndCoord . first == 0 ; */
//   // if this if-condition passes, it means the border is still valid, */
//   // otherwise nothing is done and the thread simply goes back. */
//   if ((isVerti && (fstCoord.snd <= (root->topLeftCorner).snd ||
//                    sndCoord.snd >= (root->botRightCorner).snd)) ||
//       (!(isVerti) && (fstCoord.fst <= (root->topLeftCorner).fst ||
//                       sndCoord.fst >= (root->botRightCorner).fst))) {
//     if (root->left == NULL && root->right == NULL) {
//       // do critical, end-partition, stuff */
//       // for instance, call the game single-step evaluation function */
//       // decide whether or not this BST node should be split */
//       // (merging is not valid at end-partition BST nodes) */
//
//       // the following condition checks if the invariant height/width
//       // matches. */
//       // this is only useful for when we reach a leaf, */
//       // for otherwise the current partition does not have to match */
//       // such parameters, as the goal partitions could be within it
//       // somewhere. */
//       //  maybe my idea is wrong, though. */
//       if ((isVerti && (fstCoord.fst == (root->topLeftCorner).fst ||
//                        fstCoord.fst == (root->botRightCorner).fst)) ||
//           (!(isVerti) && (fstCoord.snd == (root->topLeftCorner).snd ||
//                           fstCoord.snd == (root->botRightCorner).snd))) {
//
//         decisionMakingLeaf(root);
//       }
//     } else {
// // do critical, non-end-partition, stuff */
// // go left and send another thread to the right */
// // whichever arrives here sooner disappears */
// // the one that arrives later gets to do the decision-making */
// // that is, decide whether or not this BST node should be */
// // merged or split, by reevaluating the entropy. (how could */
// // this entropy have changed? at end-partitions the goal is */
// // to call a game single-step evaluation function and then */
// // propagate the changes by going up) */
// #pragma omp task
//       {
// #pragma omp task untied
//         {
//           searchBorderBST(root->left, fstCoord, sndCoord, isVerti);
//         }
//
// #pragma omp task untied
//         {
//           searchBorderBST(root->right, fstCoord, sndCoord, isVerti);
//         }
//
// #pragma omp taskwait
//
//         decisionMakingNonLeaf(root);
//       }
//     }
//   }
// }

// -------------------------------------------------------------------------------
// //

// TODO
// collection (for entropy) -- This means having a way to get the number of
// bunnies and foxes within a space, as well as the total space.
// This is somewhat difficult to achieve without big expenses.
// How can we do this incrementally?

// Decision-making function.
// This has to do with baseline levels for merging/splitting.
// However, should it not have more to do with the relative amount of entropy
// out there? A segmentation tree would be great for lazy-updates.

// Search function.
// A simple binary search tree function. The criterium? Intervals.
// It must exist so that we can know the adjacent partitions.
// More concretely, given a pair of points (forming a straight line),
// how do we found a partition that shares them? Is this unique?

// This is problematic. Look at the following partitioning of a
// rectangle. The bottom-right partition shares a border with two
// rectangles at the same time. This means that, in a search,
// given the whole border (the pair of points forming a stright line),
// We must find every single partition matching that border in any way.

/*****************/
/* |-------|---| */
/* |       |   | */
/* |----|------- */
/* |    |      | */
/* |-----------| */
/*****************/

// -------------------------------------------------------------------------------
// //
// -------------------------------------------------------------------------------
// //

// The code sections end here.

// -------------------------------------------------------------------------------
// //
// -------------------------------------------------------------------------------
// //

/* int main(void) { */
/*   return 0; */
/* } */
