#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "net.h"

int main(int argc, char **argv)
{
    int fd, r1, c1, r2, c2, rc;

    if (argc >= 3 && strcmp(argv[1], "host") == 0) {
        printf("Waiting for a client on port %s...\n", argv[2]);
        fd = net_listen(atoi(argv[2]));
        if (fd < 0) { printf("listen failed\n"); return 1; }
        printf("Client connected.\n");
        net_send_move(fd, 0, 0, 0, 1);
        printf("Sent: MOVE 0 0 0 1\n");
        rc = net_recv_move(fd, &r1, &c1, &r2, &c2);
        printf("Received (rc=%d): %d %d %d %d\n", rc, r1, c1, r2, c2);
        rc = net_recv_move(fd, &r1, &c1, &r2, &c2);
        printf("After client closes, rc=%d (0 means disconnected)\n", rc);
        net_close(fd);
    } else if (argc >= 4 && strcmp(argv[1], "join") == 0) {
        fd = net_connect(argv[2], atoi(argv[3]));
        if (fd < 0) { printf("connect failed\n"); return 1; }
        printf("Connected.\n");
        rc = net_recv_move(fd, &r1, &c1, &r2, &c2);
        printf("Received (rc=%d): %d %d %d %d\n", rc, r1, c1, r2, c2);
        net_send_move(fd, 1, 0, 1, 1);
        printf("Sent: MOVE 1 0 1 1\n");
        net_close(fd);
    } else {
        printf("usage: nettest host PORT | nettest join IP PORT\n");
        return 1;
    }
    return 0;
}
