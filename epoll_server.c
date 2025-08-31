/// SOCKETS
#include <sys/socket.h>
#include <signal.h>
#include <unistd.h>
#include <netinet/in.h>

/// STD 
#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include <errno.h>

/// POLLING
#include <sys/epoll.h>
#include <fcntl.h>

/// APP
#include "server.h"
#include "server_tools.h"
#include "board.h"
#include "announce.h"

/*

*/

int set_nonblocking(int sfd) {
  int flags = fcntl(sfd, F_GETFL, 0);
  if (fcntl(sfd, F_SETFL, flags | O_NONBLOCK) == -1) {
    fprintf(stderr, "Error with setting fd to non-blocking: %d.\n", errno);
    return -1;
  }
  return 0;
}


int bind_until_port_found(int sfd, struct sockaddr_in * sock_in, int port) {
  while (bind(sfd, (struct sockaddr *) sock_in, sizeof(struct sockaddr_in)) == -1 && errno == 13) {
    fprintf(stderr, "Port %d in use ", port);
    port++;
    if (port > 65535) {
      fprintf(stderr, "\nCould not find available port\n");
      return -1;
    }
    fprintf(stderr, "trying port %d.\n", port);
    sock_in->sin_port = htons(port);
  }
  return htons(sock_in->sin_port);
}


int handle_connection(int efd, int sfd) {

  /*
  ACCEPT NEW CONNECTION
  */
  struct sockaddr_in sock_in;
  socklen_t client_size = sizeof(sock_in);
  int cfd;
  if ((cfd = accept(sfd, (struct sockaddr *) &sock_in, &client_size)) == -1) {
    if (errno == EAGAIN || errno == EWOULDBLOCK) {
      fprintf(stderr, "Processed all incoming connections.\n");
    }
    else {
      fprintf(stderr, "Erorr in accepting connection: %d.\n", errno);
      return -1;
    }
  }

  if (set_nonblocking(cfd) == -1) return -1;

  /*
  ADD NEW CONNECTION TO EVENTS
  */
  struct epoll_event event;
  event.events = EPOLLIN;
  event.data.fd = cfd;
  if ((epoll_ctl(efd, EPOLL_CTL_ADD, cfd, &event)) == -1) {
    fprintf(stderr, "Error in adding cfd to efd: %d.\n", errno);
    close(cfd);
    return -1;
  }

  fprintf(stderr, "New client connected: ");
  print_client_address(&sock_in);
  fprintf(stderr, ".\n");

  return cfd;
}


struct ship * handle_ready_read(struct ship * head, int cfd, char * buffer) {

  size_t i = 0;
  ssize_t count = 1;
  int total = 0;
  fprintf(stderr, "FD %d, ready to read.\n", cfd);
  // while ((count = read(cfd, buffer, sizeof(buffer))) > 0) {
  //   write(STDOUT_FILENO, buffer, count);
  // }

  /*
  READ INPUT INTO BUFFER
  */
  while(i < MAX_PACKET_SIZE) {

    //fprintf(stderr, "%d\n", total);
    if (total > 100) {
      return disconnect(head, cfd);
    }

    count = read(cfd, &buffer[i], 1);
    if (count == 1) {
      total++;
    }

    if (count == 0) {
      /// Client closed connection
      fprintf(stderr, "Client with fd %d disconnected.\n", cfd);
      return disconnect(head, cfd);
    }

    if (count == -1) {
      if (errno != EAGAIN) {
        fprintf(stderr, "Error in reading from client: %d.\n", errno);
        return disconnect(head, cfd);
      }
    }

    if (buffer[i+1] == '\n' || (buffer[i] == '\r' && buffer[i+1] == '\n')) {
      return head;
    }

    i++;

  }

  return head;
}


int handle_announce(struct ship * head, int cfd, char * out) {

  //size_t count;
  
  char type[7];
  bzero(type, 7);
  sscanf(out, "%s", type);
  fprintf(stderr, "Announce type: %s\n", type);

  if (strcmp(type, "JOIN") == 0) {
    fprintf(stderr, "Handle announce: JOIN\n");
    /*
    WRITE WELCOME
    BROADCAST JOIN
    */
    send_message(cfd, "WELCOME\n");
    broadcast(head, out);
  }

  else if (strcmp(type, "HIT") == 0 || strcmp(type, "MISS") == 0) {
    fprintf(stderr, "hit or miss\n");
  }

  else {
    send_message(cfd, out);
  }

  
  return 0;

}


int server_run(int argc, char * argv[]) {

  if (argc != 2) {
    fprintf(stderr, "Must have 1 argument (port), got %d instead.\n", argc-1);
    return -1;
  }

  /// SOCKET
  int port; // PORT MUST BE > 1024
  sscanf(argv[1], "%d", &port); // Convert string input to int
  if (port > 65535) {
    fprintf(stderr, "Port %d is too large. Use port > 1024 but <= 65535.\n", port);
    return -1;
  }
  fprintf(stderr, "Got port: %d\n", port);
  ignore_sigpipe();  

  int sfd = socket(AF_INET, SOCK_STREAM, 0);
  // Set non-blocking
  if (set_nonblocking(sfd) == -1) return -1;
  struct sockaddr_in sock_in;
  memset(&sock_in, 0, sizeof(struct sockaddr_in)); // zero out sock_in's memory
  sock_in.sin_family = AF_INET;
  sock_in.sin_port = htons(port); // ex. 8100
  sock_in.sin_addr.s_addr = htonl(INADDR_ANY); 
  // binary of IP address (INADDR_ANY means any incoming IP address)
  // htonl (32-bit) reversed as ntohl
  // htons (16-bit) reversed as ntohs
  

  /*
  BIND
  */
  if ((port = bind_until_port_found(sfd, &sock_in, port)) == -1) {
    return -1;
  }


  /*
  LISTEN
  */
  if (listen(sfd, MAX_BACKLOG) == -1) {
    fprintf(stderr, "Listening on port has failed.\n");
    return -1;
  }
  fprintf(stderr, "Sever running. Listening on port %d.\n", port);

  
  /*
  EPOLL SETUP
  */
  int efd; // Prepare epoll fd
  if ((efd = epoll_create1(0)) == -1) {
    fprintf(stderr, "Could not create epoll instance: %d\n", errno);
    return -1;
  }
  struct epoll_event event; // Prepare epoll_event
  event.events = EPOLLIN | EPOLLET | EPOLLOUT;
  event.data.fd = sfd;
  
  // add server event
  if ((epoll_ctl(efd, EPOLL_CTL_ADD, sfd, &event)) == -1) {
    fprintf(stderr, "Error in adding server fd to epoll: %d\n", errno);
    return -1;
  }
 

  /*
  EVENT LOOP
  */
  struct epoll_event events[MAX_EVENTS];
  int n_events = 0;
  char buffer[MAX_PACKET_SIZE];
  char out[MAX_PACKET_SIZE];
  struct ship * ships = NULL;
  
  fprintf(stderr, "Event loop running.\n");
  while(true) {
    // (epoll fd, events array for fds, max events, no timeout)
    if ((n_events = epoll_wait(efd, events, MAX_EVENTS, -1)) == -1) {
      fprintf(stderr, "Epoll wait failed: %d\n", errno);
      return -1;
    }
    for (int i = 0; i < n_events; i++) {
      if (events[i].data.fd == sfd) {
        handle_connection(efd, sfd);
      }
      else {
        bzero(buffer, MAX_PACKET_SIZE);
        bzero(out, MAX_PACKET_SIZE);
        ships = handle_ready_read(ships, events[i].data.fd, buffer);
      
        fprintf(stderr, "\nbuffer: %s\n", buffer);
        ships = issue_command(ships, buffer, events[i].data.fd, out);
        handle_announce(ships, events[i].data.fd, out);
        print_ships(ships);
      }
    }
    //print_fds();
  }  

  ships = free_ships(ships);
  

}