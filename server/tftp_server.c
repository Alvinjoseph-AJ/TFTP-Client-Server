#include "tftp.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

int main()
{
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    tftp_packet packet;

    printf("Server is waiting...\n");
    // Create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd == -1)
    {
        perror("socket");
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(6969);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("bind");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    // Set socket timeout option
    // TODO Use setsockopt() to set timeout option
    struct timeval timeout = {TIMEOUT_SEC, 0};
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    // Set up server address

    // Bind the socket

    printf("TFTP Server listening on port %d...\n", PORT);

    // Main loop to handle incoming requests
    char ser_buff[256];
    memset(ser_buff, 0, sizeof(ser_buff));
    int ip = recvfrom(sockfd, ser_buff, sizeof(ser_buff), 0, (struct sockaddr *)&client_addr, &client_len);
    if (ip < 0)
    {
        perror("Receive failed");
    }
    ser_buff[ip] = '\0';
    printf("Ip address is: %s\n", ser_buff);

    if (strcmp(inet_ntoa(server_addr.sin_addr), ser_buff) == 0)
    {
        printf(GREEN "Valid ip address\n" RESET);
    }
    else
    {
        printf(RED "ERROR: Invalid ip address\n" RESET);
        exit(0);
    }
    fflush(stdout);
    while (1)
    {
        memset(&packet, 0, sizeof(packet));
        int n = recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr *)&client_addr, &client_len);
        if (n < 0)
        {
            perror("Receive failed or timeout occurred");
            continue;
        }
        // ser_buff[n] = '\0'; // Null-terminate to safely print
        // printf("Received buffer: '%s'\n", ser_buff);
        //  char *operation = strtok(ser_buff, " ");
        //  char *filename = strtok(NULL, " ");

        uint16_t op = ntohs(packet.opcode);
        printf("%d\n", op);
        // printf("Received operation: '%s'\n", operation);
        if (op == WRQ)
        {
            printf("put operation\n");
            printf("filename = %s\n", packet.body.request.filename);

            // FIX: Copy filename into separate buffer
            char filename[256];
            strncpy(filename, packet.body.request.filename, sizeof(filename) - 1);
            filename[sizeof(filename) - 1] = '\0';
            printf("file = %s\n", filename);
            strncpy(packet.body.request.mode, "Octet", sizeof(packet.body.request.mode) - 1);
            packet.body.request.mode[sizeof(packet.body.request.mode) - 1] = '\0';
            int fd = open(filename, O_CREAT | O_WRONLY | O_TRUNC, 0644);
            if (fd == -1)
            {
                perror(RED "ERROR " RESET);
                printf(RED "data not stored\n" RESET);
                packet.opcode = htons(ACK);
                packet.body.ack_packet.block_number = htons(1);
                int c_size = sendto(sockfd, &packet, 4, 0,
                                    (struct sockaddr *)&client_addr, sizeof(client_addr));

                if (c_size)
                    printf(GREEN "Ack send, please check\n" RESET);
                else
                    printf(RED "Error: Message sending failed\n" RESET);
                fflush(stdout);
            }
            else
            {
                packet.opcode = htons(ACK);
                packet.body.ack_packet.block_number = htons(0);
                if (sendto(sockfd, &packet, 4, 0, (struct sockaddr *)&client_addr, client_len) >= 0)
                    printf(GREEN "Ack send, please check\n" RESET);
                else
                    printf(RED "Error: Message sending failed\n" RESET);
                fflush(stdout);
                printf("receiving data\n");
                printf("filename = %s\n", filename);
                printf("mode: %s\n", packet.body.request.mode);
                if (strcmp(packet.body.request.mode, "Octet") == 0)
                {
                    receive_file(sockfd, client_addr, client_len, filename); // pass safe copy
                }
                if (strcmp(packet.body.request.mode, "Netascii") == 0)
                {
                    receive_file_netascii(sockfd, client_addr, client_len, filename);
                }
            }
        }

        else if (op == RRQ)
        {
            printf("get operation\n");
            printf("Received filename: '%s'\n", packet.body.request.filename);
            char filename[256];
            strncpy(filename, packet.body.request.filename, sizeof(filename) - 1);
            filename[sizeof(filename) - 1] = '\0';
            strncpy(packet.body.request.mode, "Octet", sizeof(packet.body.request.mode) - 1);
            packet.body.request.mode[sizeof(packet.body.request.mode) - 1] = '\0';
            int fd = open(filename, O_RDONLY);
            if (fd == -1)
            {
                perror(RED "ERROR " RESET);
                printf(RED "data sending failed\n" RESET);
                packet.opcode = htons(ACK);
                packet.body.ack_packet.block_number = htons(0);
                int c_size = sendto(sockfd, &packet, 4, 0,
                                    (struct sockaddr *)&client_addr, sizeof(client_addr));

                if (c_size)
                    printf("Ack send, please check\n");
                else
                    printf(RED "Error: Message sending failed\n" RESET);
                fflush(stdout);
            }
            else
            {
                packet.opcode = htons(ACK);
                packet.body.ack_packet.block_number = htons(1);
                int c_size = sendto(sockfd, &packet, 4, 0,
                                    (struct sockaddr *)&client_addr, sizeof(client_addr));

                if (c_size)
                    printf(GREEN "Ack send, please check\n" RESET);
                else
                    printf(RED "Error: Message sending failed\n" RESET);
                printf("sending data\n");
                printf("filename = %s\n", filename);
                printf("mode: %s\n", packet.body.request.mode);
                if (strcmp(packet.body.request.mode, "Octet") == 0)
                {
                    send_file(sockfd, client_addr, client_len, filename); // pass safe copy
                }
                if (strcmp(packet.body.request.mode, "Netascii") == 0)
                {
                    send_file_netascii(sockfd, client_addr, client_len, filename);
                }
            }
        }

        // handle_client(sockfd, client_addr, client_len, &packet);
    }

    close(sockfd);
    return 0;
}
