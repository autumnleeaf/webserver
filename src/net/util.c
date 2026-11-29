#include "util.h"
#include "definitions.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

message* create_message(const message_type type) {
    message* retval = malloc(sizeof(message));
    if (retval == NULL) return nullptr;

    retval->type = type;

    switch(retval->type) {
        case REQUEST:
            retval->header = create_request_header();
            break;
        case RESPONSE:
            retval->header = create_response_header();
            break;
        default:
            free(retval);
            fprintf(stderr, "Unknown message type.\n");
            return nullptr;
    }

    if (retval->header == NULL) {
        free(retval);
        fprintf(stderr, "Header failed to allocate.\n");
        return nullptr;
    }

    retval->fields = create_hashtable();
    if (retval->fields == NULL) {
        switch(type) {
            case REQUEST:
                free_request_header(retval->header);
                break;
            case RESPONSE:
                free_response_header(retval->header);
                break;
            default:
                fprintf(stderr, "Unknown message type.\n");
        }
        free(retval);
        fprintf(stderr, "Fields failed to allocate.\n");
        return nullptr;
    }

    retval->body = nullptr;

    return retval;
}

request_header* create_request_header() {
    request_header* retval = malloc(sizeof(request_header));

    retval->method = calloc(MAX_SIZE_METHOD, sizeof(uint8_t));
    if (retval->method == NULL) {
        free(retval);
        fprintf(stderr, "Method failed to allocate.\n");
        return nullptr;
    }

    retval->target = calloc(MAX_SIZE_TARGET, sizeof(uint8_t));
    if (retval->target == NULL) {
        free(retval->method);
        free(retval);
        fprintf(stderr, "Target failed to allocate.\n");
        return nullptr;
    }

    retval->version = calloc(MAX_SIZE_VERSION, sizeof(uint8_t));
    if (retval->version == NULL) {
        free(retval->method);
        free(retval->target);
        free(retval);
        fprintf(stderr,"Version failed to allocate.\n");
        return nullptr;
    }

    return retval;
}

response_header* create_response_header() {
    response_header* retval = malloc(sizeof(response_header));
    if (retval == NULL) return nullptr;

    retval->version = calloc(MAX_SIZE_VERSION, sizeof(uint8_t));
    if (retval->version == NULL) {
        free(retval);
        fprintf(stderr, "Version failed to allocate.\n");
        return nullptr;
    }

    retval->reason = calloc(MAX_SIZE_REASON, sizeof(uint8_t));
    if (retval->reason == NULL) {
        free(retval->reason);
        free(retval);
        fprintf(stderr, "Reason failed to allocate.\n");
        return nullptr;
    }

    return retval;
}

void free_message(message* data) {
    switch (data->type) {
        case REQUEST:
            free_request_header(data->header);
            break;
        case RESPONSE:
            free_response_header(data->header);
            break;
        default:
            fprintf(stderr, "Unknown message type.\n");
            break;
    }
    free_hashtable(data->fields);
    if (data->body != NULL) free(data->body);
    free(data);
}

void free_request_header(request_header* header) {
    free(header->method);
    free(header->target);
    free(header->version);
    free(header);
}

void free_response_header(response_header* header) {
    free(header->version);
    free(header->reason);
    free(header);
}