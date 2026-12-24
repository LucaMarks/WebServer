#include "HTTPServer.h"

#include <io.h>

#include "Route.h"
#include <stdarg.h>
#include <string.h>
#include "../Systems/ThreadPool.h"

HTTPServer httpServerConstructor();
void registerRoutes(struct HTTPServer *server, char *(*routeFunction)(struct HTTPServer *server, HTTPRequest *request), char *uri, int numMethods, ...);
int sendAll(SOCKET client, const char *data, int length);


//since this is a prototype, function names are not necessary
void launch(HTTPServer *);

void *handler(void *arg);

//mimic a private access modifier
typedef struct ClientServer {
    // int client;
    SOCKET client;
    HTTPServer *server;
}ClientServer;

HTTPServer httpServerConstructor() {
    HTTPServer server;
    server.server = serverConstructor(AF_INET, SOCK_STREAM, 0, 80, INADDR_ANY, 255);
    server.routes = dictionary_constructor(compare_string_keys);
    server.registerRoutes = registerRoutes;
    return server;
}


void registerRoutes(struct HTTPServer *server, char *(*routeFunction)(struct HTTPServer *server, HTTPRequest *request), char *uri, int numMethods, ...) {
    Route route;
    va_list methods;
    va_start(methods, numMethods);
    for (int i = 0; i < numMethods; i++){
        route.methods[i] = va_arg(methods, int);
    }

    // char buffer[strlen(uri)];
    // route.uri = buffer;
    // strcpy(route.uri, uri);
    route.routeFunction = routeFunction;

    (*server).routes.insert(&server->routes, uri, strlen(uri)+1, &route, sizeof(route));

    va_end(methods);
}

void launch(HTTPServer *server) {
    ThreadPool *threadPool = threadPoolConstructor(20);
    struct sockaddr *sockaddr = (struct sockaddr*)&server->server.address;
    unsigned long addrLen = sizeof(server->server.address);
    while (1) {
        ClientServer *clientServer = malloc(sizeof(ClientServer));
        printf("=====Waiting=====\n");
        (*clientServer).client = accept(server->server.socket, /*sockaddr*/NULL, /*(socklen_t*)addrLen*/NULL);
        if (clientServer->client == INVALID_SOCKET ) {
            fprintf(stderr, "accept failed: %d\n", WSAGetLastError());
        }
        (*clientServer).server = server;
        ThreadJob *job = threadJobConstructor(handler, clientServer);
        if (job == NULL) {
            closesocket(clientServer->client);
            free(clientServer);
            continue;
        }
        threadPool->addWork(threadPool, job);
    }

}



void *handler(void *arg) {
    /*if we make clientServer a pointer than we have to free() it manually
     if we don't make it a pointer (as it is in the curr state), then this memory get's freed at the end of the function
     this is a copy of the original clientServer object because it has been dereferenced*/
    // ClientServer clientServer = *(ClientServer*)arg;
    ClientServer *clientServer = (ClientServer*)arg;

    //use byte count
    char requestString[30000];
    int n = recv(clientServer->client, requestString, sizeof(requestString),0);

    if (n == SOCKET_ERROR || n == 0) {
        closesocket(clientServer->client);
        free(clientServer);
        return NULL;
    }

    requestString[n] = '\0';
    HTTPRequest request = httpRequestConstructor(requestString);
    char *uri = request.requestLine.search(&request.requestLine, "uri", sizeof("uri"));
    Route *route = clientServer->server->routes.search(&clientServer->server->routes, uri, sizeof(uri)+1);
    if (route == NULL) {
        char response[] =
            "HTTP/1.1 404 URI Not Found\r\n"
            "Content-Type: text/html\r\n"
            "Connection: close\r\n"
            "\r\n";

        sendAll(clientServer->client, response, sizeof(response) -1);
        closesocket(clientServer->client);
        free(clientServer);
        return NULL;
    }


    char *resp = route->routeFunction(clientServer->server, &request);
    const char *body = resp ? resp : "Could not load the page (HTTPServer.c -> handler(void *arg).";
    const char *status = resp ? "200 OK" : "500 Internal Server Error";
    int bodyLen = (int) strlen(body);

    char header[256];
    int headerLen = snprintf(header, sizeof header,
        "HTTP/1.1 %s\r\n"
        "Content-Type: text/html\r\n"
        "Connection: close\r\n"
        "\r\n",
        status, bodyLen);

    if (headerLen > 0 && headerLen < (int)sizeof header) {
        if (sendAll(clientServer->client, header, headerLen) ) {
            sendAll(clientServer->client, body, bodyLen);
        }
    }

    // send(clientServer->client, resp, sizeof(char[strlen(resp)]), 0);
    closesocket(clientServer->client);
    free(resp);
    free(arg);//could also write free(clientServer) -> they have the same functionality
    return NULL;
}
int sendAll(SOCKET client, const char *data, int length) {

    int sent = 0;
    while (sent < length) {
        int n = send(client, data + sent, length - sent, 0);
        if (n <= 0){return 0;}
        sent+=n;
    }
    return 1;
}


char *renderTemplate(int numTemplates, ...) {

    //each file can be up to 30000 bytes
    char *buff = malloc(30000);
    int buffPos = 0;
    int c;
    FILE *file;

    va_list args;
    va_start(args, numTemplates);
    for (int i = 0; i < numTemplates; i++) {
        char *path = va_arg(args, char*);
        file = fopen(path, "r");
        //fgetc -> reads the file character by character
        while((c = fgetc(file)) != EOF) {
            buff[buffPos] = c;
            buffPos++;
        }
        fclose(file);
    }
    va_end(args);
    if (buffPos >= 29000) {
        printf("Out of bounds error %s bytes used in the alloted 30000 byte space\n", buffPos);
        fclose(file);
        free(buff);
        return NULL;
    }
    buff[buffPos] = '\0';
    return buff;
}














