#include <3ds.h>
#include <stdio.h>

int main() {
    gfxInitDefault();
    consoleInit(GFX_TOP, NULL);
    fsInit();
    FS_Archive sdmcArchive;
    Handle file;
    Result result;
    result = FSUSER_OpenArchive(&sdmcArchive, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""));
    printf(" openarchive %lx", result);
    result = FSUSER_OpenFile(&file, sdmcArchive, fsMakePath(PATH_ASCII, "/Nintendo 3DS"), FS_OPEN_READ, 0);
    printf("openfile %lx", result);
    result = FSUSER_CloseArchive(sdmcArchive);
    printf("closearchive %lx", result);
    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();
        if (kDown & KEY_START) break;
    }
    fsExit();
    gfxExit();
}