#include <stdio.h>
#include "game.h"
#include "net.h"
#include "netgame.h"

#define NET_PORT 5000

static void host_game(Game *game)
{
    int fd;

    printf("Waiting for an opponent on port %d...\n", NET_PORT);
    fd = net_listen(NET_PORT);
    if (fd < 0) {
        printf("Could not host the game.\n");
        return;
    }
    printf("Opponent connected. You move first.\n");
    netgame_run(game, fd, true);
}

static void join_game(Game *game)
{
    char ip[64];
    int fd;

    printf("Host IP address: ");
    if (scanf("%63s", ip) != 1) {
        printf("Invalid address!\n");
        return;
    }
    fd = net_connect(ip, NET_PORT);
    if (fd < 0) {
        printf("Could not connect to %s.\n", ip);
        return;
    }
    printf("Connected. The host moves first.\n");
    netgame_run(game, fd, false);
}

int main(void)
{
    Game game;
    int mode;

    printf("Welcome to Dots and Boxes!\n");
    printf("1. Two Players\n");
    printf("2. Play Against Bot\n");
    printf("3. Host Network Game\n");
    printf("4. Join Network Game\n");
    printf("Choose a mode: ");

    if (scanf("%d", &mode) != 1 || mode < 1 || mode > 4) {
        printf("Invalid choice!\n");
        return 1;
    }

    game_init(&game, mode == 2);

    if (mode == 3)
        host_game(&game);
    else if (mode == 4)
        join_game(&game);
    else
        game_run(&game);

    return 0;
}
    int fd;

    printf("Host IP address: ");
    if (scanf("%63s", ip) != 1) {
        printf("Invalid address!\n");
        return;
    }
    fd = net_connect(ip, NET_PORT);
    if (fd < 0) {
        printf("Could not connect to %s.\n", ip);
        return;
    }
    printf("Connected. The host moves first.\n");
    netgame_run(game, fd, 0);
}

int main(void)
{
    Game game;
    int mode;

    printf("Welcome to Dots and Boxes!\n");
    printf("1. Two Players\n");
    printf("2. Play Against Bot\n");
    printf("3. Host Network Game\n");
    printf("4. Join Network Game\n");
    printf("Choose a mode: ");

    if (scanf("%d", &mode) != 1 || mode < 1 || mode > 4) {
        printf("Invalid choice!\n");
        return 1;
    }

    game_init(&game, mode == 2);

    if (mode == 3)
        host_game(&game);
    else if (mode == 4)
        join_game(&game);
    else
        game_run(&game);

    return 0;
}
