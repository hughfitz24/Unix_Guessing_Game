/*  
    C Program to act as TCP server in UNIX IPC system facilitating quiz game.
    Contains the main function for the server functionality. 
    The main function opens a socket for the server, opens a for loop to loop
    iteratively over client connections. CTRL + C will close the server socket and
    exit. 
    Uses ACKs to ensure synchronisation with client.
    Written by Hugh Fitzpatrick, 22341351, hugh.fitzpatrick2@ucdconnect.ie
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>  
#include <signal.h>
#include <errno.h> // To allow access to errno
// For socket functionality
#include <sys/socket.h> 
#include <arpa/inet.h>
#include <netdb.h>
#include <time.h>
// User written libraries
#include "server.h"
#include "inet_validate.h"
#include "QuizDB.h"
#include "readwrite.h"

// Global flag variable for catching SIGINT (CTRL + C) being entered. Voltatile data type to prevent compiler optimisation 
volatile sig_atomic_t sigint_received = 0; 

void sigint_handler(int sig) {
    sigint_received = 1; // Set the flag
}

int main(int argc, char** argv){

    if (signal(SIGINT, sigint_handler) == SIG_ERR) {
        perror("Unable to register signal handler");
        return 1;
    }

    if (sigint_received != 0)
        exit(EXIT_FAILURE);

    // Checking the correct number of args provided
    if (argc != 3){
        perror("SERVER: Invalid number of arguments. Terminating...\n");
        exit(EXIT_FAILURE);
    }

    char* IpAddr = argv[1];
    int port = atoi(argv[2]); 

    // Arg validation - checking valid IP address and valid port. 
    if(is_valid_ip(IpAddr) == FALSE){
        perror("SERVER_IPADDR: Invalid IP Address provided. Terminating...\n");
        exit(EXIT_FAILURE);
    }
    if(is_valid_port(port) == FALSE){
        fprintf(stderr, "SERVER_PORT: Invalid port %d provided. Port is out of usable range of %d to %d. Terminating...\n", port, MINPORT, MAXPORT);
        exit(EXIT_FAILURE);
    }
    // Open socket for server of sockaddr_in type
    struct sockaddr_in server_addr;
    socklen_t server_addr_len = sizeof(struct sockaddr_in);
    memset(&server_addr, 0, server_addr_len);
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    // Error checking for socket creation
    if(server_sock < 0){
        perror("SERVER_SERVERSOCK: Unable to open server socket. Terminating...\n");
        exit(EXIT_FAILURE);
    }

    // Configure server address before binding socket
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(IpAddr);
    server_addr.sin_port = htons(port);
    
    // Bind socket to address created from input variables
    int rc = bind(server_sock, (struct sockaddr *)&server_addr, server_addr_len);
    if (rc < 0){
        perror("SERVER_BIND: Unable to bind socket to address. Terminating...\n");
        close_socket(server_sock);
        exit(EXIT_FAILURE);
    }

    // Enable server socket to listen for connections
    if(listen(server_sock, BACKLOG) == -1){
        // Switch case through potential errors
        switch (errno){
            case EACCES:
                perror("SERVER_LISTEN: Process does not have privilege to listen for connections. Terminating...\n");
                close_socket(server_sock);
                exit(EXIT_FAILURE);
                break;
            case EBADF:
            case ENOTSOCK:
            case EOPNOTSUPP:
            case EDESTADDRREQ:
                perror("SERVER_LISTEN: Socket is invalid. Terminating...\n");
                close_socket(server_sock);
                exit(EXIT_FAILURE);
            case EINVAL:
                perror("SERVER_LISTEN: Socket is already connected.");
                break;
        }
    }
    printf("<Listening on %s:%d>\n", IpAddr, port);
    printf("<CTRL + C to terminate>\n");


    // Loop to allow iterative service. When client disconnects, loop repeats and connects to next client. Loops
    // until CTRL + C is entered by user.
    while(!sigint_received){ 

        // Intialise client address
        struct sockaddr_storage client_addr;
        socklen_t client_addr_len = sizeof(struct sockaddr_storage);
        memset(&client_addr, 0, client_addr_len);
        // Accept connection through server socket for client socket
        int client_sock = accept(server_sock, (struct sockaddr *)&client_addr, &client_addr_len);
        if(client_sock == -1){
            perror("SERVER_ACCEPT: Unable to accept connection to client.\n");
            continue; // Go to next iteration of for loop (serve next client)
        }
        
        if (sigint_received == 1){
            break;
        }

        printf("<Client connected>\n");

        srand(time(NULL)); // Seed random number

        // ============== SEND START MSG ======================================

        char* intro = "\nWelcome to Unix Programming Quiz!\nThe quiz comprises five questions posed to you one after the other.\nYou have only one attempt to answer a question.\nYour final score will be sent to you after conclusion of the quiz.\nTo start the quiz, press Y and <enter>.\nTo quit the quiz, press q and <enter>.\n";
        int intro_send = write_socket(client_sock, intro, strlen(intro));
        if (intro_send == -1){ // Unable to send intro
            close_socket(client_sock);
            continue; // Serve next client 
        }

        // ============== GET Y/q from user ======================================

        char response;
        int quizStart = read_socket(client_sock, &response, 1); // Read response from client socket
        if (quizStart == -1){
            close_socket(client_sock); // Close socket in case of issue with reading socket
            continue; // Serve next client
        }
        else if (quizStart == 1){
            printf("Socket closed. Open for new connections...\n");
            continue; // Serve next client
        }
        if(response == 'q'){ // User has opted to not play the game
            char* goodbye = "Goodbye!"; 
            int sendGoodbye = write_socket(client_sock, goodbye, strlen(goodbye)); // Send goodbye message to client
            if (sendGoodbye == -1){ // Unable to write goodbye to client
                printf("Unable to write goodbye to client.\n");
                close_socket(client_sock); // Close socket
                continue; // Serve next client
            }
            close_socket(server_sock);
            continue; // Serve next client
        }
        if(response != 'q' && response != 'Y'){ // User has entered an invalid input
            printf("Invalid input. Sending goodbye and closing socket...\n");
            char* goodbye = "Goodbye!";
            int sendGoodbye = write_socket(client_sock, goodbye, strlen(goodbye));
            if (sendGoodbye == -1){
                printf("Unable to write goodbye to client.\n");
                close_socket(client_sock);
                continue; // Serve next client
            }
            close_socket(client_sock);
            continue; // Serve next client
        }
        // ============== Question Loop ======================================
       
        int q = 1; // Intialise q as 1 to represent questions sent to user
        int correct = 0; // Intitialise correct as 0 to represent correct answers

        while (q <= QUIZLEN && !sigint_received){ // Loops for number of questions specified in header file 
            int question = rand() % NUMQUESTIONS + 1; // Gets a new random question for each iteration
            // ============== SEND QUESTION (W) ======================================
            // --- Prequestion ACK being sent ---
            int pq_ack;
            if((pq_ack = send_ack(client_sock)) == -1){ // If unable to send ACK to client
                close_socket(client_sock); // Close socket
                break; // Exit q loop
            }

            // Write question to client
            char write_buf[BUFSIZE];
            memset(write_buf, 0, BUFSIZE); 
            strcpy(write_buf, QuizQ[question]); // Copy question from list to buffer
            int questionSent = write_socket(client_sock, write_buf, strlen(write_buf)); // Send via socket
            if (questionSent == -1 || sigint_received){ // If unable to write to client
                close_socket(client_sock); // Close socket
                break; // Exit q loop
            }
            // --- Waiting for question ACK---
            int q_ack;
            if((q_ack = wait_for_ack(client_sock)) == -1 || sigint_received == 1){ // If no ack received from client
                close_socket(client_sock);
                break; // Exit q loop
            }

            // ============== GET ANSWER (R)======================================

            // --- Preanswer ACK being sent --- 
            int pa_ack;
            if((pa_ack = send_ack(client_sock)) == -1){ // If unable to send ack to client
                close_socket(client_sock);
                break; // Exit q loop
            }
            char read_buf[BUFSIZE];
            memset(read_buf, 0, BUFSIZE);
            int answerRead = read_socket(client_sock, read_buf, BUFSIZE);
            if (answerRead == -1 || sigint_received){ // If unable to read socket
                close_socket(client_sock);
                break; // Exit q loop
            }
            else if (answerRead == 1){ // If socket was closed on client end
                close_socket(client_sock); // Ensure no wastage of resources in server
                break; // Exit q loop
            }
            // --- Waiting for answer ACK---
            int a_ack;
            if((a_ack = wait_for_ack(client_sock)) == -1 || sigint_received == 1){ // No ack received from client
                close_socket(client_sock);
                break; // Exit q loop
            }
            // ============== SEND FEEDBACK (W) ======================================
            // --- Prefeed ACK being sent---
            int pf_ack;
            if((pf_ack = send_ack(client_sock)) == -1){ // Unable to send ack
                close_socket(client_sock);
                break; // Exit q loop
            }
            char* answer_feedback = (char *)malloc(FEEDBACK_BUF_SIZE);
            if (answer_feedback == NULL) {
                perror("Failed to allocate memory for answer feedback");
                close_socket(client_sock);
                break; // Exit q loop
            }   

            if (strcasecmp(read_buf, QuizA[question]) == 0){ // If user input is the correct answer
                correct++; // Increment correct answer counter
                // Build answer feedback to indicate correct answer 
                sprintf(answer_feedback, "Correct! You have answered %d/%d questions correct so far...", correct, q);
            }

            else {
                // Build answer feedback to indicate incorrect answer 
                sprintf(answer_feedback, "Incorrect... You answered %s. Correct answer was %s. You have answered %d/%d questions correct so far.", read_buf, QuizA[question], correct, q);
            }

            int feedbackSent = write_socket(client_sock, answer_feedback, strlen(answer_feedback));
            if(feedbackSent == -1 || sigint_received){// If unable to write to socket
                close_socket(client_sock);
                break; // Exit loop
            }

            // --- Waiting for feedback ACK--- 
            int feed_ack;
            if((feed_ack = wait_for_ack(client_sock)) == -1 || sigint_received == 1){ // No ack sent by client
                close_socket(client_sock);
                break;
            }

            // ============== Wait for ACK of Q/A loop finishing on client side ======================================
            // --- Waiting for loop ACK---
            int loop_ack;
            if((loop_ack = wait_for_ack(client_sock)) == -1 || sigint_received == 1){ // If no ack received 
                close_socket(client_sock);
                break;
            }
            q++; // Increment question counter
        
        }
        // ============== End of Q loop ======================================

        // --- Sending pre-end ACK ---
        int pend_ack;
        if((pend_ack = send_ack(client_sock)) == -1){ // Unable to send preack
            printf("Unable to send pend ack.\n");
            continue; // serve next client
        }

        char* endMsg = (char *)malloc(BUFSIZE); // Dynamically allocate memory for the end message
        if (endMsg == NULL) {
            perror("Failed to allocate memory for answer feedback");
            close(client_sock);
            continue; // serve next client 
        }   
        sprintf(endMsg, "Your quiz score is %d/5. Goodbye!", correct);
        int endSent = write_socket(client_sock, endMsg, strlen(endMsg));
        if (endSent == -1){
            free(endMsg); // Free dynamically allocated memory
            close(client_sock);
            printf("Socket closed.\n");
            continue; // serve next client
        }
        free(endMsg); // Free dynamically allocated memory

        int end_ack;
        if((end_ack = wait_for_ack(client_sock)) == -1 || sigint_received == 1){ // No ack received 
            close_socket(client_sock);
            printf("Socket closed.\n");
            continue; // Serve next client
        }
        // Close socket
        close_socket(client_sock);
        // Serve next client
    }
    // CTRL + C entered by user. Close server socket and exit
    close_socket(server_sock);
    exit(EXIT_SUCCESS);
}
