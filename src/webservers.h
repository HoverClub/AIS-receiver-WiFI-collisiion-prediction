#ifndef WEBSERVERS_H
  #define WEBSERVERS_H

#include <stdint.h>

void webServersStart();
void webServersStop();

void WSsend(const char* sentence);
void UDPsend(const char* sentence);
void TCPsend(const char * message);
 
#endif
