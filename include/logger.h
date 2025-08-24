#ifndef LOGGER_H
#define LOGGER_H
#include <stdio.h>

#define LOG_SEV_TRACE 5
#define LOG_SEV_DEBUG 4
#define LOG_SEV_INFO  3
#define LOG_SEV_WARN  2
#define LOG_SEV_ERROR 1
#define LOG_SEV_FATAL 0

#define TRACE(...) {if (LOG_SEV >= LOG_SEV_TRACE){ fprintf(stderr,"trace: ");fprintf(stderr, __VA_ARGS__); fprintf(stderr,"\n"); }};
#define DEBUG(...) {if (LOG_SEV >= LOG_SEV_DEBUG){ fprintf(stderr,"debug: ");fprintf(stderr, __VA_ARGS__); fprintf(stderr,"\n"); }};
#define INFO(...)  {if (LOG_SEV >= LOG_SEV_INFO ){ fprintf(stderr,"info:  ");fprintf(stderr, __VA_ARGS__); fprintf(stderr,"\n"); }};
#define WARN(...)  {if (LOG_SEV >= LOG_SEV_WARN ){ fprintf(stderr,"warn:  ");fprintf(stderr, __VA_ARGS__); fprintf(stderr,"\n"); }};
#define ERROR(...) {if (LOG_SEV >= LOG_SEV_ERROR){ fprintf(stderr,"error: ");fprintf(stderr, __VA_ARGS__); fprintf(stderr,"\n"); }};
#define FATAL(...) {if (LOG_SEV >= LOG_SEV_FATAL){ fprintf(stderr,"fatal: ");fprintf(stderr, __VA_ARGS__); fprintf(stderr,"\n"); }};

extern int LOG_SEV;
#define IFTRACE if (LOG_SEV >= LOG_SEV_TRACE)
#define IFDEBUG if (LOG_SEV >= LOG_SEV_DEBUG)
#define IFINFO  if (LOG_SEV >= LOG_SEV_INFO )
#define IFWARN  if (LOG_SEV >= LOG_SEV_WARN )
#define IFERROR if (LOG_SEV >= LOG_SEV_ERROR)
#define IFFATAL if (LOG_SEV >= LOG_SEV_FATAL)

#endif
