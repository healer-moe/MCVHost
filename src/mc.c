#include <mc.h>
#include <errno.h>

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
