#ifndef MC_H
#define MC_H
#include <stdint.h>

int varint(char* buffer, int32_t* value);
int getHandshakeServer(char* buffer, char** server);

#endif
