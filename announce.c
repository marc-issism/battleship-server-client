#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>

#include "board.h"


int send_message(int cfd, char * out) {

  fprintf(stderr, "Sending to fd %d message: %s.\n", cfd, out);
  size_t len = strlen(out);
  size_t i = 0;
  size_t r = 0;

  while (len > 0) {
    
    r = write(cfd, out + i, 1); // write one byte at a time

    if (r == 0) {
      /// Client closed connection
      fprintf(stderr, "Client with fd %d disconnected.\n", cfd);
      close(cfd);
      return 0;
    }

    if (r == -1) {
      if (errno != EAGAIN) {
        fprintf(stderr, "Error in writing to client: %d.\n", errno);
        close(cfd);
        return -1;
      }
    }

    len--;
    i++;
  }

  return r;
}


int broadcast(struct ship * head, char * out) {

  fprintf(stderr, "Broadcasting message to all.\n");
  
  if (head == NULL) {
    fprintf(stderr, "Error in broadcast, ships null?.\n");
    return -1;
  }

  struct ship * i = head;
  while (i != NULL) {
    fprintf(stderr, "Broadcast to fd %d\n", i->cfd);
    send_message(i->cfd, out);
    i = i->next;
  }

  return 0;

}


struct ship * disconnect(struct ship * head, int cfd) {
  struct ship * ship = find_ship(head, cfd);

  fprintf(stderr, "Disconnecting ship with fd %d\n", cfd);

  if (ship == NULL) {
    close(cfd);
    return head;
  }

  close(cfd);
  char message[30];
  bzero(message, 30);

  sprintf(message, "GG %s\n", ship->name);
  head = delete_ship(head, cfd);
  broadcast(head, message);
  
  return head;
}


