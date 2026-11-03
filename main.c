#include <stdio.h>
#include "Networking/Nodes/HTTPServer.h"

// int main(void) {
    // printf("Hello, World!\n");
    // return 0;
// }

// int main() {
//     WSADATA wsaData;
//     if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
//         printf("WSAStartup failed: %d\n", WSAGetLastError());
//         return 1;    }
//
//     struct Server server = serverConstructor(AF_INET, SOCK_STREAM, 0, 80, INADDR_ANY, 20, launch);
//     server.launch(&server);
//
//     WSACleanup();
// }

// typedef struct HTTPRequest {
//     int x;
// }HTTPRequest;
// typedef struct HTTPServer {
//     int x;
//     void (*registerRoutes)(struct HTTPServer *server, char *(*routeFunction)(struct HTTPServer *server, HTTPRequest *request), char *uri, int numMethods, ...);
// }HTTPServer;
//
// char *renderTemplate();
//
// char *example (HTTPServer *server, HTTPRequest *request) {
//     return renderTemplate();
// }

char *home(HTTPServer *server, HTTPRequest *request) {
    return renderTemplate(2, "/Users/lucst/Documents/Projects/WebServer/index.html", "/Users/lucst/Documents/Projects/WebServer/project.html");
}

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData ) != 0) {
        printf("WSAStartup failed: %d\n", WSAGetLastError());
    }

    HTTPServer server = httpServerConstructor();
    server.registerRoutes(&server, home, "/example", 2, 0, 1);
    // server.launch(&server);
    launch(&server);
}