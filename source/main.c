#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <fcntl.h>
#include <unistd.h>
#include <malloc.h>

#include "texts.h"
#include "requesthandle.h"

FS_Archive sdmcArchive;

char * getParentDirectory(char* directory, size_t directory_size) {
    char* parent = malloc(directory_size);
    strcpy(parent, directory);
    int dirs = 0;
    for (int i = 0;i<directory_size;i++) {
        if (parent[i] == '/') {
            dirs++;
        }
    }
    if (dirs == 1) {
        return parent;
    }
    int dirs2 = 0;
    for (int i = 0;i<directory_size;i++) {
        if (parent[i] == '/') {
            if (dirs == dirs2 + 1) {
                dirs2 = i;
                break;
            }
            dirs2++;
            
        }
    }
    strncpy(parent, directory, dirs2);
    printf("parent %s", parent);
    return parent;
}

char * generatePage(char* directory) {
    size_t curpagesize = 0;
    char* page = malloc(curpagesize);
    //generate basic layout
    curpagesize += 66; //page start size
    page = realloc(page, curpagesize);
    strcpy(page, page_start);
    size_t curentrysize = 0;
    size_t indirsize = strlen(directory);
    Handle dir;
    FSUSER_OpenDirectory(&dir, sdmcArchive, fsMakePath(PATH_ASCII, directory));
    u32 entriesRead = 1;
    FS_DirectoryEntry entry;
    u8 buf[32];
    
    //add .. to go back
    char* parent = getParentDirectory(directory, indirsize);
    printf("Adding %s\n", parent);
    curentrysize = strlen((char*)parent);
    char entrybuf[23+curentrysize*2+indirsize];
    sprintf(entrybuf, page_entry, directory+1, parent, "..");
    curpagesize += 28+curentrysize*2+indirsize;
    page = realloc(page, curpagesize);
    strcat(page, entrybuf);
    free(parent);
    memset(buf, '\0', 32);
    while (entriesRead) {
        //read entry
        FSDIR_Read(dir, &entriesRead, 1, &entry);
        //break if no entry is read to prevent last being a duplicate
        if (entriesRead < 1) {
            break;
        } 
        //convert entry to utf8 aka the thing we work with
        utf16_to_utf8(buf, entry.name, 32);
        printf("Adding %s\n", buf);
        curentrysize = strlen((char*)buf);
        //copy current directory entry to buf and then to page
        char entrybuf[23+curentrysize*2+indirsize];
        sprintf(entrybuf, page_entry, directory+1, buf, buf);
        curpagesize += 28+curentrysize*2+indirsize;
        page = realloc(page, curpagesize);
        strcat(page, entrybuf);
        //memset to prevent leftover data from hangin
        memset(buf, '\0', 32);
    }
    //finish off page with page end
    curpagesize += 15;
    page = realloc(page, curpagesize);
    strcat(page, page_end);
    FSDIR_Close(dir);
    return page;
}

char *makePageResponse(int code, char* page) {
    size_t pagesize = strlen(page);
    char* response = malloc(2000+pagesize);
    if (code == 200) {
        sprintf(response, "HTTP/1.1 200 OK\r\nContent-Length: %d\r\nContent-Type: text/html\r\n\r\n%s", pagesize+1, page);
        free(page);
        return response;
    }
    if (code == 404) {
        sprintf(response, "HTTP/1.1 404 Not Found\r\nContent-Length: %d\r\nContent-Type: text/html\r\n\r\n%s", pagesize+1, page);
        free(page);
        return response;
    }
    return NULL;
}

/*
static bool set_socket_nonblocking(int sock)
{
	int flags = fcntl(sock, F_GETFL);
	if (flags == -1) return false;
	return fcntl(sock, F_SETFL, flags | O_NONBLOCK) == 0;
}
*/
void threadJob(void *arg) {
    int sockfd = *(int*)arg;
    void *recvbuf = malloc(1024);
    recv(sockfd, recvbuf, 1024, 0);
    printf("received");
    printf("%s\n", (char*)recvbuf);

    if (!isGET(recvbuf)) return;
    bool isDir;
    char* path = makeURI(recvbuf, sdmcArchive, &isDir);
    printf("URI: %s, also %d\n", path, isDir);
    if (isDir) {
        char *page = makePageResponse(200, generatePage(path));
        printf("lol %d\n", send(sockfd, page, strlen(page)+1, 0));
        printf("%s\n", page);
        printf("sent");
        free(page);
    } else {
        Handle file;
        Result result = FSUSER_OpenFile(&file, sdmcArchive, fsMakePath(PATH_ASCII, path), FS_OPEN_READ, 0);
        if (result == 0xc8804478 || result == 0xc92044fa) {
            char* NFResp = calloc(strlen(path)+page_notfound_size, 1);
            sprintf(NFResp, page_notfound, path);
            char* page = makePageResponse(404, NFResp);
            printf("lol %d\n", send(sockfd, page, strlen(page)+1, 0));
            printf("%s\n", page);
            printf("sent");
            free(page);
        } else {

        }

    }
    free(recvbuf);
    shutdown(sockfd, SHUT_WR);

}

int main(int argc, char *argv[]) {
    gfxInitDefault();
    consoleInit(GFX_TOP, NULL);
    fsInit();
    Result ret=0;
    u32 *soc_sharedmem, soc_sharedmem_size = 0x100000;

    soc_sharedmem = memalign(0x1000, soc_sharedmem_size);
    if(soc_sharedmem==NULL) {
        printf("Out of memory? PLease restart your 3DS.\n");
        goto exit;
    }
    else {
    ret = socInit(soc_sharedmem, soc_sharedmem_size);
    }
    if(R_FAILED(ret)) {
        printf("socInit failed 0x%lx", ret);
        goto exit;
    }
    FSUSER_OpenArchive(&sdmcArchive, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""));
    //start of socket things
    struct sockaddr_storage their_addr;
    socklen_t addr_size;
    struct addrinfo hints, *res;
    int sockfd, new_fd;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;     // don't care IPv4 or IPv6
    hints.ai_socktype = SOCK_STREAM; // TCP stream sockets
    hints.ai_flags = AI_PASSIVE;
    int status = getaddrinfo(NULL, "8010", &hints, &res);
    if (status) {
        printf("getaddrinfo fail code: %d", status);
        FSUSER_CloseArchive(sdmcArchive);
        goto exit;
    }
    printf("getaddrinfo success");
    sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (sockfd < 0) {
        printf("socket creation fail code: %d", sockfd);
        freeaddrinfo(res);
        FSUSER_CloseArchive(sdmcArchive);
        goto exit;
    }
    printf("socket success");
    status = bind(sockfd, res->ai_addr, res->ai_addrlen);
    if (status < 0) {
        close(sockfd);
        freeaddrinfo(res);
        FSUSER_CloseArchive(sdmcArchive);
        printf("bind fail");
    }
    printf("bind success");
    /*if (!set_socket_nonblocking(sockfd)) {
        close(sockfd);
        freeaddrinfo(res);
        FSUSER_CloseArchive(sdmcArchive);
        printf("socket nonblock fail");
    }
    printf("nonblock success"); */
s:
    printf("listening");
    status = listen(sockfd, 1);
    addr_size = sizeof(their_addr);
    printf("accepting success");
    new_fd = accept(sockfd, (struct sockaddr*)&their_addr, &addr_size);
    threadJob((void*)&new_fd);
    hidScanInput();
    u32 kDown = hidKeysHeld();
    if (!(kDown & KEY_B)) {
        goto s;
    }
    close(sockfd);
    

    freeaddrinfo(res);
    //end of socket things
    FSUSER_CloseArchive(sdmcArchive);
exit:
    while(aptMainLoop()) {
        

        hidScanInput();
        u32 kDown = hidKeysDown();
        if (kDown & KEY_START) {
            break;
        }    
    }
    socExit();
    gfxExit();
    fsExit();
    return 0;
}
