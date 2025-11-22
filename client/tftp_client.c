#include "tftp.h"
#include "tftp_client.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <ctype.h>

int main(int argc, char *argv[])
{
    char command[256];
    tftp_client_t client;
    memset(&client, 0, sizeof(client)); // Initialize client structure
    if (argc == 2 && strcmp(argv[1], "--help") == 0)
    {
        printf(YELLOW "INFO: ./a.out(./client.out) <Ip address(127.0.0.1)>\n" RESET);
        return 0;
    }

    if (argc != 2)
    {
        printf(RED "ERROR: INVALID NO OF ARGUMENTS\n" RESET);
        printf(YELLOW "For help: ./a.out(./client.out) --help\n" RESET);
        return 0;
    }
    else
    {
        char buffer[25];
        strcpy(buffer, argv[1]);
        int len = strlen(buffer);
        buffer[len] = '\0';
        int i = 0, count = 0;

        tftp_packet packet;
        tftp_opcode op;
        memset(&packet, 0, sizeof(packet));

        while (buffer[i] != '\0')
        {
            if (buffer[i] == '.')
                count++;
            i++;
        }
        if (count != 3)
        {
            printf(RED "ERROR: INVALID IP ADDRESS\n" RESET);
            printf(YELLOW "INFO: An IPv4 address is a 32-bit number.\n    It is divided into 4 octets (each octet is 8 bits).\n    Each octet is written in decimal (0 to 255) and separated by dots (.).\n");
            return 0;
        }
        if (connect_to_server(&client, argv[1], PORT))
        {
            strcpy(client.server_ip, argv[1]);
            int c_size;
            c_size = sendto(client.sockfd, client.server_ip, strlen(client.server_ip) + 1, 0,
                            (struct sockaddr *)&(client.server_addr), sizeof(client.server_addr));

            if (c_size)
                printf("Ip address sent to server successsfully, please check\n");
            else
                printf("Error: Message sending failed\n");
            // Main loop for command-line interface
            strcpy(client.mode, "Octet"); // default mode
            while (1)
            {

                memset(&packet, 0, sizeof(packet));

                printf("TFTP>> \n");

                printf("Availble operation: \n  =>Put <filename>\n    =>Get <filename>\n      =>Mode\n        =>Exit\n");
                fgets(command, sizeof(command), stdin);

                // Remove newline character
                command[strcspn(command, "\n")] = 0;
                printf("command = %s\n", command);

                // Process the command
                process_command(&client, command, &packet);
            }
        }
    }

    return 0;
}

// Function to process commands
void process_command(tftp_client_t *client, char *command, tftp_packet *packet)
{
    int c_size;
    // char client_buff[256];

    if (strcmp(command, "Exit") == 0)
    {
        close(client->sockfd);
        printf(RED "\nDisconnected from server\n\n" RESET);
        exit(0);
    }
    else if (strncmp(command, "Put ", 4) == 0)
    {
        char *filename = &command[4];
        size_t len = strlen(filename);
        if (len > 0 && filename[len - 1] == '\n')
        {
            filename[len - 1] = '\0';
        }
        // strcpy(client_buff, command);
        int fp = open(filename, O_RDONLY);
        if (fp == -1)
        {
            perror(RED "ERROR" RESET);
        }
        else
        {
            packet->opcode = htons(WRQ);
            strncpy(packet->body.request.filename, &command[4], sizeof(packet->body.request.filename) - 1);
            packet->body.request.filename[sizeof(packet->body.request.filename) - 1] = '\0'; // safe null-termination
            // printf("client_buff = %s\n", client_buff);
            strncpy(packet->body.request.mode, client->mode, sizeof(packet->body.request.mode) - 1);
            packet->body.request.mode[sizeof(packet->body.request.mode) - 1] = '\0';

            c_size = sendto(client->sockfd, packet, sizeof(*packet), 0,
                            (struct sockaddr *)&(client->server_addr), sizeof(client->server_addr));

            if (c_size)
                printf(GREEN "Message sent to server successsfully, please check\n" RESET);
            else
                printf(RED "Error: Message sending failed\n" RESET);

            int n = recvfrom(client->sockfd, packet, 4, 0, (struct sockaddr *)&(client->server_addr), &(client->server_len));
            if (n)
            {
                uint16_t op = ntohs(packet->opcode);
                if (op == ACK)
                {
                    uint16_t ack_block = ntohs(packet->body.ack_packet.block_number);
                    printf("Ack received (block %d)\n", ack_block);
                    if (ack_block == 0) // Ready to send DATA block 1
                    {
                        printf("sending data...\n");
                        printf("mode: %s\n", client->mode);
                        if (strcmp(client->mode, "Octet") == 0)
                        {
                            send_file(client->sockfd, client->server_addr, client->server_len, filename);
                        }
                        if (strcmp(client->mode, "Netascii") == 0)
                        {
                            send_file_netascii(client->sockfd, client->server_addr, client->server_len, filename);
                        }
                    }
                    else
                    {
                        fprintf(stderr, "Unexpected ACK block %d (expected 0)\n", ack_block);
                    }
                }
            }
            else
            {
                perror("Receive failed or timeout occurred");
            }
        }
        close(fp);
    }
    else if (strncmp(command, "Get ", 4) == 0)
    {
        char *filename = &command[4];
        size_t len = strlen(filename);
        if (len > 0 && filename[len - 1] == '\n')
        {
            filename[len - 1] = '\0';
        }
        // strcpy(client_buff, command);
        int fp = open(filename, O_CREAT | O_WRONLY | O_TRUNC, 0644);
        if (fp == -1)
        {
            perror("ERROR");
        }
        else
        {
            packet->opcode = htons(RRQ);
            strncpy(packet->body.request.filename, &command[4], sizeof(packet->body.request.filename) - 1);
            packet->body.request.filename[sizeof(packet->body.request.filename) - 1] = '\0'; // safe null-termination
            // printf("client_buff = %s\n", client_buff);
            strncpy(packet->body.request.mode, client->mode, sizeof(packet->body.request.mode) - 1);
            packet->body.request.mode[sizeof(packet->body.request.mode) - 1] = '\0';

            c_size = sendto(client->sockfd, packet, sizeof(*packet), 0,
                            (struct sockaddr *)&(client->server_addr), sizeof(client->server_addr));

            if (c_size)
                printf(GREEN "Message sent to server successsfully, please check\n" RESET);
            else
                printf(RED "Error: Message sending failed\n" RESET);
            int n = recvfrom(client->sockfd, packet, 4, 0, (struct sockaddr *)&(client->server_addr), &(client->server_len));
            if (n)
            {
                uint16_t op = ntohs(packet->opcode);
                if (op == ACK)
                {
                    printf("Ack received\n");
                    if (ntohs(packet->body.ack_packet.block_number))
                    {
                        printf("receiving.......\n");
                        printf("mode: %s\n", client->mode);
                        if (strcmp(client->mode, "Octet") == 0)
                        {
                            receive_file(client->sockfd, client->server_addr, client->server_len, filename);
                        }
                        if (strcmp(client->mode, "Netascii") == 0)
                        {
                            receive_file_netascii(client->sockfd, client->server_addr, client->server_len, filename);
                        }
                    }
                    else
                    {
                        printf(RED "File is not present\n" RESET);
                    }
                }
            }
            else
            {
                perror("Receive failed or timeout occurred");
            }
        }
        close(fp);
    }

    else if (strncmp(command, "Mode", 4) == 0)
    {
        printf("1.Octet\n2.Netascii\n");
        char ch;
        scanf(" %c", &ch);
        char c;
        // Clear input buffer to avoid issues with next fgets
        while ((c = getchar()) != '\n' && (c = getchar()) != EOF)
            ;

        switch (ch)
        {
        case '1':
            printf("octet mode\n");
            strcpy(client->mode, "Octet");
            break;
        case '2':
            printf("Netascii Mode\n");
            strcpy(client->mode, "Netascii");
            break;
        default:
            printf("Invalid mode selected\n");
            break;
        }
    }

    else
    {
        printf(RED "Select valid option with filename(Put & get)\n" RESET);
    }
}

// This function is to initialize socket with given server IP, no packets sent to server in this function
int connect_to_server(tftp_client_t *client, char *ip, int port)
{
    // Create UDP socket
    if ((client->sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        printf("Error: Could not create socket\n");
        return 1;
    }

    client->server_addr.sin_family = AF_INET;
    client->server_addr.sin_port = htons(port);
    client->server_addr.sin_addr.s_addr = inet_addr(ip);
    client->server_len = sizeof(client->server_addr);
    // Set socket timeout option

    struct timeval timeout = {TIMEOUT_SEC, 0};
    setsockopt(client->sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    printf(GREEN "\nConnected to server\n\n" RESET);
    // Set up server address
    return 1;
}