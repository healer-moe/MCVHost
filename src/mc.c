#include <mc.h>
#include <logger.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int varint(char* buffer, int32_t* value){
	*value = 0;
	int position = 0;
	while(1){
		*value |= (buffer[position/7] & 0x7F) << position;
		if (!(buffer[position/7] & 0x80)) break;
		position+=7;
		if (position>=32) {
			errno=ERANGE;
			return -1;
		}
	}
	return position/7+1;
}

int getHandshakeServer(char* buffer, char** server){
	int temp;
	int32_t vtemp = 0;
	temp = varint(buffer, &vtemp);
	if (temp<0) return -1;
	TRACE("Message length: %d", vtemp);
	if (buffer[temp]!=0x00) return -2;
	TRACE("Handshake received");
	int cpos = temp+1;
	temp = varint(&buffer[cpos], &vtemp);
	if (temp<0) return -3;
	TRACE("Protocol version: %d", vtemp);
	cpos+=temp;
	temp = varint(&buffer[cpos], &vtemp);
	if (temp<0) return -4;
	TRACE("String length: %d", vtemp);
	cpos+=temp;
	*server = malloc(vtemp+1);
	(*server)[vtemp]=0;
	strncpy(*server, &buffer[cpos], vtemp);
	TRACE("Server: %s", *server);
	return 0;
}
