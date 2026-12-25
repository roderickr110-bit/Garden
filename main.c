#include <nds.h>
#include <stdio.h>

int main(void) {
    consoleDemoInit();
    iprintf("\n\n   HELLO FROM YOUR DS!");
    while (pmMainLoop()) swiWaitForVBlank();
    return 0;
}
