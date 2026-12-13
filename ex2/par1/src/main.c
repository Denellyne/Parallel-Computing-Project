#include "Misc/Misc.h"
#include "Misc/Tree.h"
#include "Misc/Vector.h"
#include <omp.h>
#include <stdalign.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define FOX 'F'
#define RABBIT 'R'
#define ROCK '*'
#define EMPTY ' '

#define NORTH 'N'
#define EAST 'E'
#define SOUTH 'S'
#define WEST 'W'
#define OUT_OF_BOUNDS '#'
#define INIT_HUNGER 0
#define INIT_PROC 0

#ifdef DEBUG
#define DEBUG_PRINT(fmt, ...) fprintf(stderr, "DEBUG: " fmt, __VA_ARGS__)
#else
#define DEBUG_PRINT(fmt, ...) // Do nothing
#endif

struct gameInfo {
  short genProcRabbits, genProcFoxes, genFoodFoxes, r, c;
  size_t nGen; // num of generations to compute

  char *restrict boardM;
  char *restrict swapM;
  short *restrict procArrM;
  short *restrict procSwapM;
  short *restrict hungerArrM;
  short *restrict hungerSwapM;
  size_t *restrict rabbitCumulativeSumsM; // (r+1) x (c+1), flat
  size_t *restrict foxCumulativeSumsM;    // (r+1) x (c+1), flat
};
static inline int handleRabbit(const short proc, const size_t pos,
                               short *restrict const procSwap,
                               char *restrict const swap);
void printStateTemp(const struct gameInfo *restrict game);
static inline bool safePlayFast(const BST *restrict const leaf, const size_t i,
                                const size_t j);
// ADJACENT CEnode HELPERS
// ----------------------------------------------------------------------------

// Entity Count - Prefix Summary Logic
// ----------------------------------------------------------------------------

static void
_updateEntityCumulativeSums(const struct gameInfo *restrict game,
                            size_t *restrict const entityCumulativeSumsM,
                            const char target) {
  const size_t rows = (size_t)game->r;
  const size_t cols = (size_t)game->c;
  const size_t width = cols + 1;
  const char *restrict const board = game->boardM;
  size_t *restrict const cumSums = entityCumulativeSumsM;

  // padding: row_0 and column_0 must be 0
  memset(cumSums, 0, sizeof(size_t) * (rows + 1) * width);

  // compute cumulativeSums matrix in two race-free passes (rows, then cols)
#pragma omp taskloop collapse(1)                                               \
    shared(board, cumSums, target, rows, cols, width)
  for (size_t pRow = 1; pRow <= rows; pRow++) {
    const size_t idx1 = pRow * width;
    const size_t rowOffset = (pRow - 1) * cols;
    size_t rowSum = 0;
    for (size_t pCol = 1; pCol <= cols; pCol++) {
      rowSum += (board[rowOffset + (pCol - 1)] == target ? 1 : 0);
      cumSums[idx1 + pCol] = rowSum;
    }
  }

#pragma omp taskloop collapse(1) shared(cumSums, rows, cols, width)
  for (size_t pRow = 1; pRow <= rows; pRow++) {
    const size_t idx1 = pRow * width;
    for (size_t pCol = 1; pCol <= cols; pCol++) {
      cumSums[idx1 + pCol] += cumSums[idx1 - width + pCol];
    }
  }
}
static void updateFoxCumulativeSums(const struct gameInfo *restrict game) {
  _updateEntityCumulativeSums(game, game->foxCumulativeSumsM, FOX);
}
static void updateRabbitCumulativeSums(const struct gameInfo *restrict game) {
  _updateEntityCumulativeSums(game, game->rabbitCumulativeSumsM, RABBIT);
}

// Number of entities in the submatrix (tlRow,tlCol)-(brRow,brCol)
static size_t query(const size_t *restrict const cumulativeSums,
                    const size_t width, const size_t tlRow, const size_t tlCol,
                    const size_t brRow, const size_t brCol) {
  const size_t *cumSums = cumulativeSums;
  const size_t idx1 = (brRow + 1) * width;
  const size_t idx2 = tlRow * width;
  return cumSums[idx1 + (brCol + 1)] - cumSums[idx2 + (brCol + 1)] -
         cumSums[idx1 + tlCol] + cumSums[idx2 + tlCol];
}

static size_t getRabbitCount(const size_t c,
                             const size_t *restrict rabbitCumulativeSumsM,
                             const size_t tlRow, const size_t tlCol,
                             const size_t brRow, const size_t brCol) {
  return query(rabbitCumulativeSumsM, c + 1, tlRow, tlCol, brRow, brCol);
}

static size_t getFoxCount(const size_t c,
                          const size_t *restrict foxCumulativeSumsM,
                          const size_t tlRow, const size_t tlCol,
                          const size_t brRow, const size_t brCol) {
  return query(foxCumulativeSumsM, c + 1, tlRow, tlCol, brRow, brCol);
}

static void printQuery(const struct gameInfo *restrict game, const char target,
                       const size_t tlRow, const size_t tlCol,
                       const size_t brRow, const size_t brCol) {
  if (target == FOX) {
    printf("FOX: query(%zu,%zu,%zu,%zu) = %zu\n", tlRow, tlCol, brRow, brCol,
           getFoxCount(game->c, game->foxCumulativeSumsM, tlRow, tlCol, brRow,
                       brCol));
  } else if (target == RABBIT) {
    printf("RABBIT: query(%zu,%zu,%zu,%zu) = %zu\n", tlRow, tlCol, brRow, brCol,
           getRabbitCount(game->c, game->rabbitCumulativeSumsM, tlRow, tlCol,
                          brRow, brCol));
  }
}

#define checkDirection(result, condition)                                      \
  ((condition) ? OUT_OF_BOUNDS : (result))
// MOVE SELECTION LOGIC
// ----------------------------------------------------------------------------
// static inline char checkDirection(const char result, const int condition) {
//   return (condition) ? OUT_OF_BOUNDS : result;
// }
// NOTE: Move selection should ALWAYS be made based on the game->boardM state
// and not the game->swapM state
static inline char _selectMove(const struct gameInfo *restrict const game,
                               const char target, const size_t g,
                               const size_t row, const size_t col) {

  size_t i = 0;
  const char *restrict const board = game->boardM;
  const size_t r = game->r, c = game->c;
  const size_t pos = c * row + col;
  char moves[4]; // priority - N,E,S,W

  // Can move N?
  if (checkDirection(board[pos - c], row == 0) == target)
    moves[i++] = NORTH;
  if (checkDirection(board[pos + 1], col + 1 == c) == target)
    moves[i++] = EAST;
  if (checkDirection(board[pos + c], row + 1 == r) == target)
    moves[i++] = SOUTH;
  if (checkDirection(board[pos - 1], col == 0) == target)
    moves[i++] = WEST;

  DEBUG_PRINT(
      "<SelectMove>\tBoard[Row][Col]=%c, G=%zu, Row=%zu, Col=%zu, I=%zu\n",
      game->boardM[game->c * row + col], g, row, col, i);
  return (i != 0) ? moves[(g + row + col) % i] : EMPTY;
}

static inline char selectMoveRabbit(const struct gameInfo *restrict const game,
                                    const size_t g, const size_t row,
                                    const size_t col) {
  return _selectMove(game, EMPTY, g, row, col);
}

static inline char selectMoveFox(const struct gameInfo *const restrict game,
                                 const size_t g, const size_t row,
                                 const size_t col) {
  const char rabbitDirection = _selectMove(game, RABBIT, g, row, col);
  return rabbitDirection == EMPTY ? _selectMove(game, EMPTY, g, row, col)
                                  : rabbitDirection;
}

// MOVE HANDLERS
// ----------------------------------------------------------------------------
static inline void handleMoveRabbit(const BST *restrict const leaf,
                                    Vector *const restrict head,
                                    const struct gameInfo *restrict game,
                                    const size_t gen, const size_t i,
                                    const size_t j) {
  size_t next_i = i, next_j = j;
  const size_t pos = game->c * i + j;
  const short proc = game->procArrM[pos];
  const bool canProc = (proc >= game->genProcRabbits);

  const char direction = selectMoveRabbit(game, gen, i, j);
  switch (direction) {
  case NORTH:
    next_i--;
    break;
  case SOUTH:
    next_i++;
    break;
  case EAST:
    next_j++;
    break;
  case WEST:
    next_j--;
    break;
  case EMPTY: {
    game->swapM[pos] = RABBIT;
    game->procSwapM[pos] = proc + 1;
  }
    goto noMove;
    break;
  }

  if (canProc) { // Proc

    if (!safePlayFast(leaf, next_i, next_j)) {
      addNode(head, (Entry){
                        .i = next_i,
                        .j = next_j,
                        .procreated = direction,
                        .proc = INIT_PROC,
                    });
    } else {
      const size_t newPos = game->c * next_i + next_j;
      handleRabbit(INIT_PROC, newPos, game->procSwapM, game->swapM);
    }
    if (!safePlayFast(leaf, i, j)) {
      addNode(head, (Entry){
                        .i = i,
                        .j = j,
                        .procreated = EMPTY,
                        .proc = INIT_PROC,
                    });
    } else {
      game->swapM[pos] = RABBIT;
      game->procSwapM[pos] = INIT_PROC;
    }

  } else {
    if (!safePlayFast(leaf, next_i, next_j)) {
      addNode(head, (Entry){.i = next_i,
                            .j = next_j,
                            .procreated = EMPTY,
                            .proc = proc + 1});
    } else {
      const size_t newPos = game->c * next_i + next_j;
      handleRabbit(proc + 1, newPos, game->procSwapM, game->swapM);
    }
  }

noMove:
  DEBUG_PRINT("<HandleMoveRab>\tR(%zu,%zu) next=(%zu,%zu) "
              "game->swapM(next)='%c' proc=%d\n",
              i, j, next_i, next_j, game->swapM[game->c * next_i + next_j],
              game->procSwapM[game->c * next_i + next_j]);
}

static inline void handleMoveFox(Vector *const restrict head,
                                 const struct gameInfo *const restrict game,
                                 const size_t gen, const size_t i,
                                 const size_t j) {
  size_t next_i = i, next_j = j;
  const size_t pos = game->c * i + j;
  const short proc = game->procArrM[pos];
  short hunger = game->hungerArrM[pos];
  const bool canProc = (proc >= game->genProcFoxes);

  const char direction = selectMoveFox(game, gen, i, j);

  switch (direction) {
  case NORTH:
    next_i--;
    break;
  case SOUTH:
    next_i++;
    break;
  case EAST:
    next_j++;
    break;
  case WEST:
    next_j--;
    break;
  case EMPTY:
    game->swapM[pos] = FOX;
    game->procSwapM[pos] = proc + 1;
    game->hungerSwapM[pos] = hunger + 1;
    goto noMoveFox;
    break;
  }
  const size_t newPos = game->c * next_i + next_j;

  if (canProc) {

    addNode(head, (Entry){.i = next_i,
                          .j = next_j,
                          .procreated = direction,
                          .proc = INIT_PROC,
                          .hunger = hunger + 1});
  } else {
    addNode(head, (Entry){.i = next_i,
                          .j = next_j,
                          .procreated = EMPTY,
                          .proc = proc + 1,
                          .hunger = hunger + 1});
  }
noMoveFox:

  DEBUG_PRINT(
      "<HandleMoveFox>\tF(%zu,%zu) next=(%zu,%zu) game->swapM(next)='%c' "
      "proc=%d hunger(next)=%d\n",
      i, j, next_i, next_j, game->swapM[game->c * next_i + next_j],
      game->procSwapM[game->c * next_i + next_j],
      game->hungerSwapM[game->c * next_i + next_j]);
}

static inline void calculateFoxState(BST *restrict const leaf,
                                     struct gameInfo *restrict game,
                                     const size_t gen) {
  const char *restrict const board = game->boardM;
  const size_t r = leaf->botRightCorner.snd, c = leaf->botRightCorner.fst;
  char *restrict const swap = game->swapM;
  short *restrict const procSwap = game->procSwapM;
  const short *restrict const proc = game->procArrM;
  Vector *restrict const vec = leaf->vec;

  for (size_t i = leaf->topLeftCorner.snd; i <= r; i++) {
#pragma GCC ivdep
    for (size_t j = leaf->topLeftCorner.fst; j <= c; j++) {

      const size_t pos = game->c * i + j;

      switch (board[pos]) {
      case FOX:
        handleMoveFox(vec, game, gen, i, j);
        break;

      case RABBIT:
        swap[pos] = RABBIT;
        procSwap[pos] = proc[pos];
        break;

      case ROCK:
        swap[pos] = ROCK;
        break;
      }
    }
  }
}

// UPDATE RABBIT POSITIONS
// ----------------------------------------------------------------------------
static inline void calculateRabbitState(BST *restrict const leaf,
                                        struct gameInfo *restrict const game,
                                        const size_t gen) {

  const char *restrict const board = game->boardM;
  const size_t r = leaf->botRightCorner.snd, c = leaf->botRightCorner.fst;
  char *restrict const swap = game->swapM;
  short *restrict const procSwap = game->procSwapM;
  short *restrict const proc = game->procArrM;
  short *restrict const hungerSwap = game->hungerSwapM;
  short *restrict const hunger = game->hungerArrM;
  Vector *restrict const vec = leaf->vec;

  for (size_t i = leaf->topLeftCorner.snd; i <= r; i++) {
#pragma GCC ivdep
    for (size_t j = leaf->topLeftCorner.fst; j <= c; j++) {
      const size_t pos = game->c * i + j;
      switch (board[pos]) {
      case RABBIT:
        handleMoveRabbit(leaf, vec, game, gen, i, j);
        break;
      case FOX:
        swap[pos] = FOX;
        procSwap[pos] = proc[pos];
        hungerSwap[pos] = hunger[pos];
        break;

      case ROCK:
        swap[pos] = ROCK;
        break;
      }
    }
  }
}

static inline int handleRabbit(const short proc, const size_t pos,
                               short *restrict const procSwap,
                               char *restrict const swap) {

  switch (swap[pos]) {
  case EMPTY:
    swap[pos] = RABBIT;
    procSwap[pos] = proc;
    return 0;
  case RABBIT:
    procSwap[pos] = MAX(proc, procSwap[pos]);
    return -1;
  }
  return 0;
}
static inline int handleFox(const short hunger, const short proc,
                            const size_t pos, short *restrict const hungerSwap,
                            short *restrict const procSwap,
                            char *restrict const swap) {

  switch (swap[pos]) {
  case EMPTY:
    swap[pos] = FOX;
    procSwap[pos] = proc;
    hungerSwap[pos] = hunger;
    return 0;
  case FOX:
    if (proc > procSwap[pos]) {
      procSwap[pos] = proc;
      hungerSwap[pos] = hunger;
    } else if (proc == procSwap[pos] && hunger < hungerSwap[pos])
      hungerSwap[pos] = hunger;

    return -1;
  case RABBIT:
    swap[pos] = FOX;
    procSwap[pos] = proc;
    hungerSwap[pos] = INIT_HUNGER;
    return -1;
  }
  return 0;
}

static inline bool safePlayFast(const BST *restrict const leaf, const size_t i,
                                const size_t j) {
  // Returns true if the play, represented by (i, j) from entity
  // is strictly within the partition represented by leaf.
  // That is, it returns false if (i, j) is at the border or
  // outside of it.
  return i >= leaf->topLeftCorner.snd && i <= leaf->botRightCorner.snd &&
         j >= leaf->topLeftCorner.fst && j <= leaf->botRightCorner.fst;
}
static inline bool safePlay(const BST *restrict const leaf,
                            const Entry *restrict const entity) {
  // Returns true if the play, represented by (i, j) from entity
  // is strictly within the partition represented by leaf.
  // That is, it returns false if (i, j) is at the border or
  // outside of it.
  return entity->i >= leaf->topLeftCorner.snd &&
         entity->i <= leaf->botRightCorner.snd &&
         entity->j >= leaf->topLeftCorner.fst &&
         entity->j <= leaf->botRightCorner.fst;
}

static inline Vector *updateFoxStateVec(BST *restrict const leaf,
                                        struct gameInfo *restrict game,
                                        Vector *restrict const vec) {
  const char *restrict const board = game->boardM;
  const size_t c = game->c;
  char *restrict const swap = game->swapM;
  short *restrict const procSwap = game->procSwapM;
  short *restrict const hungerSwap = game->hungerSwapM;
  const short genFoodFoxes = game->genFoodFoxes;
  Entry *restrict const data = vec->data;
  const size_t vecSize = vec->size;
  size_t vecNewSize = 0;

  for (size_t idx = 0; vecSize > idx; idx++) {
    Entry head = data[idx];
    if (!safePlay(leaf, &head)) {
      data[vecNewSize++] = head;
      continue;
    }
    const size_t pos = c * head.i + head.j;

    if (board[pos] == RABBIT)
      head.hunger = 0;
    else if (head.hunger >= genFoodFoxes) {
      continue;
    }

    if (head.procreated != EMPTY) {
      size_t childPos = pos;
      switch (head.procreated) {
      case NORTH:
        childPos += c;
        break;
      case SOUTH:
        childPos -= c;
        break;
      case EAST:
        childPos--;
        break;
      case WEST:
        childPos++;
        break;
      }

      handleFox(INIT_HUNGER, INIT_PROC, childPos, hungerSwap, procSwap, swap);
    }
    handleFox(head.hunger, head.proc, pos, hungerSwap, procSwap, swap);
  }
  vec->size = vecNewSize;
  return vec;
}
static inline Vector *updateFoxState(BST *restrict const leaf,
                                     struct gameInfo *restrict game) {
  const char *restrict const board = game->boardM;
  const size_t c = game->c;
  char *restrict const swap = game->swapM;
  short *restrict const procSwap = game->procSwapM;
  short *restrict const hungerSwap = game->hungerSwapM;
  const short genFoodFoxes = game->genFoodFoxes;

  Vector *restrict const vec = leaf->vec;
  Entry *restrict const data = vec->data;
  size_t vecNewSize = 0;
  const size_t vecSize = vec->size;
  for (size_t idx = 0; vecSize > idx; idx++) {
    Entry head = data[idx];
    if (!safePlay(leaf, &head)) {
      data[vecNewSize++] = head;
      continue;
    }
    const size_t pos = c * head.i + head.j;

    if (board[pos] == RABBIT)
      head.hunger = 0;
    else if (head.hunger >= genFoodFoxes) {
      continue;
    }

    if (head.procreated != EMPTY) {
      size_t childPos = pos;
      switch (head.procreated) {
      case NORTH:
        childPos += c;
        break;
      case SOUTH:
        childPos -= c;
        break;
      case EAST:
        childPos--;
        break;
      case WEST:
        childPos++;
        break;
      }

      handleFox(INIT_HUNGER, INIT_PROC, childPos, hungerSwap, procSwap, swap);
    }
    handleFox(head.hunger, head.proc, pos, hungerSwap, procSwap, swap);
  }
  vec->size = vecNewSize;
  return vec;
}
static inline Vector *updateRabbitStateVec(BST *restrict const leaf,
                                           struct gameInfo *restrict game,
                                           Vector *restrict const vec) {

  const char *restrict const board = game->boardM;
  const size_t c = game->c;
  char *restrict const swap = game->swapM;
  short *restrict const procSwap = game->procSwapM;
  Entry *restrict const data = vec->data;
  const size_t vecSize = vec->size;
  size_t vecNewSize = 0;

  for (size_t idx = 0; idx < vecSize; idx++) {
    const Entry head = data[idx];
    if (!safePlay(leaf, &head)) {
      data[vecNewSize++] = head;
      continue;
    }
    const size_t pos = c * head.i + head.j;

    handleRabbit(head.proc, pos, procSwap, swap);
  }
  vec->size = vecNewSize;
  return vec;
}
static inline Vector *updateRabbitState(BST *restrict const leaf,
                                        struct gameInfo *restrict game) {

  const char *restrict const board = game->boardM;
  const size_t c = game->c;
  char *restrict const swap = game->swapM;
  short *restrict const procSwap = game->procSwapM;
  Vector *unplayed = NULL;

  Vector *restrict const vec = leaf->vec;

  for (size_t idx = 0; idx < vec->size; idx++) {
    const Entry head = vec->data[idx];
    if (!safePlay(leaf, &head)) {
      if (!unplayed)
        unplayed = createVectorPtr(8);
      addNode(unplayed, head);
      continue;
    }
    const size_t pos = c * head.i + head.j;

    handleRabbit(head.proc, pos, procSwap, swap);
  }
  vec->size = 0;
  return unplayed;
}

static inline Vector *
updateRabbitStateEntry(BST *restrict const root,
                       struct gameInfo *restrict const game, const size_t gen) {

  Vector *movesLhs = NULL, *movesRhs = NULL;
  switch (root->tag) {
  case Leaf: {
    calculateRabbitState(root, game, gen);
    return root->vec;
  } break;
  case Root:

#pragma omp taskgroup
  {
#pragma omp task shared(game, movesLhs)
    movesLhs = updateRabbitStateEntry(root->left, game, gen);

    movesRhs = updateRabbitStateEntry(root->right, game, gen);
  }

    movesLhs = mergeVectors(movesLhs, movesRhs);
    if (movesLhs)
      movesLhs = updateRabbitStateVec(root, game, movesLhs);

    // updateBST(root, game->swapM, game->c, getRabbitCount, getFoxCount,
    // game->c,
    //           game->rabbitCumulativeSumsM, game->foxCumulativeSumsM);
    return movesLhs;
    break;
  }
  return NULL;
}
static inline Vector *updateFoxStateEntry(BST *restrict const root,
                                          struct gameInfo *restrict const game,
                                          const size_t gen) {

  Vector *movesLhs = NULL, *movesRhs = NULL;
  switch (root->tag) {
  case Leaf:
    calculateFoxState(root, game, gen);
    movesLhs = updateFoxState(root, game);
    // updateBST(root, game->swapM, game->c, getRabbitCount, getFoxCount,
    // game->c,
    //           game->rabbitCumulativeSumsM, game->foxCumulativeSumsM);
    return movesLhs;
    break;
  case Root:

#pragma omp taskgroup
  {
#pragma omp task shared(game, movesLhs)
    movesLhs = updateFoxStateEntry(root->left, game, gen);

    movesRhs = updateFoxStateEntry(root->right, game, gen);
  }

    movesLhs = mergeVectors(movesLhs, movesRhs);
    if (movesLhs)
      movesLhs = updateFoxStateVec(root, game, movesLhs);

    updateBST(root->left, game->swapM, game->c, getRabbitCount, getFoxCount,
              game->c, game->rabbitCumulativeSumsM, game->foxCumulativeSumsM);
    updateBST(root->right, game->swapM, game->c, getRabbitCount, getFoxCount,
              game->c, game->rabbitCumulativeSumsM, game->foxCumulativeSumsM);
    return movesLhs;
    break;
  }
  return NULL;
}
static inline void calculateFoxStateEntry(BST *restrict const root,
                                          struct gameInfo *restrict const game,
                                          const size_t gen) {

  switch (root->tag) {
  case Leaf:
    calculateFoxState(root, game, gen);
    break;
  case Root:

#pragma omp taskgroup
  {
#pragma omp task shared(game)
    calculateFoxStateEntry(root->left, game, gen);

    calculateFoxStateEntry(root->right, game, gen);
  }

  break;
  }
}
static inline void
calculateRabbitStateEntry(BST *restrict const root,
                          struct gameInfo *restrict const game,
                          const size_t gen) {

  switch (root->tag) {
  case Leaf:
    calculateRabbitState(root, game, gen);
    break;
  case Root:

#pragma omp taskgroup
  {
#pragma omp task shared(game)
    calculateRabbitStateEntry(root->left, game, gen);

    calculateRabbitStateEntry(root->right, game, gen);
  }

  break;
  }
}

// SWITCH ACTIVE BOARDS AND CLEAR SWAPs
// ----------------------------------------------------------------------------
static inline void swapAndClearBoard(struct gameInfo *restrict game) {
  game->boardM = (char *)((size_t)game->boardM ^ (size_t)game->swapM);
  game->swapM = (char *)((size_t)game->boardM ^ (size_t)game->swapM);
  game->boardM = (char *)((size_t)game->boardM ^ (size_t)game->swapM);

  game->procArrM = (short *)((size_t)game->procArrM ^ (size_t)game->procSwapM);
  game->procSwapM = (short *)((size_t)game->procArrM ^ (size_t)game->procSwapM);
  game->procArrM = (short *)((size_t)game->procArrM ^ (size_t)game->procSwapM);

  game->hungerArrM =
      (short *)((size_t)game->hungerArrM ^ (size_t)game->hungerSwapM);
  game->hungerSwapM =
      (short *)((size_t)game->hungerArrM ^ (size_t)game->hungerSwapM);
  game->hungerArrM =
      (short *)((size_t)game->hungerArrM ^ (size_t)game->hungerSwapM);

  simdMemset(game->swapM, EMPTY, game->r * game->c);
  // simdMemset(game->procSwapM, INIT_PROC, game->r * game->c);
  // simdMemset(game->hungerSwapM, INIT_HUNGER, game->r * game->c);
}
// PRINT game->BOARDM
// ----------------------------------------------------------------------------

void printProcRowT(const struct gameInfo *restrict game,
                   const short *restrict m, const size_t i) {
  for (size_t j = 0; j < game->c; j++) {

    const size_t pos = game->c * i + j;
    if (game->swapM[pos] == RABBIT || game->swapM[pos] == FOX)
      printf("%hd", m[pos]);
    else
      printf("%c", game->swapM[pos]);
  }
}
void printHungerRowT(const struct gameInfo *restrict game,
                     const short *restrict m, const size_t i) {
  for (size_t j = 0; j < game->c; j++) {
    const size_t pos = game->c * i + j;
    if (game->swapM[pos] == FOX) {
      printf("%hd", m[pos]);
    } else {
      printf("%c", game->swapM[pos]);
    }
  }
}
void printProcRow(const struct gameInfo *restrict game, const short *restrict m,
                  const size_t i) {
  for (size_t j = 0; j < game->c; j++) {
    const size_t pos = game->c * i + j;
    if (game->boardM[pos] == RABBIT || game->boardM[pos] == FOX)
      printf("%hd", m[pos]);
    else
      printf("%c", game->boardM[pos]);
  }
}
void printHungerRow(const struct gameInfo *restrict game,
                    const short *restrict m, const size_t i) {
  for (size_t j = 0; j < game->c; j++) {
    const size_t pos = game->c * i + j;
    if (game->boardM[pos] == FOX) {
      printf("%hd", m[pos]);
    } else {
      printf("%c", game->boardM[pos]);
    }
  }
}
void printDashes(const size_t c) {
  for (size_t i = 0; i < c + 2; i++)
    putchar('-');
  printf("   P");
  for (size_t i = 0; i < c + 1; i++)
    putchar('-');
  printf(" H");
  for (size_t i = 0; i < c + 1; i++)
    putchar('-');
  printf("\n");
}

void printStateTemp(const struct gameInfo *restrict game) {
  printDashes(game->c);

  for (size_t i = 0; i < game->r; i++) {
    printf("|");
    for (size_t j = 0; j < game->c; j++)
      printf("%c", game->swapM[game->c * i + j]);
    printf("|   |");

    printProcRowT(game, game->procSwapM, i);
    printf("| |");

    printHungerRowT(game, game->hungerSwapM, i);
    printf("|\n");
  }
  printDashes(game->c);
}
void printState(const struct gameInfo *restrict game) {
  printDashes(game->c);

  for (size_t i = 0; i < game->r; i++) {
    printf("|");
    for (size_t j = 0; j < game->c; j++)
      printf("%c", game->boardM[game->c * i + j]);
    printf("|   |");

    printProcRow(game, game->procArrM, i);
    printf("| |");

    printHungerRow(game, game->hungerArrM, i);
    printf("|\n");
  }
  printDashes(game->c);
}

// void a(int x) {
//   if (x == 3)
//     return;
//
// #pragma omp task
//   {
//
// #pragma omp task
//     {
//       printf("%d %d\n", x, omp_get_thread_num());
//       a(x + 1);
//     }
//     printf("%d done:%d\n", x, omp_get_thread_num());
// #pragma omp task
//     {
//       printf("%d %d\n", x, omp_get_thread_num());
//       a(x + 1);
//     }
//   }
// }
//
// #pragma omp parallel
//   {
// #pragma omp single
//     a(0);
//   }
int main(int argc, char *argv[]) {

  srand(time(NULL));

  struct gameInfo game;
  size_t n = 0;
  if (fscanf(stdin, "%hd %hd %hd %zu %hd %hd %zu", &game.genProcRabbits,
             &game.genProcFoxes, &game.genFoodFoxes, &game.nGen, &game.r,
             &game.c, &n) < 0) {
    printf("Unable to read initial values\n");
    return EXIT_FAILURE;
  }

  // INIT game->BOARDM
  // ----------------------------------------------------------------------------
  alignas(ALIGNMENT) char boardM[game.r * game.c];
  alignas(ALIGNMENT) char swapM[game.r * game.c];

  // track the number of generations since last procreation
  alignas(ALIGNMENT) short procArrM[game.r * game.c];
  alignas(ALIGNMENT) short procSwapM[game.r * game.c];

  // track the number of generations since last meal
  alignas(ALIGNMENT) short hungerArrM[game.r * game.c];
  alignas(ALIGNMENT) short hungerSwapM[game.r * game.c];

  alignas(ALIGNMENT) size_t foxCumulativeSumsM[(game.r + 1) * (game.c + 1)];

  alignas(ALIGNMENT) size_t rabbitCumulativeSumsM[(game.r + 1) * (game.c + 1)];

  game.boardM = boardM;
  game.swapM = swapM;
  game.procArrM = procArrM;
  game.procSwapM = procSwapM;
  game.hungerArrM = hungerArrM;
  game.hungerSwapM = hungerSwapM;
  game.foxCumulativeSumsM = foxCumulativeSumsM;
  game.rabbitCumulativeSumsM = rabbitCumulativeSumsM;

  simdMemset(game.boardM, EMPTY, game.r * game.c);
  simdMemset(game.swapM, EMPTY, game.r * game.c);

  simdMemset(game.procArrM, INIT_PROC, game.r * game.c);
  simdMemset(game.procSwapM, INIT_PROC, game.r * game.c);

  simdMemset(game.hungerArrM, INIT_HUNGER, game.r * game.c);
  simdMemset(game.hungerSwapM, INIT_HUNGER, game.r * game.c);

  // TODO: consider a size_t simdMemset
  // simdMemsetSizeT(game.foxCumulativeSumsM, 0, (game.r + 1) * (game.c + 1));
  memset(game.foxCumulativeSumsM, 0,
         (game.r + 1) * (game.c + 1) * sizeof(size_t));
  // simdMemksetSizeT(game.rabbitCumulativeSumsM, 0, (game.r + 1) * (game.c +
  // 1));
  memset(game.rabbitCumulativeSumsM, 0,
         (game.r + 1) * (game.c + 1) * sizeof(size_t));

  for (size_t i = 0; i < n; i++) {
    char buf[16];
    size_t x, y;
    if (fscanf(stdin, "%s %zu %zu", buf, &x, &y) < 0) {
      printf("Unable to read values of game\n");
      return EXIT_FAILURE;
    }
    if (!strcmp(buf, "ROCK")) {
      game.boardM[game.c * x + y] = ROCK;
    } else if (!strcmp(buf, "FOX")) {
      game.boardM[game.c * x + y] = FOX;
      game.hungerArrM[game.c * x + y] = 0;
    } else if (!strcmp(buf, "RABBIT")) {
      game.boardM[game.c * x + y] = RABBIT;
    } else {
      printf("Not a valid option\n");
      return EXIT_FAILURE;
    }
  }

  BST *bst = init(game.c, game.boardM, getRabbitCount, getFoxCount, game.c,
                  game.rabbitCumulativeSumsM, game.foxCumulativeSumsM);
  // printBST(bst);
  // return 0;
  // printf("\n\n\n");
#ifdef DEBUG
  printf("\nGen 0\n");
  printState(&game);
#endif
  const double startTime = omp_get_wtime();

#pragma omp parallel
  {
#pragma omp single
    for (size_t gen = 0; gen < game.nGen; gen++) {
#pragma omp taskgroup
      {
#pragma omp task shared(game)
        updateRabbitCumulativeSums(&game);

#pragma omp task shared(game)
        updateFoxCumulativeSums(&game);

        updateRabbitStateEntry(bst, &game, gen);
      }

      // calculateRabbitStateEntry(bst, &game, gen);

      swapAndClearBoard(&game);

      // calculateFoxStateEntry(bst, &game, gen);

      updateFoxStateEntry(bst, &game, gen);
      updateBST(bst, game.swapM, game.c, getRabbitCount, getFoxCount, game.c,
                game.rabbitCumulativeSumsM, game.foxCumulativeSumsM);

      // prepare for next generation
      swapAndClearBoard(&game);
#ifdef DEBUG
      printf("\nGen %ld\n", gen + 1);
      printState(&game);
#endif
    }
  }

  const double endTime = omp_get_wtime();
  n = 0;
  for (size_t idx = 0; idx < game.r * game.c; idx++)
    if (game.boardM[idx] != ' ')
      n++;
  freeBST(bst);

#ifdef PRINT
  // PRINT FINAL STATE
  printf("%d %d %d %d %zd %zd %zd\n", game.genProcRabbits, game.genProcFoxes,
         game.genFoodFoxes, 0, game.r, game.c, n);
  for (size_t i = 0; i < game.r; i++) {
    for (size_t j = 0; j < game.c; j++) {
      switch (game.boardM[game.c * i + j]) {
      case RABBIT:
        printf("%s %zu %zu\n", "RABBIT", i, j);
        break;
      case FOX:
        printf("%s %zu %zu\n", "FOX", i, j);
        break;
      case ROCK:
        printf("%s %zu %zu\n", "ROCK", i, j);
        break;
      }
    }
  }
  printf("\n");
#endif

#ifdef BENCHMARK
  printf("Execution time: %f seconds\n", endTime - startTime);
#endif

  return EXIT_SUCCESS;
}
