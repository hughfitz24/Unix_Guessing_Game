/*  
    C Program to act as TCP client in UNIX IPC system facilitating quiz game.
    Contains the main function for the client functionality. 
    The main function opens a socket for the client, connects to server based
    on args and reads and writes to server.
    Uses ACKs to ensure synchronisation with server.
    EXACT synchronisation used of question to answer to response to question 
    pattern uesd. If designing real TCP server this would limit the functionality,
    however as the assignment was very exact I made sure the client/server interaction
    was restricted to this pattern.
    Written by Hugh Fitzpatrick, 22341351, hugh.fitzpatrick2@ucdconnect.ie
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

#include "client.h"
#include "inet_validate.h"
#include "readwrite.h"

// Function to flush input buffer after use of scanf function. Void return type
void flush_input_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        continue; // Loop while there are characters in the input buffer that are not the return carriage
    }
}

volatile sig_atomic_t sigint_received = 0; 

int main(int argc, char** argv){
    // Check arguments 
    if (argc != 3){
        perror("CLIENT: Invalid number of arguments. Terminating....\n");
        exit(EXIT_FAILURE);
    }

    char* IpAddr = argv[1];
    int port = atoi(argv[2]); 

    // IP address and port validation
    if(is_valid_ip(IpAddr) == FALSE){
        fprintf(stderr,"CLIENT_IPADDR: Invalid IP Address %s provided. Terminating...\n", IpAddr);
        exit(EXIT_FAILURE);
    }   

    if(is_valid_port(port) == FALSE){
        fprintf(stderr, "CLIENT_PORT: Invalid port %d provided. Port is out of usable range of %d to %d. Terminating...\n", port, MINPORT, MAXPORT);
        exit(EXIT_FAILURE);
    }
    // Open a socket for the client 
    int client_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (client_sock == -1){ // If unable to open socket
        perror("CLIENT_CLIENTSOCKET: Unable to open client socket. Terminating...\n");
        exit(EXIT_FAILURE); // Exit execution 
    } 

    // Create struct for the server that the client will connect to

    struct sockaddr_in server_addr; 
    socklen_t server_addr_len = sizeof(struct sockaddr_in);
    memset(&server_addr, 0, server_addr_len);

    // Configure server
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(IpAddr);
    server_addr.sin_port = htons(port);

    // Connect to server with address and port given as args
    int rc = connect(client_sock,(struct sockaddr *)&server_addr, server_addr_len);
    if (rc == -1){ // If unable to connect
        fprintf(stderr, "CLIENT_CONNECT: Unable to connect to server. Error number = %d. Terminating...\n", errno);
        exit(EXIT_FAILURE);
    }
    printf("CLIENT_CONNECT: Connected: %s:%d\n", IpAddr, port); // Connected to server at address and port

// ============== GET START PROMPT ======================================

    char* intro_read = malloc(BUFSIZE); // Dynamically allocate memory
    memset(intro_read, 0, BUFSIZE);
    int intro = read_socket(client_sock, intro_read, BUFSIZE); // Get intro string from socket
    if(intro == -1){ // If the intro string is not read
        close_socket(client_sock); // Close socket
        exit(EXIT_FAILURE);
    } else if (intro == 1){ // If socket is closed by server
        exit(EXIT_SUCCESS);
    }
    printf("%s\n", intro_read); // Print intro
    free(intro_read); // Free dynamically allocated memory

// ============== SEND START RESPONSE ======================================
    char startQuiz;
    printf("Enter Y/q to start quiz: "); 
    scanf(" %c", &startQuiz); // Read character to start quiz 
    int quizBegin = write_socket(client_sock, &startQuiz, 1); // Write the char to socket
    if(quizBegin == -1){
        close_socket(client_sock);
        exit(EXIT_FAILURE);
    }

    flush_input_buffer(); // clear input buffer after using scanf

    for(int i = 0; i < QUIZLEN; i++) { // Loop for number of questions in the quiz 
    // ============== GET QUESTION ======================================
        // --- Waiting for prequestion ACK---
        int pq_ack;
        if((pq_ack = wait_for_ack(client_sock)) == -1){ // If no pre question ack sent
            close_socket(client_sock);
            exit(EXIT_FAILURE);
        } 
        char* read_buf = malloc(BUFSIZE);
        memset(read_buf, 0, BUFSIZE);
        int question = read_socket(client_sock, read_buf, BUFSIZE);
        if(question == -1){
            close_socket(client_sock);
            exit(EXIT_FAILURE);
        } else if (question == 1){
            break;
        }
        printf("%s\n", read_buf);
        free(read_buf); // Get memory 
        // --- Question ACK being sent---
        int q_ack;
        if((q_ack = send_ack(client_sock)) == -1){ // If unable to send ack
            close_socket(client_sock); 
            exit(EXIT_FAILURE);
         }
    // ============== SEND ANSWER ======================================
        // --- Waiting for preanswer ACK---
        int pa_ack;
        if((pa_ack = wait_for_ack(client_sock)) == -1){
            continue;
        }

        char* write_buf = malloc(BUFSIZE);
        printf("Enter your answer to the question: ");
        if (fgets(write_buf, BUFSIZE, stdin) == NULL) {
            printf("Unable to get user input.\n");
            close_socket(client_sock);
            exit(EXIT_FAILURE);
        }

        // Remove the newline character from the buffer, if present
        char *newline = strchr(write_buf, '\n');
        if (newline != NULL) {
            *newline = '\0';
        }
        int answer = write_socket(client_sock, write_buf, strlen(write_buf) + 1); // Write answer to socket
        if (answer == -1){ // Unable to write answer
            close_socket(client_sock);
            exit(EXIT_FAILURE);
        }
        // --- Answer ACK being sent---
        int a_ack;
        if((a_ack = send_ack(client_sock)) == -1){
            close_socket(client_sock);
            exit(EXIT_FAILURE);
         } 
         free(write_buf); // Free dynamicallly allocated answer      

        // ============== GET CORRECT ANSWER ======================================
        // --- Waiting for prefeed ACK---
        int pf_ack;
        if((pf_ack = wait_for_ack(client_sock)) == -1){
            continue;
        }
        char* read_response = malloc(BUFSIZE);
        memset(read_response, 0, BUFSIZE);
        int answer_response = read_socket(client_sock, read_response, BUFSIZE);
        if(answer_response == -1){
            close_socket(client_sock);
            exit(EXIT_FAILURE);
        } else if (answer_response == 1){
            break;
        }
        printf("%s\n", read_response);
        free(read_response);

        // --- Feedback ACK being sent---
        int feed_ack;
        if((feed_ack = send_ack(client_sock)) == -1){
            close_socket(client_sock);
            exit(EXIT_FAILURE);
         }

        // ============== SEND Q/A Loop ACK ======================================
        // --- Loop ACK being sent---
        int loop_ack;
        if((loop_ack = send_ack(client_sock)) == -1){
            close_socket(client_sock);
            exit(EXIT_FAILURE);
         }
        // printf("---Loop ACK sent.---\n");
    }
// ============== GET GOODBYE ======================================
    // --- Waiting for pre-end ACK---
    int pend_ack;
    if((pend_ack = wait_for_ack(client_sock)) == -1){
        close_socket(client_sock);
        exit(EXIT_FAILURE);
    }

    // Get goodbye msg
    char* goodbye = malloc(BUFSIZE);
    if (goodbye == NULL) {
        perror("Failed to allocate memory for goodbye message");
        close_socket(client_sock);
        exit(EXIT_FAILURE);
    }
    memset(goodbye, 0, BUFSIZE);
    int goodbyeRead = read_socket(client_sock, goodbye, BUFSIZE);
    if(goodbyeRead == -1){
        close_socket(client_sock);
        exit(EXIT_FAILURE);
    } else if (goodbyeRead == 1) {
        printf("Server closed the connection.\n");
        free(goodbye);
        close_socket(client_sock);
        exit(EXIT_SUCCESS);
    }
    printf("%s\n",goodbye);
    free(goodbye);

    // Send ack of end message to server
    int end_ack;
    if((end_ack = send_ack(client_sock)) == -1){ // Unable to send ack
        close_socket(client_sock);
        exit(EXIT_FAILURE);
    } else if (end_ack == 1) { // Socket closed by server
        printf("Failed to send end ACK.\n");
        close_socket(client_sock); // Close the socket before exiting
        exit(EXIT_SUCCESS);
    }
    close_socket(client_sock); // Close socket
    exit(EXIT_SUCCESS);
}