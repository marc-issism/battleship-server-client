#ifndef _SERVER_TOOLS_H
#define _SERVER_TOOLS_H


struct sockaddr_in;

void ignore_sigpipe(void);

void print_fds(void);

void print_client_address(const struct sockaddr_in * sock_in);

#endif