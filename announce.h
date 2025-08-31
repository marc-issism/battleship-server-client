#ifndef _ANNOUNCE_H
#define _ANNOUNCE_H
#define MAX_PACKET_SIZE 1000

struct ship;

int send_message(int cfd, char * out);

int broadcast(struct ship * head, char * out);

struct ship * disconnect(struct ship * head, int cfd);


#endif