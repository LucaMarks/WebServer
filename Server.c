#include "MainHeader.h"
#include "Server.h"

#include <stdint.h>

#define SERVER_PORT 18000

#define MAXLINE 4096
#define SA struct sockaddr


void launch(int argc, char **argv){

    int listenfd, connfd, n;
    struct sockaddr_in servaddr;
    uint8_t buff[MAXLINE+1];
    uint8_t recvLine[MAXLINE+1];

    //client socket
    if ((listenfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        err_n_die("Socket error");
    }

    //set up address that we are listening on
    bzero(&servaddr, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    //host to network short
    //convert local byte order to network standard order
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY); //any internet address
    servaddr.sin_port = htons(SERVER_PORT);

    //bind listening socket (TCPClient) to address
    if ((bind(listenfd, (SA*)&servaddr, sizeof(servaddr))) < 0) {
        err_n_die("Bind error");
    }

    //set the socket to listen
    if ((listen(listenfd, 10)) < 0) {
        err_n_die("Listen error");
    }

    for (; ;) {
        struct sockaddr_in clientaddr;
        socklen_t clientaddr_len;

        //accept blocks until an incoming connection arrives
        //it returns a 'file descriptor to the connection
        printf("Waiting for a conenction on port %d\n", SERVER_PORT);
        fflush(stdout);
        //        listening socket
        //we don't really care who is trying to connect to us, always accept the connection
        //accept() returns a socket
        connfd = accept(listenfd, (SA*)NULL, NULL);


        memset(recvLine, 0, MAXLINE);

        //read the client's message
        while ((n = read(connfd, recvLine, MAXLINE-1)) > 0) {
            fprintf(stdout, "\n%s\n\n%s", bin2hex(recvLine, n), recvLine);

            if (recvLine[n-1] == '\n') {
                break;
            }
            memset(recvLine, 0, MAXLINE);
        }
        if (n < 0) {
            err_n_die("Read error");
        }

        //send a response
        snprintf((char*)buff, sizeof(buff), "HTTP/1.0 200 OK\r\n\r\nHello");

        //write the connection socket
        write(connfd, buff, strlen(buff));
        //close the connection socket
        close(connfd);
    }
}















