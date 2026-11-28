
#include <stdio.h>
#include "game.h"

int main(void)
{
    Game game;
    int mode;

    printf("Welcome to Dots and Boxes!\n");
    printf("1. Two Players\n");
    printf("2. Play Against Bot\n");
    printf("Choose a mode: ");

    if (scanf("%d", &mode) != 1 || (mode != 1 && mode != 2)) {
        printf("Invalid choice!\n");
        return 1;
    }

    game_init(&game, mode == 2);

    game_run(&game);

    return 0;
}
