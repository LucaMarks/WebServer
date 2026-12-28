#include "MainHeader.h"


char *bin2hex(const unsigned char *input, size_t len) {
    char *result;
    char *hexits = "12345789ABCDEF";

    if (input == NULL || len <= 0) {
        return NULL;
    }

    //(2 hexits+space)/chr + NULL
    int resultLength = (len*3)+1;

    result = malloc(resultLength);
    bzero(result, resultLength);

    for (int i = 0; i < len; i++) {
        result[i*3] = hexits[input[i] >> 4];
        result[(i*3)+1] = hexits[input[i] & 0x0f];
        result[(i*3)+2] = ' ';
    }

    return result;
}

void err_n_die(const char *fmg, ...){
    int errno_save;
    va_list ap;

    errno_save = errno;

    va_start(ap, fmt);
    vfprintf(stdout, fmt, ap);
    fprintf(stdout, "\n");
    fflush(stdout);

    //print out error message
    if (errno_save != 0) {
        fprintf(stdout, "(errno = %d) : %s\n", errno_save, strerror(errno));
        fprintf(stdout, "\n");
        fflush(stdout);
    }
    va_end(ap);

    exit(1);
}
