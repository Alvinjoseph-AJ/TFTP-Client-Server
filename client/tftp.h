/* Common file for server & client */

#ifndef TFTP_H
#define TFTP_H

#include <stdint.h>
#include <arpa/inet.h>

#define RED        "\033[1;31m"
#define GREEN      "\033[1;32m"
#define YELLOW     "\033[1;33m"
#define BLUE       "\033[1;34m"
#define RESET      "\033[1;37m"

#define PORT 6969
#define BUFFER_SIZE 516  // 512 bytes data + 4 bytes header
#define TIMEOUT_SEC 5    // Timeout in seconds
#define DATA_SIZE 512    // <-- Added so both client & server use the same size

// TFTP OpCodes
typedef enum {
    RRQ = 1,  // Read Request
    WRQ = 2,  // Write Request
    DATA = 3, // Data Packet
    ACK = 4,  // Acknowledgment
    ERROR = 5 // Error Packet
} tftp_opcode;

// TFTP Packet Structure
typedef struct {
    uint16_t opcode; // Operation code (RRQ/WRQ/DATA/ACK/ERROR)
    union {
        struct {
            char filename[256];
            char mode[8];  // Typically "octet"
        } request;  // RRQ and WRQ

        struct {
            uint16_t block_number;
            char data[DATA_SIZE];
        } data_packet; // DATA

        struct {
            uint16_t block_number;
        } ack_packet; // ACK

        struct {
            uint16_t error_code;
            char error_msg[DATA_SIZE];
        } error_packet; // ERROR
    } body;
} tftp_packet;

// Function prototypes (shared by client & server)
void send_file(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, char *filename);
void receive_file(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, char *filename);
void send_file_netascii(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, char *filename);
void receive_file_netascii(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, char *filename);
#endif // TFTP_H
