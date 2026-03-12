#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "inet_validate.h"

Bool is_valid_ip(char* Ipaddr){
    char* addr = malloc(strlen(Ipaddr) + 1);
    strcpy(addr, Ipaddr);
    char* octet;
    int numOctets = 0;
    if (addr == NULL)
        return FALSE;
    octet = strtok(addr, ".");
    if (octet == NULL){
        printf("ISVALIDIP: No octets found in string.\n");
        return FALSE;
    }
    while (octet != NULL){
        for(int i = 0; i < strlen(octet); i++){
            if(!isdigit(octet[i])){
                printf("ISVALIDIP: Invalid digit found at index %d.\n", i);
                return FALSE;
            }
        }
        int numOct = atoi(octet);
        if(numOct >= 0 && numOct <= 255){
            numOctets++;
        }
        else {
            printf("ISVALIDIP: Octet %d is out of valid IP range.\n", numOct);
            return FALSE;
        }
        octet = strtok(NULL, ".");
    }

    if (numOctets != 4){
        printf("ISVALIDIP: %d octets in input string is invalid.\n", numOctets);
        return FALSE;
    }
    return TRUE;
}

Bool is_valid_port(int port){
    if(port < MINPORT || port > MAXPORT){
        printf("ISVALIDPORT: Port provided is out of range.\n");
        return FALSE;
    }
    return TRUE;
}