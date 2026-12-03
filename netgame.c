#include <pthread.h>
#include <stdio.h>
#include <stdbool.h>
#include <sys/socket.h>
#include "net.h"
#include "netgame.h"

/* ---------- Adapters to the Sprint 1 game ---------- */

static void show_board(Game *g)
{
    board_print(&g->board);
    game_print_scores(g);
}

/* Read "r1 c1 r2 c2" from the keyboard. Returns 0 on success, -1 on EOF. */
static int read_local_move(int *r1, int *c1, int *r2, int *c2)
{
    printf("Your move (r1 c1 r2 c2): ");
    fflush(stdout);
    if (scanf("%d %d %d %d", r1, c1, r2, c2) != 4)
        return -1;
    return 0;
}

/* Apply a move for `player` (0 = host/A, 1 = joiner/B).
   Returns 0 if valid, -1 if invalid. *boxes = boxes completed by this move. */
static int apply_move(Game *g, int player, int r1, int c1, int r2, int c2, int *boxes)
{
    int before = g->board.boxesTaken;

    g->currentPlayer = player;
    if (make_move(&g->board, r1, c1, r2, c2, player) < 0) {
        *boxes = 0;
        return -1;
    }
    *boxes = g->board.boxesTaken - before;
    return 0;
}

/* ---------- Threads ---------- */

typedef struct {
    pthread_mutex_t lock;
    pthread_cond_t  cond;
    int  r1, c1, r2, c2;   /* pending opponent move */
    bool has_move;         /* a move is waiting for the main thread */
    bool dead;             /* disconnected, error, or shutting down */
} Shared;

typedef struct {
    int     fd;
    Shared *sh;
} RxArgs;

static void *receiver_thread(void *arg)
{
    RxArgs *a = arg;
    Shared *sh = a->sh;

    for (;;) {
        int r1, c1, r2, c2;
        int rc = net_recv_move(a->fd, &r1, &c1, &r2, &c2);  /* blocks, no lock held */

        pthread_mutex_lock(&sh->lock);
        if (rc != 1) {                      /* 0 = disconnected, -1 = error */
            sh->dead = true;
            pthread_cond_broadcast(&sh->cond);
            pthread_mutex_unlock(&sh->lock);
            return NULL;
        }
        sh->r1 = r1; sh->c1 = c1; sh->r2 = r2; sh->c2 = c2;
        sh->has_move = true;
        pthread_cond_broadcast(&sh->cond);

        /* wait until the main thread has taken this move */
        while (sh->has_move && !sh->dead)
            pthread_cond_wait(&sh->cond, &sh->lock);
        if (sh->dead) {
            pthread_mutex_unlock(&sh->lock);
            return NULL;
        }
        pthread_mutex_unlock(&sh->lock);
    }
}

/* ---------- Game loop ---------- */

int netgame_run(Game *game, int fd, bool i_am_host)
{
    Shared sh;
    RxArgs args;
    pthread_t rx;
    int me  = i_am_host ? 0 : 1;    /* host is player A, joiner is player B */
    int opp = 1 - me;
    bool my_turn = i_am_host;       /* host moves first */
    int result = 0;

    sh.has_move = false;
    sh.dead = false;
    pthread_mutex_init(&sh.lock, NULL);
    pthread_cond_init(&sh.cond, NULL);

    args.fd = fd;
    args.sh = &sh;
    if (pthread_create(&rx, NULL, receiver_thread, &args) != 0) {
        printf("Could not start the receiver thread.\n");
        net_close(fd);
        pthread_mutex_destroy(&sh.lock);
        pthread_cond_destroy(&sh.cond);
        return -1;
    }

    while (!game_is_over(game)) {
        int r1, c1, r2, c2, boxes;

        show_board(game);

        if (my_turn) {
            for (;;) {
                if (read_local_move(&r1, &c1, &r2, &c2) != 0) {
                    result = -1;            /* input closed */
                    goto done;
                }
                if (apply_move(game, me, r1, c1, r2, c2, &boxes) == 0)
                    break;
                printf("Invalid move, try again.\n");
            }
            if (net_send_move(fd, r1, c1, r2, c2) != 0) {
                printf("Connection lost.\n");
                result = -1;
                goto done;
            }
            if (boxes == 0)
                my_turn = false;            /* completing a box = go again */
        } else {
            printf("Waiting for opponent...\n");

            pthread_mutex_lock(&sh.lock);
            while (!sh.has_move && !sh.dead)
                pthread_cond_wait(&sh.cond, &sh.lock);

            if (sh.dead) {
                pthread_mutex_unlock(&sh.lock);
                printf("Opponent disconnected.\n");
                result = -1;
                goto done;
            }
            r1 = sh.r1; c1 = sh.c1; r2 = sh.r2; c2 = sh.c2;
            sh.has_move = false;
            pthread_cond_broadcast(&sh.cond);   /* let the receiver read the next line */
            pthread_mutex_unlock(&sh.lock);

            if (apply_move(game, opp, r1, c1, r2, c2, &boxes) != 0) {
                printf("Opponent sent an invalid move.\n");
                result = -1;
                goto done;
            }
            printf("Opponent played: %d %d %d %d\n", r1, c1, r2, c2);
            if (boxes == 0)
                my_turn = true;
        }
    }

    show_board(game);
    game_print_winner(game);

done:
    /* wake the receiver if it is blocked in read(), then join it */
    shutdown(fd, SHUT_RDWR);
    pthread_mutex_lock(&sh.lock);
    sh.dead = true;
    pthread_cond_broadcast(&sh.cond);
    pthread_mutex_unlock(&sh.lock);
    pthread_join(rx, NULL);

    net_close(fd);
    pthread_mutex_destroy(&sh.lock);
    pthread_cond_destroy(&sh.cond);
    return result;
}
