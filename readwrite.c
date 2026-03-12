/*
    C program for read/write functionality to sockets. 
    Includes functions to read and write from sockets, as
    well as send ACKs on sockets. 
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <ctype.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <netdb.h>

#include "readwrite.h"

int read_socket(int socket, char* buffer, int size){
    ssize_t numRead = read(socket, buffer, size);
    if (numRead == -1) {
        if (errno != EINTR){
            fprintf(stderr, "READ: Unable to read bytes from socket.\n");
            return -1;
        }
    } else if (numRead == 0) {
        // Server closed the connection
        printf("READ: Closed connection.\n");
        return 1;
    } 
    return 0;
}

int write_socket(int socket, char* buffer, int size){
    // Send user input to the server
    ssize_t numWritten = write(socket, buffer, strlen(buffer));
    if (numWritten == -1 && errno != EINTR) {
        // Handle write error
        perror("WRITE_SOCKET: Error writing to socket. Terminating...\n");
        return -1;
    } else if (numWritten != strlen(buffer)) {
        // Handle partial write
        fprintf(stderr, "WRITE_SOCKET: Warning! Partial write of %ld bytes\n", numWritten);
        // You can choose to retry the write or handle it differently
    } 
    return 0;
}

void close_socket(int socket){
    if (close(socket) == -1) {
    perror("Error closing socket");
        // Handle the error appropriately, e.g., by logging a message
        // and performing any necessary cleanup
        exit(EXIT_FAILURE);
    } 
}

int wait_for_ack(int socket){
    char ack_buffer[ACKLEN];
    memset(ack_buffer, 0, ACKLEN);
    while(strstr(ack_buffer, "ACK") == NULL){
        int read = read_socket(socket, ack_buffer, sizeof(ack_buffer) - 1);
        if(read == 1){
            close_socket(socket);
            break;
        }
        else if(read == -1)
            return -1;
    }
    return 0;
}

int send_ack(int socket){
    usleep(10000);
    char ack[ACKLEN];
    strcpy(ack, "ACK");
    int ackSent = write_socket(socket, ack, ACKLEN);
    return ackSent;
}