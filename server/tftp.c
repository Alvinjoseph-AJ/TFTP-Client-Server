/* Common file for server & client */

#include "tftp.h"
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

void send_file(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, char *filename) {
    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        perror("open");
        return;
    }

    uint16_t block_number = 1;
    ssize_t bytes_read;
    tftp_packet packet, ack_packet;

    while (1) {
        // Read 512 bytes
        bytes_read = read(fd, packet.body.data_packet.data, 512);
        if (bytes_read < 0) {
            perror("read");
            close(fd);
            return;
        }

        // Prepare DATA packet
        packet.opcode = htons(DATA);
        packet.body.data_packet.block_number = htons(block_number);

        // Send DATA packet
        if(sendto(sockfd, &packet, bytes_read + 4, 0, (struct sockaddr *)&client_addr, client_len)<0)
        {
            perror("sendto");
            close(fd);
            return;
        }
        printf(GREEN "Sent block %d (%zd bytes)\n" RESET, block_number, bytes_read);
        fflush(stdout);
        // Wait for ACK
        ssize_t ack_len = recvfrom(sockfd, &ack_packet, sizeof(ack_packet), 0, NULL, NULL);
        if (ack_len < 0) {
            perror("recvfrom");
            close(fd);
            return;
        }

        uint16_t ack_opcode = ntohs(ack_packet.opcode);
        uint16_t ack_block  = ntohs(ack_packet.body.ack_packet.block_number);

        if (ack_opcode != ACK) {
            fprintf(stderr, "Invalid packet type (expected ACK)\n");
            close(fd);
            return;
        }

        if (ack_block == block_number) {
            block_number++;
        }
        else if (ack_block == block_number - 1) {
            // Duplicate ACK → resend same block
            fprintf(stderr, "Duplicate ACK %d, resending...\n", ack_block);
            sendto(sockfd, &packet, bytes_read + 4, 0, (struct sockaddr *)&client_addr, client_len);
            continue; // wait for next ACK
        }
        else {
            fprintf(stderr, "Unexpected ACK %d (expected %d)\n", ack_block, block_number);
            close(fd);
            return;
        }

        // End of file condition
        if (bytes_read < 512) break;
    }

    close(fd);
}


// Server: receive_file() — receives file sent by client
void receive_file(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, char *filename)
{
    int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0)
    {
        perror("open");
        return;
    }

    tftp_packet packet;
    ssize_t bytes_received;
    uint16_t expected_block = 1;

    while (1)
    {
        bytes_received = recvfrom(sockfd, &packet, sizeof(packet), 0,
                                  (struct sockaddr *)&client_addr, &client_len);
        if (bytes_received < 0)
        {
            perror("recvfrom");
            close(fd);
            return;
        }

        uint16_t opcode = ntohs(packet.opcode);

        if (opcode == DATA)
        {
            uint16_t block = ntohs(packet.body.data_packet.block_number);
            ssize_t data_len = bytes_received - 4; // 4 bytes header

            if (block == expected_block)
            {
                // Write data to file (can be zero bytes for empty file)
                if (write(fd, packet.body.data_packet.data, data_len) != data_len)
                {
                    perror("write");
                    close(fd);
                    return;
                }

                // Send ACK for this block
                tftp_packet ack_packet;
                ack_packet.opcode = htons(ACK);
                ack_packet.body.ack_packet.block_number = htons(block);

                if (sendto(sockfd, &ack_packet, 4, 0,
                           (struct sockaddr *)&client_addr, client_len) < 0)
                {
                    perror("sendto");
                    close(fd);
                    return;
                }

                expected_block++;

                // If last packet (data_len < 512), file transfer complete
                if (data_len < 512)
                {
                    printf(GREEN "File received successfully: %s\n" RESET, filename);
                    fflush(stdout);
                    break;
                }
                
            }
            else
            {
                // Duplicate block received; resend last ACK
                tftp_packet ack_packet;
                ack_packet.opcode = htons(ACK);
                ack_packet.body.ack_packet.block_number = htons(expected_block - 1);
                sendto(sockfd, &ack_packet, 4, 0,
                       (struct sockaddr *)&client_addr, client_len);
            }
        }
        else
        {
            fprintf(stderr, RED "Unexpected packet type: %d\n" RESET, opcode);
        }
    }

    close(fd);
}

void send_file_netascii(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, char *filename) {
    int fd = open(filename, O_RDONLY);
    if (fd < 0) {
        perror("open");
        return;
    }

    uint16_t block_number = 1;
    tftp_packet packet, ack_packet;
    ssize_t bytes_sent;
    char buffer[DATA_SIZE];
    ssize_t buf_index = 0;
    ssize_t buf_size = 0;

    // Helper function to flush buffer as a DATA packet
    void flush_buffer() {
        if (buf_size == 0) return;

        packet.opcode = htons(DATA);
        packet.body.data_packet.block_number = htons(block_number);
        memcpy(packet.body.data_packet.data, buffer, buf_size);
        ssize_t send_len = buf_size + 4;

        if (sendto(sockfd, &packet, send_len, 0, (struct sockaddr *)&client_addr, client_len) < 0) {
            perror("sendto");
            close(fd);
            exit(1);
        }
        printf("Sent block %d (%zd bytes)\n", block_number, buf_size);

        ssize_t ack_len = recvfrom(sockfd, &ack_packet, sizeof(ack_packet), 0, NULL, NULL);
        if (ack_len < 0) {
            perror("recvfrom");
            close(fd);
            exit(1);
        }
        if (ntohs(ack_packet.opcode) != ACK || ntohs(ack_packet.body.ack_packet.block_number) != block_number) {
            fprintf(stderr, "Invalid ACK\n");
            close(fd);
            exit(1);
        }

        block_number++;
        buf_size = 0;
        buf_index = 0;
    }

    int c;
    while ((c = read(fd, buffer + buf_size, 1)) == 1) {
        unsigned char ch = buffer[buf_size];
        buf_size++;

        // Convert LF (0x0A) to CR LF (0x0D 0x0A)
        if (ch == '\n') {
            if (buf_size > DATA_SIZE - 2) {
                flush_buffer();
            }
            buffer[buf_size - 1] = '\r';   // Replace \n with \r temporarily
            buffer[buf_size++] = '\n';     // Add \n after \r
        }
        else if (ch == '\r') {
            if (buf_size > DATA_SIZE - 2) {
                flush_buffer();
            }
            buffer[buf_size++] = 0; // CR NUL
        }

        // Flush if buffer full
        if (buf_size >= DATA_SIZE) {
            flush_buffer();
        }
    }

    if (c < 0) {
        perror("read");
    }

    // Send remaining data
    flush_buffer();

    close(fd);
}

void receive_file_netascii(int sockfd, struct sockaddr_in client_addr, socklen_t client_len, char *filename) {
    int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        perror("open");
        return;
    }

    tftp_packet packet, ack_packet;
    uint16_t expected_block = 1;
    char prev_char = 0;

    while (1) {
        ssize_t recv_len = recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr *)&client_addr, &client_len);
        if (recv_len < 0) {
            perror("recvfrom");
            close(fd);
            return;
        }

        uint16_t opcode = ntohs(packet.opcode);
        if (opcode != DATA) {
            fprintf(stderr, "Expected DATA packet\n");
            close(fd);
            return;
        }

        uint16_t block = ntohs(packet.body.data_packet.block_number);
        ssize_t data_len = recv_len - 4;

        if (block == expected_block) {
            // Process netascii conversion while writing
            for (ssize_t i = 0; i < data_len; i++) {
                char ch = packet.body.data_packet.data[i];

                if (prev_char == '\r') {
                    if (ch == '\n') {
                        // CR LF -> LF
                        write(fd, "\n", 1);
                        prev_char = 0;
                    } else if (ch == 0) {
                        // CR NUL -> CR
                        write(fd, "\r", 1);
                        prev_char = 0;
                    } else {
                        // Just write previous CR and current char
                        write(fd, "\r", 1);
                        if (ch == '\r') {
                            prev_char = '\r';
                        } else {
                            write(fd, &ch, 1);
                            prev_char = 0;
                        }
                    }
                } else {
                    if (ch == '\r') {
                        prev_char = '\r';
                    } else {
                        write(fd, &ch, 1);
                    }
                }
            }
            // If last char was CR and no next char, write it now
            if (prev_char == '\r') {
                write(fd, "\r", 1);
                prev_char = 0;
            }

            // Send ACK
            ack_packet.opcode = htons(ACK);
            ack_packet.body.ack_packet.block_number = htons(block);

            if (sendto(sockfd, &ack_packet, 4, 0, (struct sockaddr *)&client_addr, client_len) < 0) {
                perror("sendto");
                close(fd);
                return;
            }

            expected_block++;

            if (data_len < DATA_SIZE) // last packet
                break;
        } else {
            // Duplicate block; resend last ACK
            ack_packet.opcode = htons(ACK);
            ack_packet.body.ack_packet.block_number = htons(expected_block - 1);
            sendto(sockfd, &ack_packet, 4, 0, (struct sockaddr *)&client_addr, client_len);
        }
    }

    close(fd);
}
