cmake_minimum_required(VERSION 4.4)
project(HTTPServer C)

set(CMAKE_C_STANDARD 23)

add_executable(HTTPServer main.c
        MainHeader.h
        Server.c
        Server.h
        Common.c)
