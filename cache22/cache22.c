#include "cache22.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <signal.h>
#include <sys/wait.h>

bool scontinuation = false;
bool childcontinuation;

void zero(int8* buf , int16 size){
    int16 i;
    for(i = 0; i < size; i++){
        buf[i] = 0;
    }
}

/* childloop: read one command line from client, split into cmd, folder, args
   - uses safe read handling
   - uses strtok_r for simpler parsing
*/
void childloop(Client *cli){
    char buf[256];
    ssize_t n_read;
    char cmd[256] = {0}, folder[256] = {0}, args[256] = {0};
    char *saveptr = NULL;
    char *token, *rest;

    /* read and check return value */
    n_read = read(cli->s, buf, sizeof(buf) - 1);
    if (n_read < 0) {
        /* read error */
        perror("read");
        return;
    } else if (n_read == 0) {
        /* connection closed by peer */
        dprintf(cli->s, "Connection closed by peer\n");
        return;
    }

    /* null terminate */
    buf[n_read] = '\0';

    /* parse tokens separated by spaces/newlines/cr/ */
    token = strtok_r(buf, " \t\r\n", &saveptr);
    if (token) {
        strncpy(cmd, token, sizeof(cmd)-1);
        cmd[sizeof(cmd)-1] = '\0';
    } else {
        /* no token: nothing to do */
        dprintf(cli->s, "Empty command\n");
        return;
    }

    token = strtok_r(NULL, " \t\r\n", &saveptr);
    if (token) {
        strncpy(folder, token, sizeof(folder)-1);
        folder[sizeof(folder)-1] = '\0';
    }

    /* remaining part (args) -- saveptr points to rest after last token,
       but strtok_r replaced the delimiter by '\0', so we need to compute
       the pointer to the remainder manually. */
    if (saveptr && *saveptr) {
        /* skip leading spaces (if any) */
        rest = saveptr;
        while (*rest == ' ' || *rest == '\t')
            rest++;
        if (*rest) {
            strncpy(args, rest, sizeof(args)-1);
            args[sizeof(args)-1] = '\0';
            /* strip trailing newline/carriage return */
            char *p = args;
            while (*p) {
                if (*p == '\r' || *p == '\n') { *p = '\0'; break; }
                p++;
            }
        }
    }

    /* respond back to client (dprintf uses client fd) */
    dprintf(cli->s, "cmd:\t%s\n", cmd);
    dprintf(cli->s, "folder:\t%s\n", folder);
    dprintf(cli->s, "args:\t%s\n", args);

    return;
}

/* mainloop: accept a single connection and handle it (forks a child) */
void mainloop(int listen_fd){
    struct sockaddr_in cli_addr;
    int s2;
    socklen_t len;
    Client* client;
    char *ip;
    int16 port;
    pid_t pid;

    /* accept loop (retry on EINTR) */
    while (1) {
        len = sizeof(cli_addr);
        s2 = accept(listen_fd, (struct sockaddr *)&cli_addr, &len);
        if (s2 < 0) {
            if (errno == EINTR)
                continue;  /* interrupted by signal; retry */
            perror("accept failed");
            return;     /* return to top-level to decide what to do */
        }

        /* got a client */
        port = (int16)ntohs(cli_addr.sin_port); /* use ntohs to convert */
        ip = inet_ntoa(cli_addr.sin_addr);

        printf("Connection from %s:%d\n", ip, port);

        client = (Client *)malloc(sizeof(struct s_client));
        if (!client) {
            perror("malloc");
            close(s2);
            continue;
        }
        zero((int8 *)client, sizeof(struct s_client));
        client->s = s2;
        client->port = port;
        strncpy(client->ip, ip, sizeof(client->ip) - 1);
        client->ip[sizeof(client->ip)-1] = '\0';

        pid = fork();
        if (pid < 0) {
            perror("fork");
            close(s2);
            free(client);
            continue;
        }

        if (pid > 0) {
            /* parent: close client fd (child handles it), free memory and continue */
            close(s2);
            free(client);

            /* optionally reap children to avoid zombies (non-blocking) */
            while (waitpid(-1, NULL, WNOHANG) > 0) { }
            return;  /* return to caller (main's loop will call mainloop again) */
        } else {
            /* child process: close listening fd, handle client */
            close(listen_fd); /* child doesn't need listening socket */
            dprintf(s2, "100 connected to cache22 server\n");
            childcontinuation = true;

            while (childcontinuation) {
                childloop(client);
                /* in this simple server we read one command each iteration.
                   you may break here if you want to handle a single command per connection */
            }

            close(s2);
            free(client);
            _exit(0); /* exit child */
        }
    }
}

int initserver(int16 port){
    struct sockaddr_in sock;
    int s;
    int reuse = 1;

    sock.sin_family = AF_INET;
    sock.sin_port = htons(port);
    sock.sin_addr.s_addr = inet_addr(HOST);

    s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) {
        perror("socket");
        return -1;
    }

    /* allow quick reuse of the address */
    if (setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        perror("setsockopt SO_REUSEADDR");
        close(s);
        return -1;
    }

    if (bind(s, (struct sockaddr*)&sock, sizeof(sock)) < 0) {
        perror("bind");
        close(s);
        return -1;
    }

    if (listen(s, 20) < 0) {
        perror("listen");
        close(s);
        return -1;
    }

    printf("Server Listening on %s:%d\n", HOST, port);
    return s;
}

int main(int argc, char *argv[]) {
    char *sport;
    int16 port;
    int s;

    if (argc < 2) {
        sport = PORT;
    } else {
        sport = argv[1];
    }

    port = (int16)atoi(sport);
    s = initserver(port);
    if (s < 0) {
        fprintf(stderr, "Failed to init server\n");
        return 1;
    }

    scontinuation = true;
    while (scontinuation) {
        /* mainloop handles one accept -> fork cycle; returning to main loop
           gives you a place to break/start/cleanup or check signals */
        mainloop(s);
    }

    printf("shutting down\n");
    close(s);
    return 0;
}
