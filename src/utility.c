#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char* buf2string(char* buffer, int len){
	const int cpl = 8;
	const int lc = len/cpl + 1;
	const int stringsize = (cpl*5+2+4)*lc+1;
	char* string = malloc(sizeof(char)*stringsize);
	memset(string, 0, stringsize);
	int ptr = 0;
	char hex[cpl*3+1];
	char str[cpl*2+1];
	int hexptr;
	int strptr;
	for (int i=0; i<lc; i++){
		memset(hex, 0, cpl*3+1);
		memset(str, 0, cpl*2+1);
		hexptr = strptr = 0;
		for (int j=0; j<cpl; j++){
			int bptr = i*cpl+j;
			if (bptr >= len) break;
			hexptr+=sprintf(&hex[hexptr], "%02hhx ", buffer[bptr]);
			if (buffer[bptr]>31 && buffer[bptr]<127)
				strptr+=sprintf(&str[strptr], "%c ", buffer[bptr]);
			else
				strptr+=sprintf(&str[strptr], "  ");
		}
		ptr+=sprintf(&string[ptr], "%03d: %s %s\n", i, hex, str);
	}
	return string;
}
