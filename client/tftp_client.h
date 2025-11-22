#ifndef TFTP_CLIENT_H
#define TFTP_CLIENT_H

#include <netinet/in.h>  
#include <arpa/inet.h>
#include "tftp.h"

typedef struct {
    int sockfd;
    struct sockaddr_in server_addr;
    socklen_t server_len;
    char server_ip[INET_ADDRSTRLEN];
    char mode[8];
} tftp_client_t;

// Function prototypes
int connect_to_server(tftp_client_t *client, char *ip, int port);
void process_command(tftp_client_t *client, char *command, tftp_packet *packet);
#endif