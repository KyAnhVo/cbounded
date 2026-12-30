#include <stdlib.h>
#include <string.h>

int main(int argc, char** argv)
{
    const char* src = "Hello World";
    char* dst = malloc(strlen(src) + 1);
    strcpy(dst, src);
    free(dst);
}
