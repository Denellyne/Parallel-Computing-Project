#ifndef __TREE__HEADER__
#define __TREE__HEADER__

#include "Vector.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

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
  size_t nBunnies       ;
  size_t nFoxes         ;
  size_t totalSpace     ;
  size_t stepIterations ;
} PartitionInfo ;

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
  union Type {
    struct Tree {
      struct BST *left;
      struct BST *right;
    } tree;

    Vector *vec;
  } data;

  PartitionInfo info;

  CutAxis creationAxis : 1;
  TypeTree tag : 1;
} BST;

// -------------------------------------------------------------------------------
// //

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
size_t fstSizeTPair(SizeTPair pair) { return pair.fst; }

size_t sndSizeTPair(SizeTPair pair) { return pair.snd; }

// The same but for SizeTPairPair.
SizeTPair fstSizeTPairPair(SizeTPairPair pair) { return pair.fst; }

SizeTPair sndSizeTPairPair(SizeTPairPair pair) { return pair.snd; }

// -------------------------------------------------------------------------------
// //

// The following function, printSizeTPair, prints a given SizeTPair,
// that is, it shows each of its entries as a pair ( fst , snd ).
void printSizeTPair(SizeTPair pair) {
  printf("( %zu , %zu )", fstSizeTPair(pair), sndSizeTPair(pair));
}

// The same but for SizeTPairPair.
void printSizeTPairPair(SizeTPairPair pair) {
  printf("(");

  printSizeTPair(fstSizeTPairPair(pair));

  printf(" , ");

  printSizeTPair(sndSizeTPairPair(pair));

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
  BST *root = (BST *)(malloc(sizeof(BST)));
  root->tag = Root;
  root->data.tree.left = NULL;
  root->data.tree.right = NULL;

  root->topLeftCorner = leftPair;
  root->botRightCorner = rightPair;

  root->creationAxis = axis;

  return root;
}

BST *newLeaf(SizeTPair leftPair, SizeTPair rightPair, CutAxis axis) {
  BST *root = (BST *)(malloc(sizeof(BST)));

  root->tag = Leaf;
  root->data.vec = createVectorPtr(4);

  root->topLeftCorner = leftPair;
  root->botRightCorner = rightPair;

  root->creationAxis = axis;

  return root;
}

BST *newLeafVec(SizeTPair leftPair, SizeTPair rightPair, CutAxis axis,
                Vector *vec) {
  BST *root = (BST *)(malloc(sizeof(BST)));

  root->tag = Leaf;
  root->data.vec = vec;

  root->topLeftCorner = leftPair;
  root->botRightCorner = rightPair;

  root->creationAxis = axis;

  return root;
}

BST *init(SizeTPair leftPair, SizeTPair rightPair, CutAxis axis) {
  BST *root = (BST *)(malloc(sizeof(BST)));
  root->tag = Root;
  root->data.tree.left = NULL;
  root->data.tree.right = NULL;

  root->topLeftCorner = leftPair;
  root->botRightCorner = rightPair;

  root->creationAxis = axis;

  return root;
}

// -------------------------------------------------------------------------------
// //

void freeBST(BST *root) {
  if (root != NULL) {
    switch (root->tag) {
    case Leaf:
      freeVectorPtr(root->data.vec);
      break;
    case Root:
      freeBST(root->data.tree.left);
      freeBST(root->data.tree.right);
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
//   freeBST(root->data.tree.left);
//
//   root->data.tree.left = newLeft;
// }
//
// void insertRightBST(BST *root, BST *newRight) {
//   freeBST(root->data.tree.right);
//
//   root->data.tree.right = newRight;
// }

// Inserts into both the left and right child nodes of a
// given tree.
// void insertLeftRightBST(BST *root, BST *newLeft, BST *newRight) {
//   freeBST(root->data.tree.left);
//   freeBST(root->data.tree.right);
//
//   root->data.tree.left = newLeft;
//   root->data.tree.right = newRight;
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
void mergeBST(BST *root) {
  if (root->tag != Root || root->data.tree.left == NULL ||
      root->data.tree.right == NULL) {
    printf("\n\nERROR: Attempted to merge a BST with null children!\n\n");
    abort();
  }

  BST *lhs = root->data.tree.left;
  BST *rhs = root->data.tree.right;
  root->tag = Leaf;
  root->data.vec = lhs->data.vec;
  lhs->data.vec = NULL;

  freeBST(lhs);
  freeBST(rhs);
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
void splitBST(BST *root, SizeTPair fstCoord, SizeTPair sndCoord) {

  if (root->tag != Leaf || root->data.vec == NULL) {
    printf("\n\nERROR: Attempted to split a BST with non null children!\n\n");
    abort();
  }
  Vector *vec = root->data.vec;
  root->tag = Root;

  root->data.tree.left = newLeafVec(root->topLeftCorner, fstCoord, !root->creationAxis, vec);
  root->data.tree.right = newLeaf(sndCoord, root->botRightCorner, !root->creationAxis);
}

// -------------------------------------------------------------------------------
// //

void printBST(BST *root) {
  if (root == NULL) {
    printf("NullTree");
  } else {
    printf("( BST ");

    printSizeTPair(root->topLeftCorner);

    printf(" ");

    printSizeTPair(root->botRightCorner);

    printf(" ");
    switch (root->tag) {
    case Leaf:
      printf(" LEAF ");
      break;
    case Root:
      printBST(root->data.tree.left);

      printf(" ");

      printBST(root->data.tree.right);
      break;
    }

    printf(" )");
  }
}

// -------------------------------------------------------------------------------
// //
// -------------------------------------------------------------------------------
// //

// The code section for entropy-based decision-making follows.

// -------------------------------------------------------------------------------
// //

// My own 2-ary min/max functions.
size_t min(size_t x, size_t y) { return x < y ? x : y; }

size_t max(size_t x, size_t y) { return x >= y ? x : y; }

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

// min( ( max( nBunnies - nFoxes , 0 ) << stepIterations ) + nFoxes , totalSpace )
size_t calculateEntropy ( PartitionInfo info ) {
  return min ( ( max ( info . nBunnies - info . nFoxes
		     , 0
		     )
	         << info . stepIterations
	       ) + info . nFoxes
	     , info . totalSpace
	     ) ;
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
/* SizeTPair collectData ( BST* root ) { */
/*   // recursively going down the tree */
/*   // it seems likely that each node should hold */
/*   // information */
/* } */

// -------------------------------------------------------------------------------
// //

SizeTPairPair selectCutNaive(SizeTPair topLeft, SizeTPair botRight,
                             CutAxis axis) {
  // Just cut it evenly, a simple division by 2 across both axes.

  size_t mid;
  SizeTPairPair cut;

  switch (axis) {
  case CutHori:
    mid = (sndSizeTPair(topLeft) + sndSizeTPair(botRight)) / 2;

    cut = newSizeTPairPair(newSizeTPair(fstSizeTPair(topLeft), mid),
                           newSizeTPair(fstSizeTPair(botRight), mid));

    break;

  case CutVerti:
    mid = (fstSizeTPair(topLeft) + fstSizeTPair(botRight)) / 2;

    cut = newSizeTPairPair(newSizeTPair(mid, sndSizeTPair(topLeft)),
                           newSizeTPair(mid, sndSizeTPair(botRight)));

    break;

  default:
    printf("\n\nERROR at selectCutNaive: invalid axis.\n\n");

    abort();

    break;
  }

  return cut;
}

SizeTPairPair selectCutBalancedEntropy ( SizeTPair topLeft , SizeTPair botRight , CutAxis axis , PartitionInfo info ) {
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
  
  size_t start , end , bestCut , bestDifference = SIZE_MAX ;
  SizeTPairPair result ;

  switch ( axis ) {
    case CutHori :
      start = sndSizeTPair( topLeft  ) ;
      end   = sndSizeTPair( botRight ) ;

      break ;

    case CutVerti :
      start = fstSizeTPair( topLeft  ) ;
      end   = fstSizeTPair( botRight ) ;

      break ;

    default :
      printf( "\n\nERROR at selectCutRandom: invalid axis.\n\n" ) ;

      abort() ;

      break ;
  }

  bestCut = start ;

  for ( size_t pos = start ; pos <= end ; pos++ ) {
    size_t entropyLeft  = calculateEntropy( info ) ;
    size_t entropyRight = calculateEntropy( info ) ;

    size_t difference =
      entropyLeft > entropyRight
        ? entropyLeft  - entropyRight
        : entropyRight - entropyLeft
      ;

    if ( difference < bestDifference ) {
      bestDifference = difference ;
      bestCut = pos ;
    }
  }

  switch ( axis ) {
    case CutHori :
      result =
        newSizeTPairPair
          ( newSizeTPair( fstSizeTPair( topLeft  ) , bestCut )
          , newSizeTPair( fstSizeTPair( botRight ) , bestCut )
          ) ;

        break ;

    case CutVerti :
      result =
        newSizeTPairPair
        ( newSizeTPair( bestCut , sndSizeTPair( topLeft  ) )
        , newSizeTPair( bestCut , sndSizeTPair( botRight ) )
        ) ;

      break ;

    default :
      printf( "\n\nERROR at selectCutBalancedEntropy: invalid axis.\n\n" ) ;

      abort() ;

      break ;
  }

  return result ;
}

SizeTPairPair selectCutRandom ( SizeTPair topLeft , SizeTPair botRight , CutAxis axis ) {
  // Just cut it evenly, a simple division by 2 across both axes.

  size_t cutCoord;
  SizeTPairPair cut;

  switch (axis) {
  case CutHori:
    cutCoord =
        (sndSizeTPair(topLeft) +
         (rand() % (sndSizeTPair(botRight) - sndSizeTPair(topLeft) + 1)));

    cut = newSizeTPairPair(newSizeTPair(fstSizeTPair(topLeft), cutCoord),
                           newSizeTPair(fstSizeTPair(botRight), cutCoord));

    break;

  case CutVerti:
    cutCoord =
        (fstSizeTPair(topLeft) +
         (rand() % (fstSizeTPair(botRight) - fstSizeTPair(topLeft) + 1)));

    cut = newSizeTPairPair(newSizeTPair(cutCoord, sndSizeTPair(topLeft)),
                           newSizeTPair(cutCoord, sndSizeTPair(botRight)));

    break;

  default:
    printf("\n\nERROR at selectCutNaive: invalid axis.\n\n");

    abort();

    break;
  }

  return cut;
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
void searchBorderBST(BST *root, SizeTPair fstCoord, SizeTPair sndCoord,
                     size_t isVerti) {
  if (root == NULL) {
    printf("ERROR: Attempted to searchBorderBST for root == NULL!");
    abort();
  }
  // this (isVerti) should be computed beforehand, as follows. */
  // size_t isVerti = fstCoord . first - sndCoord . first == 0 ; */
  // if this if-condition passes, it means the border is still valid, */
  // otherwise nothing is done and the thread simply goes back. */
  if ((isVerti && (fstCoord.snd <= (root->topLeftCorner).snd ||
                   sndCoord.snd >= (root->botRightCorner).snd)) ||
      (!(isVerti) && (fstCoord.fst <= (root->topLeftCorner).fst ||
                      sndCoord.fst >= (root->botRightCorner).fst))) {
    if (root->data.tree.left == NULL && root->data.tree.right == NULL) {
      // do critical, end-partition, stuff */
      // for instance, call the game single-step evaluation function */
      // decide whether or not this BST node should be split */
      // (merging is not valid at end-partition BST nodes) */

      // the following condition checks if the invariant height/width
      // matches. */
      // this is only useful for when we reach a leaf, */
      // for otherwise the current partition does not have to match */
      // such parameters, as the goal partitions could be within it
      // somewhere. */
      //  maybe my idea is wrong, though. */
      if ((isVerti && (fstCoord.fst == (root->topLeftCorner).fst ||
                       fstCoord.fst == (root->botRightCorner).fst)) ||
          (!(isVerti) && (fstCoord.snd == (root->topLeftCorner).snd ||
                          fstCoord.snd == (root->botRightCorner).snd))) {

        decisionMakingLeaf(root);
      }
    } else {
// do critical, non-end-partition, stuff */
// go left and send another thread to the right */
// whichever arrives here sooner disappears */
// the one that arrives later gets to do the decision-making */
// that is, decide whether or not this BST node should be */
// merged or split, by reevaluating the entropy. (how could */
// this entropy have changed? at end-partitions the goal is */
// to call a game single-step evaluation function and then */
// propagate the changes by going up) */
#pragma omp task
      {
#pragma omp task untied
        {
          searchBorderBST(root->data.tree.left, fstCoord, sndCoord, isVerti);
        }

#pragma omp task untied
        {
          searchBorderBST(root->data.tree.right, fstCoord, sndCoord, isVerti);
        }

#pragma omp taskwait

        decisionMakingNonLeaf(root);
      }
    }
  }
}

// -------------------------------------------------------------------------------
// //

// TODO
// Data-collection (for entropy) -- This means having a way to get the number of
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

#endif // !TREE
