
#ifndef CACHE22
#define CACHE22

#define _GNU_SOURCE
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <assert.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <stddef.h>
#include <stdarg.h>
#pragma GCC diagnostic ignored "-Wunused-result"
#pragma GCC diagnostic push
//anything between 0 65535
#define PORT "2004"
#define HOST  "127.0.0.1"
typedef unsigned int int32;
typedef unsigned short int  int16;
typedef unsigned char int8;

struct s_client {
    int s;
    // 212.212.212.212\0
    char ip[16];
    int16 port;
};

typedef struct s_client Client;
void zero(int8*,int16);
void mainloop(int);
void childloop(Client*);
int initserver(int16);

int main(int , char**);


#endif