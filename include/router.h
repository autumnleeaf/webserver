#ifndef WEBSERVER_ROUTER_H
#define WEBSERVER_ROUTER_H
#include "util.h"

typedef enum {
    INDEX,
    ABOUT
} route_name;

uint16_t router(const message* request, message* response);

route_name get_route(uint8_t* url);

char* get_file_from_route(route_name route);

char* get_data_from_file(const char* filename, size_t *out_size);

#endif //WEBSERVER_ROUTER_H