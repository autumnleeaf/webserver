#ifndef WEBSERVER_HTTP_PARSER_H
#define WEBSERVER_HTTP_PARSER_H
#include <stddef.h>
#include <stdint.h>

#include "hashtable.h"
#include "util.h"

typedef enum {
    CHUNKED,
    COMPRESS,
    DEFLATE,
    GZIP,
    IDENTITY,
    TRAILERS,
    X_COMPRESS,
    X_GZIP
} transfer_encoding;

message* parse_http_request(const char* raw_data);

static int parse_header(const request_header* header, const char* raw_data);

static int parse_fields(hashtable* fields, const char* raw_data);

static uint16_t parse_message_body(message* data, const char* raw_data);

static size_t get_encodings(uint8_t* data, transfer_encoding* encodings);

static size_t decode_body(uint8_t* body, const transfer_encoding* encodings, size_t length, const char* raw_data);

static size_t chunk_body(uint8_t* body, const char* raw_data);

static void read_chunk_size(size_t* chunk_size);

char* create_raw_http_response(const message* data);

#endif
