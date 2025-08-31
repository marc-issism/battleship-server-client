#include <sys/wait.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <signal.h>
#include "server_tools.h"

void ignore_sigpipe(void) {
  struct sigaction action;
  action.sa_handler = SIG_IGN;
  sigaction(SIGPIPE, &action, NULL);
}


void print_fds(void) {
  int id = fork();
  if (id == 0) {
    char * args[] = {"ls", "-l", "/proc/self/fd", NULL};
    execvp(args[0], args);
  }
  else {
    wait(NULL);
  }
}


void print_client_address(const struct sockaddr_in * sock_in) {
  char dot_notation[INET_ADDRSTRLEN];
  inet_ntop(AF_INET, &sock_in->sin_addr, dot_notation, INET_ADDRSTRLEN);
  fprintf(stderr, "%s:%d", dot_notation, ntohs(sock_in->sin_port));
  // inet_pton converts from text -> binary
}
