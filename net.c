#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include "net.h"

#define LINE_MAX_LEN 64

static int write_all(int fd, const char *buf, size_t len)
{
    size_t sent = 0;
    ssize_t n;

    while (sent < len) {
        n = write(fd, buf + sent, len - sent);
        if (n <= 0)
            return -1;
        sent += (size_t)n;
    }
    return 0;
}

int net_listen(int port)
{
    struct addrinfo hints, *res;
    char service[16];
    int listener, client, yes = 1;

    signal(SIGPIPE, SIG_IGN);

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    snprintf(service, sizeof(service), "%d", port);
    if (getaddrinfo(NULL, service, &hints, &res) != 0)
        return -1;

    listener = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (listener < 0) {
        freeaddrinfo(res);
        return -1;
    }

    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    if (bind(listener, res->ai_addr, res->ai_addrlen) < 0 ||
        listen(listener, 1) < 0) {
        close(listener);
        freeaddrinfo(res);
        return -1;
    }
    freeaddrinfo(res);

    client = accept(listener, NULL, NULL);
    close(listener);
    return client;
}

int net_connect(const char *ip, int port)
{
    struct addrinfo hints, *res;
    char service[16];
    int fd;

    signal(SIGPIPE, SIG_IGN);

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    snprintf(service, sizeof(service), "%d", port);
    if (getaddrinfo(ip, service, &hints, &res) != 0)
        return -1;

    fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (fd < 0) {
        freeaddrinfo(res);
        return -1;
    }

    if (connect(fd, res->ai_addr, res->ai_addrlen) < 0) {
        close(fd);
        freeaddrinfo(res);
        return -1;
    }
    freeaddrinfo(res);
    return fd;
}

int net_send_move(int fd, int r1, int c1, int r2, int c2)
{
    char line[LINE_MAX_LEN];
    int len;

    len = snprintf(line, sizeof(line), "MOVE %d %d %d %d\n", r1, c1, r2, c2);
    return write_all(fd, line, (size_t)len);
}

int net_recv_move(int fd, int *r1, int *c1, int *r2, int *c2)
{
    char line[LINE_MAX_LEN];
    char ch;
    int pos = 0;
    ssize_t n;

    while (1) {
        n = read(fd, &ch, 1);
        if (n == 0)
            return 0;
        if (n < 0)
            return -1;
        if (ch == '\n')
            break;
        if (pos < LINE_MAX_LEN - 1)
            line[pos++] = ch;
    }
    line[pos] = '\0';

    if (sscanf(line, "MOVE %d %d %d %d", r1, c1, r2, c2) != 4)
        return -1;
    return 1;
}

void net_close(int fd)
{
    close(fd);
}
