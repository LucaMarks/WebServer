#ifndef HTTPSERVER_MAINHEADER_H
#define HTTPSERVER_MAINHEADER_H

#include "Server.h"

void launch(int argc, char **argv);

void err_n_die(const char *fmg, ...);
char *bin2hex(const unsigned char *input, size_t len);

#endif //HTTPSERVER_MAINHEADER_H
