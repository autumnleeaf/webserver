#include "router.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint16_t router(const message* request, message* response) {
    uint16_t http_code = 200;
    const request_header* header = (request_header*) request->header;
    const route_name route = get_route(header->target);
    if (route == -1) http_code = 404;
    const char* filename = get_file_from_route(route);
    response->body = (uint8_t*)get_data_from_file(filename, &response->body_length);
    return http_code;
}

route_name get_route(uint8_t* url) {
    if (strcmp((char*)url, "/") == 0) {
        return INDEX;
    }
    if (strcmp((char*)url, "/about") == 0) {
        return ABOUT;
    }
    return -1;
}

char* get_file_from_route(const route_name route) {
    switch (route) {
        case INDEX:
            return "../site/index.html";
        case ABOUT:
            return "../site/about.html";
        default:
            return "../site/404.html";
    }
}

char* get_data_from_file(const char* filename, size_t* out_size) {
    FILE* file = fopen(filename, "r");
    if (file == NULL) return NULL;

    fseek(file, 0, SEEK_END);
    const long fsize = ftell(file);
    if (fsize <= 0) {
        fclose(file);
        return NULL;
    }
    rewind(file);

    char* contents = (char*) malloc(fsize + 1);
    if (contents == NULL) {
        fclose(file);
        return NULL;
    }

    const size_t bytes_read = fread(contents, 1, fsize, file);
    contents[bytes_read] = '\0';

    fclose(file);
    if (out_size != NULL) *out_size = bytes_read;
    return contents;
}
