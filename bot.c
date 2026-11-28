#include <stdlib.h>
#include "bot.h"

#define MAX_LINES ((BOX_ROWS + 1) * BOX_COLS + BOX_ROWS * (BOX_COLS + 1))
#define ENDGAME_LINES 12
#define BOT_PLAYER 1

typedef struct {
    int horiz;
    int r, c;
} Line;

static int sides(const Board *b, int r, int c)
{
    return b->hLine[r][c] + b->hLine[r + 1][c] +
           b->vLine[r][c] + b->vLine[r][c + 1];
}

static int list_free_lines(const Board *b, Line out[])
{
    int n = 0, r, c;

    for (r = 0; r <= BOX_ROWS; r++)
        for (c = 0; c < BOX_COLS; c++)
            if (!b->hLine[r][c]) {
                out[n].horiz = 1;
                out[n].r = r;
                out[n].c = c;
                n++;
            }

    for (r = 0; r < BOX_ROWS; r++)
        for (c = 0; c <= BOX_COLS; c++)
            if (!b->vLine[r][c]) {
                out[n].horiz = 0;
                out[n].r = r;
                out[n].c = c;
                n++;
            }

    return n;
}

static int adjacent_boxes(Line l, int br[2], int bc[2])
{
    int n = 0;

    if (l.horiz) {
        if (l.r > 0)        { br[n] = l.r - 1; bc[n] = l.c; n++; }
        if (l.r < BOX_ROWS) { br[n] = l.r;     bc[n] = l.c; n++; }
    } else {
        if (l.c > 0)        { br[n] = l.r; bc[n] = l.c - 1; n++; }
        if (l.c < BOX_COLS) { br[n] = l.r; bc[n] = l.c;     n++; }
    }
    return n;
}

static int count_adjacent_with(const Board *b, Line l, int k)
{
    int br[2], bc[2], n, i, count = 0;

    n = adjacent_boxes(l, br, bc);
    for (i = 0; i < n; i++)
        if (sides(b, br[i], bc[i]) == k)
            count++;
    return count;
}

static int apply_line(Board *b, Line l)
{
    if (l.horiz)
        return make_move(b, l.r, l.c, l.r, l.c + 1, 0);
    return make_move(b, l.r, l.c, l.r + 1, l.c, 0);
}

static int take_box(Board *t, int r, int c)
{
    Line l;

    if (!t->hLine[r][c])          { l.horiz = 1; l.r = r;     l.c = c; }
    else if (!t->hLine[r + 1][c]) { l.horiz = 1; l.r = r + 1; l.c = c; }
    else if (!t->vLine[r][c])     { l.horiz = 0; l.r = r;     l.c = c; }
    else                          { l.horiz = 0; l.r = r;     l.c = c + 1; }

    return apply_line(t, l);
}

static int sacrifice_cost(const Board *b, Line l)
{
    Board t = *b;
    int total = 0, found, r, c;

    apply_line(&t, l);

    do {
        found = 0;
        for (r = 0; r < BOX_ROWS; r++)
            for (c = 0; c < BOX_COLS; c++)
                if (t.owner[r][c] == ' ' && sides(&t, r, c) == 3) {
                    total += take_box(&t, r, c);
                    found = 1;
                }
    } while (found);

    return total;
}

static void to_dots(Line l, int *r1, int *c1, int *r2, int *c2)
{
    *r1 = l.r;
    *c1 = l.c;
    *r2 = l.horiz ? l.r : l.r + 1;
    *c2 = l.horiz ? l.c + 1 : l.c;
}

static int play(Board *b, Line l, int player)
{
    if (l.horiz)
        return make_move(b, l.r, l.c, l.r, l.c + 1, player);
    return make_move(b, l.r, l.c, l.r + 1, l.c, player);
}

static int search(const Board *b, int player, int alpha, int beta)
{
    Line lines[MAX_LINES];
    int n, i, got, val, best = -1000;

    if (board_is_full(b))
        return 0;

    n = list_free_lines(b, lines);

    for (i = 0; i < n; i++) {
        Board t = *b;
        got = play(&t, lines[i], player);

        if (got > 0)
            val = got + search(&t, player, alpha - got, beta - got);
        else
            val = -search(&t, 1 - player, -beta, -alpha);

        if (val > best)
            best = val;
        if (best > alpha)
            alpha = best;
        if (alpha >= beta)
            break;
    }
    return best;
}

static Line endgame_pick(const Board *b, const Line lines[], int n)
{
    int i, got, val, best = -1000;
    Line pick = lines[0];

    for (i = 0; i < n; i++) {
        Board t = *b;
        got = play(&t, lines[i], BOT_PLAYER);

        if (got > 0)
            val = got + search(&t, BOT_PLAYER, -1000, 1000);
        else
            val = -search(&t, 1 - BOT_PLAYER, -1000, 1000);

        if (val > best) {
            best = val;
            pick = lines[i];
        }
    }
    return pick;
}

int bot_choose_move(const Board *b, int *r1, int *c1, int *r2, int *c2)
{
    Line free_lines[MAX_LINES], safe[MAX_LINES], pick;
    int n, i, nsafe = 0;
    int best, score, bestCost, cost;

    n = list_free_lines(b, free_lines);
    if (n == 0)
        return 0;

    if (n <= ENDGAME_LINES) {
        pick = endgame_pick(b, free_lines, n);
        to_dots(pick, r1, c1, r2, c2);
        return 1;
    }

    best = 0;
    pick = free_lines[0];
    for (i = 0; i < n; i++) {
        score = count_adjacent_with(b, free_lines[i], 3);
        if (score > best) {
            best = score;
            pick = free_lines[i];
        }
    }
    if (best > 0) {
        to_dots(pick, r1, c1, r2, c2);
        return 1;
    }

    for (i = 0; i < n; i++)
        if (count_adjacent_with(b, free_lines[i], 2) == 0)
            safe[nsafe++] = free_lines[i];

    if (nsafe > 0) {
        pick = safe[rand() % nsafe];
        to_dots(pick, r1, c1, r2, c2);
        return 1;
    }

    bestCost = 1000;
    pick = free_lines[0];
    for (i = 0; i < n; i++) {
        cost = sacrifice_cost(b, free_lines[i]);
        if (cost < bestCost) {
            bestCost = cost;
            pick = free_lines[i];
        }
    }
    to_dots(pick, r1, c1, r2, c2);
    return 1;
}
