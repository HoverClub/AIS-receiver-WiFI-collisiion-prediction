#ifndef WEBSERVERS_H
  #define WEBSERVERS_H

#include <stdint.h>

void webServers_setup();
void webServers_stop();

void WSsend(const char* sentence);
void UDPsend(const char* sentence);
void TCPsend(const char * message);
 
#endif
