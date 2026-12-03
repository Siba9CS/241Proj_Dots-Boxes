#ifndef NETGAME_H
#define NETGAME_H

#include <stdbool.h>
#include "game.h"

int netgame_run(Game *game, int fd, bool i_am_host);

#endif
