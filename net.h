#ifndef NET_H
#define NET_H

int  net_listen(int port);
int  net_connect(const char *ip, int port);
int  net_send_move(int fd, int r1, int c1, int r2, int c2);
int  net_recv_move(int fd, int *r1, int *c1, int *r2, int *c2);
void net_close(int fd);

#endif
