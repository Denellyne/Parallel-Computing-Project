#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define R 5
#define C 5
#define FOX 'F'
#define RABBIT 'R'

struct gameInfo {
  short genProcRabbits, genProcFoxes, genFoodFoxes, r, c;
  size_t nGen;

  const char *restrict boardM;

  size_t *restrict rabbitCumulativeSumsM;    // (r+1) x (c+1), flat
  size_t *restrict foxCumulativeSumsM;       // (r+1) x (c+1), flat
};

static void _updateEntityCumulativeSums(const struct gameInfo *restrict game,
                                        size_t *entityCumulativeSumsM,
                                        const char target)
{
    const size_t rows  = (size_t)game->r;
    const size_t cols  = (size_t)game->c;
    const size_t width = cols + 1;

    // padding: row_0 and column_0 must be 0
    for (size_t pCol = 0; pCol < width; pCol++)
        entityCumulativeSumsM[pCol] = 0;
    for (size_t pRow = 0; pRow <= rows; pRow++)
        entityCumulativeSumsM[pRow * width] = 0;

    // compute cumulativeSums matrix
    for (size_t pRow = 1; pRow <= rows; pRow++) {
        for (size_t pCol = 1; pCol <= cols; pCol++) {
            entityCumulativeSumsM[pRow * width + pCol] =
                  entityCumulativeSumsM[(pRow - 1) * width + pCol]
                + entityCumulativeSumsM[pRow * width + (pCol - 1)]
                - entityCumulativeSumsM[(pRow - 1) * width + (pCol - 1)]
                + (game->boardM[(pRow - 1) * cols + (pCol - 1)] == target ? 1 : 0);
        }
    }
}
static void updateFoxCumulativeSums(const struct gameInfo *restrict game){
    _updateEntityCumulativeSums(game, game->foxCumulativeSumsM, FOX);
}
static void updateRabbitCumulativeSums(const struct gameInfo *restrict game){
    _updateEntityCumulativeSums(game, game->rabbitCumulativeSumsM, RABBIT);
}

// Number of entities in the submatrix (tlRow,tlCol)-(brRow,brCol)
static size_t query(const size_t *cumulativeSums, const size_t width,
                    const size_t tlRow,  const size_t tlCol,
                    const size_t brRow, const size_t brCol)
{
    return cumulativeSums[(brRow + 1) * width + (brCol + 1)]
         - cumulativeSums[tlRow       * width + (brCol + 1)]
         - cumulativeSums[(brRow + 1) * width + tlCol]
         + cumulativeSums[tlRow       * width + tlCol];
}

static size_t getRabbitCount(const struct gameInfo *restrict game,
                             const size_t tlRow, const size_t tlCol,
                             const size_t brRow, const size_t brCol) {
    return query(game->rabbitCumulativeSumsM, (size_t)game->c + 1, tlRow, tlCol, brRow, brCol);
}

static size_t getFoxCount(const struct gameInfo *restrict game,
                          const size_t tlRow, const size_t tlCol,
                          const size_t brRow, const size_t brCol) {
    return query(game->foxCumulativeSumsM, (size_t)game->c + 1, tlRow, tlCol, brRow, brCol);
}

static void printQuery(const struct gameInfo *restrict game, const char target,
                       const size_t tlRow,  const size_t tlCol,
                       const size_t brRow, const size_t brCol) {
    if (target == FOX) {
        printf("FOX: query(%zu,%zu,%zu,%zu) = %zu\n", tlRow, tlCol, brRow, brCol,
               getFoxCount(game, tlRow, tlCol, brRow, brCol));
    } else if (target == RABBIT) {
        printf("RABBIT: query(%zu,%zu,%zu,%zu) = %zu\n", tlRow, tlCol, brRow, brCol,
               getRabbitCount(game, tlRow, tlCol, brRow, brCol));
    }
}

// Reference brute-force count, used to verify query()
static size_t brute(const struct gameInfo *restrict game, char target,
                    size_t ur, size_t lc, size_t br, size_t rc) {
    size_t n = 0;
    for (size_t row = ur; row <= br; row++)
        for (size_t col = lc; col <= rc; col++)
            n += (game->boardM[row * (size_t)game->c + col] == target);
    return n;
}

static int verifyAll(const struct gameInfo *restrict game, const size_t *sums,
                     char target)
{
    const size_t rows = (size_t)game->r, cols = (size_t)game->c;
    size_t checked = 0;
    int bad = 0;
    for (size_t ur = 0; ur < rows; ur++)
        for (size_t lc = 0; lc < cols; lc++)
            for (size_t br = ur; br < rows; br++)
                for (size_t rc = lc; rc < cols; rc++) {
                    checked++;
                    if (query(sums, cols + 1, ur, lc, br, rc)
                            != brute(game, target, ur, lc, br, rc)) {
                        printf("FAIL: %c query(%zu,%zu,%zu,%zu)\n",
                               target, ur, lc, br, rc);
                        bad = 1;
                    }
                }
    printf("%s: %zu rectangle queries checked vs brute force ('%c')\n",
           bad ? "FAIL" : "PASS", checked, target);
    return bad;
}

// int main(void)
// {
//     const size_t expectedFoxSums[R + 1][C + 1] = {
//         {0, 0, 0, 0, 0, 0},
//         {0, 0, 0, 0, 0, 1},
//         {0, 1, 1, 1, 1, 3},
//         {0, 1, 1, 1, 1, 3},
//         {0, 1, 1, 1, 1, 3},
//         {0, 1, 1, 1, 1, 4},
//     };

//     size_t foxCumulativeSumsM[R + 1][C + 1]    = {{0}};
//     size_t rabbitCumulativeSumsM[R + 1][C + 1] = {{0}};

//     const char m[R][C] = {
//         {'*', '_', 'R', '_', 'F'},
//         {'F', '_', '_', '_', 'F'},
//         {'_', '_', '_', '_', '*'},
//         {'R', '_', '_', '_', '_'},
//         {'R', '_', '_', '_', 'F'},
//     };

//     int fail = 0;

//     struct gameInfo game = {0};
//     game.r = R;
//     game.c = C;
//     /* FIX: pass pointers to the first element of the flat storage */
//     game.boardM                = &m[0][0];
//     game.foxCumulativeSumsM    = &foxCumulativeSumsM[0][0];
//     game.rabbitCumulativeSumsM = &rabbitCumulativeSumsM[0][0];

//     updateFoxCumulativeSums(&game);
//     updateRabbitCumulativeSums(&game);

//     const size_t *cumulativeSums = game.foxCumulativeSumsM;

//     puts("prefix table (target 'F'):");
//     for (int i = 0; i <= R; i++) {
//         for (int j = 0; j <= C; j++)
//             printf("%2zu ", cumulativeSums[i * (C + 1) + j]);
//         putchar('\n');
//     }

//     /* FIX: compare the whole table (was sizeof a pointer = 8 bytes) */
//     if (memcmp(cumulativeSums, expectedFoxSums, sizeof expectedFoxSums) == 0)
//         puts("PASS: table matches expectedFoxSums");
//     else {
//         puts("FAIL: table mismatch");
//         fail = 1;
//     }

//     fail |= verifyAll(&game, game.foxCumulativeSumsM, FOX);
//     fail |= verifyAll(&game, game.rabbitCumulativeSumsM, RABBIT);

//     printQuery(&game, FOX, 0, 0, 4, 4);
//     printQuery(&game, FOX, 1, 0, 1, 4);
//     printQuery(&game, FOX, 1, 3, 4, 4);
//     printQuery(&game, FOX, 0, 0, 1, 4);
//     printQuery(&game, FOX, 0, 0, 1, 3);
//     printQuery(&game, RABBIT, 0, 0, 4, 4);

//     return fail;
// }