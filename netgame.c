#include <pthread.h>
#include <stdio.h>
#include <stdbool.h>
#include <sys/socket.h>
#include "net.h"
#include "netgame.h"

typedef struct {
    pthread_mutex_t lock;
    pthread_cond_t  cond;
    int  r1, c1, r2, c2;   
    bool has_move;        
    bool dead;            
} Shared;

typedef struct { int fd; Shared *sh; } RxArgs;

static void *receiver_thread(void *arg)
{
    RxArgs *a = arg;
    Shared *sh = a->sh;

    for (;;) {
        int r1, c1, r2, c2;
        int rc = net_recv_move(a->fd, &r1, &c1, &r2, &c2);  

        pthread_mutex_lock(&sh->lock);
        if (rc != 1) {                       
            sh->dead = true;
            pthread_cond_broadcast(&sh->cond);
            pthread_mutex_unlock(&sh->lock);
            return NULL;
        }
        sh->r1 = r1; sh->c1 = c1; sh->r2 = r2; sh->c2 = c2;
        sh->has_move = true;
        pthread_cond_broadcast(&sh->cond);

        while (sh->has_move && !sh->dead)
            pthread_cond_wait(&sh->cond, &sh->lock);
        pthread_mutex_unlock(&sh->lock);
    }
}


int netgame_run(int fd, bool i_am_host /*, Game *g */)
{
    Shared sh = { .has_move = false, .dead = false };
    pthread_mutex_init(&sh.lock, NULL);
    pthread_cond_init(&sh.cond, NULL);

    RxArgs args = { fd, &sh };
    pthread_t rx;
    pthread_create(&rx, NULL, receiver_thread, &args);

    bool my_turn = i_am_host;    
    int result = 0;

    while (/* !game_over(g) */ 1) {
        if (my_turn) {
            int r1, c1, r2, c2;
          
            int boxes = 0; 

            if (net_send_move(fd, r1, c1, r2, c2) != 0) {
                printf("Connection lost.\n");
                result = -1;
                break;
            }
            if (boxes == 0) my_turn = false;    
        } else {
            printf("Waiting for opponent...\n");
            pthread_mutex_lock(&sh.lock);
            while (!sh.has_move && !sh.dead)
                pthread_cond_wait(&sh.cond, &sh.lock);

            if (sh.dead) {
                pthread_mutex_unlock(&sh.lock);
                printf("Opponent disconnected.\n");
                result = -1;
                break;
            }
            int r1 = sh.r1, c1 = sh.c1, r2 = sh.r2, c2 = sh.c2;
            sh.has_move = false;
            pthread_cond_broadcast(&sh.cond);     
            pthread_mutex_unlock(&sh.lock);

            int boxes = 0; 
            if (boxes == 0) my_turn = true;
        }
    }

   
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
