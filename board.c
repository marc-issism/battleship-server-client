#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "board.h"
#include "announce.h"




struct ship * find_ship(struct ship * head, int cfd) {
  while (head != NULL) {
    if (head->cfd == cfd) {
      return head;
    }
    head = head->next;
  }
  return NULL;
}


bool name_exists(struct ship * head, char * name) {

  while (head != NULL) {
    if (strcmp(head->name, name) == 0) {
      return true;
    }
    head = head->next;
  }
  return false;
}


struct ship * add_ship(struct ship * head, char * name, int cfd, char orientation, int centerx, int centery) {

  struct ship * ship = (struct ship *) malloc(sizeof(struct ship));
  strcpy(ship->name, name);
  ship->cfd = cfd;
  ship->orientation = orientation;
  ship->centerx = centerx;
  ship->centery = centery;
  for (int i = 0; i < 5; i++) ship->cells[i] = 0; // 0 0 0 0 0
  ship->next = NULL;
  //fprintf(stderr, "%d: %s [%d %d %d %d %d] %c %d\n", ship->cfd, ship->name, ship->cells[0],ship->cells[1],ship->cells[2],ship->cells[3],ship->cells[4],ship->orientation,ship->center);
  fprintf(stderr, "Added ship with fd %d.\n", cfd);

  if (head == NULL) {
    return ship;
  }
  else {
    ship->next = head;
    head = ship;
    return head;
  }

}


struct ship * delete_ship(struct ship * head, int cfd) {
  struct ship * i = NULL;
  struct ship * prev = NULL;
  i = head;

  if (head != NULL && head->next == NULL) {
    free(head);
    return NULL;
  }

  while (i != NULL) {
    if (i->cfd == cfd) {
      if (i->next == NULL) {
        /// DELETE AT END
        fprintf(stderr, "Deleting at end\n");
        prev->next = NULL;
        free(i);
        i = NULL;
        return head;
      }
      else if (i->next != NULL && i != head) {
        /// DELETE AT MIDDLE
        fprintf(stderr, "Deleting at middle\n");
        prev->next = i->next;
        free(i);
        i = NULL;
        return head;
      }
      else if (i->next != NULL && i == head) {
        /// DELETE AT HEAD
        fprintf(stderr, "Deleting at head\n");
        head = i->next;
        free(i);
        i = NULL;
        return head;
      }
    }
    prev = i;
    i = i->next;
  }
  return head;
}


void print_ships(struct ship * head) {
  
  if (head == NULL) {
    fprintf(stderr, "Ships is empty\n");
  }
  else {
    if (head != NULL) {
      fprintf(stderr, "%d: %s [%d %d %d %d %d] %c (center: %d %d)\n", head->cfd, head->name, head->cells[0],head->cells[1],head->cells[2],head->cells[3],head->cells[4],head->orientation,head->centerx,head->centery);
    }
  
    if (head->next != NULL) {
      print_ships(head->next);
    }
  }
}


struct ship * free_ships(struct ship * head) {
  struct ship * i = head;
  while (i != NULL) {

    struct ship * temp;
    temp = i;
    i = i->next;
    close(temp->cfd);
    free(temp);
    temp = NULL;

  }
  fprintf(stderr, "All ships freed.\n");
  return NULL;
}


bool is_destroyed(struct ship * ship) {
  for (int i=0; i < 5; i++) {
    if (ship->cells[i] == 0) {
      return false;
    }
  }
  return true;
}


struct ship * bomb(struct ship * head, int x, int y, int cfd, char * out) {

  struct ship * i = head;
  struct ship * attacker = find_ship(head, cfd);
  int damaged = 0;

  while (i != NULL) {
    bzero(out, MAX_PACKET_SIZE);
    if (i->orientation == HORIZONTAL && i->centery == y) {
      // (x, centery)
      int b = 0;
      for (int a = i->centerx-2; a <= i->centerx+2; a++) {
        if (a == x && i->cells[b] == 0) {
          i->cells[b] = 1;
          sprintf(out, "HIT %s %d %d %s\n", attacker->name, x, y, i->name);
          broadcast(head, out);
          damaged++;
        } 
        b++;
      }
    }
    else if (i-> orientation == VERTICAL && i->centerx == x){
      // (centerx, y)
      int b = 0;
      for (int a = i->centery-2; a <= i->centery+2; a++) {
        if (a == x && i->cells[b] == 0) {
          i->cells[b] = 1;
          sprintf(out, "HIT %s %d %d %s\n", attacker->name, x, y, i->name);
          broadcast(head, out);
          damaged++;
        } 
        b++;
      }
    }

    if (is_destroyed(i)) {
      disconnect(head, i->cfd);
    }
    
    i = i->next;
  }
  
  if (damaged == 0) {
    sprintf(out, "MISS %s %d %d\n", attacker->name, x, y);
    broadcast(head, out);
  }


  return head;
}



struct ship * issue_command(struct ship * head, char * input, int cfd, char * out_message) {

  if (strlen(input) > sizeof (struct command)) {
    strcpy(out_message, "INVALID\n");
    return head;
  }

  struct command command;
  command.action[0] = '\0';
  command.name[0] = '\0';
  command.x = -1;
  command.y = -1;
  command.orientation = '\0';

  sscanf(input, "%s", command.action);

  
  
  fprintf(stderr, "player issued command.\n");
  
  /*
  REGISTER SHIP
  */
 if ((strcmp(command.action, "REG") == 0)) {
      
    sscanf(input, "%s %20s %d %d %c", command.action, command.name, &command.x, &command.y, &command.orientation);
    fprintf(stderr, "Command: %s\nName: %s\nx: %d\ny: %d\nd: %c\n", command.action, command.name, command.x, command.y, command.orientation);

    if (!((command.orientation == VERTICAL && 0 <= command.y-2 && 8 >= command.y+2) || (command.orientation == HORIZONTAL && 0 <= command.x-2 && 8 >= command.x+2))) {
      strcpy(out_message, "INVALID\n");
      return head;
    }

    if (name_exists(head, command.name)) {
      strcpy(out_message, "TAKEN\n");
      return head;
    }
    
    if (find_ship(head, cfd) != NULL) {
      // TODO: one ship per person?
      strcpy(out_message, "INVALID\n");
      return head;
    }

    sprintf(out_message, "JOIN %s\n", command.name);
    head = add_ship(head, command.name, cfd, command.orientation, command.x, command.y);
    return head;
  }
  /*
  BOMB ANOTHER SHIP
  */
  else if (strcmp(command.action, "BOMB") == 0 && find_ship(head, cfd)) {

    int count = sscanf(input, "%s %d %d", command.action, &command.x, &command.y);
    fprintf(stderr, "Command: %s\nx: %d\ny: %d\n", command.action, command.x, command.y);
    fprintf(stderr, "%d\n", count);
    if (count != 3) {
      strcpy(out_message, "INVALID\n");
      return head;
    }
    fprintf(stderr, "player wants to bomb %d %d.\n", command.x, command.y);
    head = bomb(head, command.x, command.y, cfd, out_message);
    return head;
  }
  /*
  UNRECOGNIZED COMMAND
  */

  else {
    strcpy(out_message, "INVALID\n");
    return head;
  }


  return head;

}