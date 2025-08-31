#ifndef _BOARD_H
#define _BOARD_H

#define HORIZONTAL '-'
#define VERTICAL '|'

struct ship;

struct command;

bool name_exists(struct ship * head, char * name);

struct ship * add_ship(struct ship * head, char * name, int cfd, char orientation, int centerx, int centery);

struct ship * find_ship(struct ship * head, int cfd);

struct ship * delete_ship(struct ship * head, int cfd);

void print_ships(struct ship * head);

struct ship * free_ships(struct ship * head);

struct ship * issue_command(struct ship * ship, char * input, int cfd, char * out_message);

struct command {
  char action[4];
  char name[20];
  int x;
  int y;
  char orientation;
};

typedef struct ship {
  char name[20];
  int cfd;
  char orientation; 
  int cells[5]; // value of 1 if damaged
  int centerx; // center of ship
  int centery;
  struct ship * next;

  /*
  EXAMPLE
  orientation = 0
  cells = {1, 2, 3, 4, 5}
  anchor = 3
  anchor (a, x) if orientation = 0, (x, a) if vertical
  (3, 1), (3, 2), (3, 3)
  X X X X X X X X X
  X X X X X X X X X
  X X X X X X X X X
  X 0 0 0 0 0 X X X
  X X X X X X X X X
  X X X X X X X X X
  X X X X X X X X X
  X X X X X X X X X
  X X X X X X X X X
  0 1 2 3 4 5 6 7 8

  */
} ship;


#endif