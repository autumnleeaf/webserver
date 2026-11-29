#ifndef WEBSERVER_UTIL_H
#define WEBSERVER_UTIL_H
#include <stdint.h>

#include "hashtable.h"

typedef enum {
    REQUEST,
    RESPONSE
} message_type;

typedef enum {
    ORIGIN_FORM,
    ABSOLUTE_FORM,
    AUTHORITY_FORM,
    ASTERISK_FORM
} request_target_type;

typedef struct {
    uint8_t* method;
    uint8_t* target;
    uint8_t* version;
} request_header;

typedef struct {
    uint8_t* version;
    uint16_t status;
    uint8_t* reason;
} response_header;

typedef struct {
    void* header;
    message_type type;
    hashtable* fields;
    uint8_t* body;
    size_t body_length;
} message;

message* create_message(message_type type);

request_header* create_request_header();

response_header* create_response_header();

void free_message(message* data);

void free_request_header(request_header* header);

void free_response_header(response_header* header);


#endif //WEBSERVER_UTIL_H
