#define ACKLEN 4 // Length of ACK frames
#define QUIZLEN 5 // Num of questions in quiz

// Function defintion
int read_socket(int socket, char* buffer, int size);
int write_socket(int socket, char* buffer,int size);
int wait_for_ack(int socket);
int send_ack(int socket);
void close_socket(int socket);

