#ifndef _SERVER_H
#define _SERVER_H
#define MAX_BACKLOG 2
#define MAX_EVENTS 4000

struct sockaddr_in;
struct ship;

int set_nonblocking(int sfd);

int bind_until_port_found(int sfd, struct sockaddr_in * sock_in, int port);

int handle_connection(int efd, int sfd);

struct ship * handle_ready_read(struct ship * head, int cfd, char * buffer);

int server_run(int argc, char * argv[]);

#endif