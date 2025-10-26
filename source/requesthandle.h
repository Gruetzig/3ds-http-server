#include <3ds.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>

void waitf(const char *string);
bool isGET(char* response);
char* makeURI(char* response, FS_Archive sdmcArchive, bool *isDir);