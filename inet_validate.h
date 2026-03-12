// Minimum and maximum port values for personal use
#define MINPORT 1024 
#define MAXPORT 65535
// Boolean data type
typedef enum{FALSE, TRUE} Bool;

// Function definitions
Bool is_valid_ip(char* addr);
Bool is_valid_port(int port);