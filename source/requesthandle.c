#include "requesthandle.h"

void waitf(const char* string) {
    printf(string);
    while (true) {
        hidScanInput();
        u32 kDown = hidKeysDown();
        if (kDown & KEY_A) {
            break;
        }
    }
}

bool isGET(char* response) {
    char str[] = "GET";
    size_t len = 3;
    for (int i = 0;i < len;i++) {
        if (str[i] != response[i]) {
            return false;
        }
    }
    return true;
    
}

char* getURI(char* response) {
    size_t urilen = 0;
    for (int i = 4;i < strlen(response);i++) {
        if (response[i] == ' ') break;
        urilen++;
    }
    char *uri = calloc(urilen+1, 1);
    strncpy(uri, response+4, urilen);
    uri[urilen] = '\0';
    return uri;
}

char* makeURI(char* response, FS_Archive sdmcArchive, bool *isDir) {
    char* urifinal, *uri = getURI(response);
    size_t urilen = strlen(uri);
    Handle file;
    Result result = FSUSER_OpenFile(&file, sdmcArchive, fsMakePath(PATH_ASCII, uri), FS_OPEN_READ, 0);
    printf("makeURI result: %lx, and tf %s\n", result, uri);
    if (!strcmp(uri, "/")) {
        urifinal = calloc(urilen+1, 1);
        strncpy(urifinal, uri, urilen+1);
        *isDir = true;
    } else if (result == 0 || result == 0xc8804478) {
        urifinal = calloc(urilen+1, 1);
        strncpy(urifinal, uri, urilen+1);
        FSFILE_Close(file);    
        *isDir = false;
    } else {
        urifinal = calloc(urilen+2, 1);
        strncpy(urifinal, uri, urilen+1);
        urifinal[urilen] = '/';
        urifinal[urilen+1] = '\0';
        *isDir = true;
    }

    free(uri);
    return urifinal;
}