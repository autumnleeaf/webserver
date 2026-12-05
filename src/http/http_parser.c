#include "http_parser.h"
#include "definitions.h"
#include "router.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

message* parse_http_request(const char* raw_data) {
    message* data = create_message(REQUEST);
    message* response = create_message(RESPONSE);
    response_header* header = response->header;
    if (data == NULL) {
        fprintf(stderr, "Request failed to initialize.\n");
        exit(1);
    }

    int index = parse_header(data->header, raw_data);
    if (index <= 0) {
        free_message(data);
        fprintf(stderr, "Bad request.\n");
    }

    index += parse_fields(data->fields, raw_data + index);
    if (index <= 0) {
        free_message(data);
        fprintf(stderr, "Bad request.\n");
    }

    memcpy(header->version, "HTTP/1.1", 8);
    header->status = parse_message_body(data, raw_data + index);
    if (header->status == 200) {
        header->status = router(data, response);
    }
    switch (header->status) {
        // Informational Responses
        case 100:
            if (response->body != NULL) {
                free(response->body);
                response->body_length = 0;
            }
            header->reason = (uint8_t*)strdup("Continue");
            break;
        case 101:
            if (response->body != NULL) {
                free(response->body);
                response->body_length = 0;
            }
            header->reason = (uint8_t*)strdup("Switching Protocols");
            break;
        case 102:
            if (response->body != NULL) {
                free(response->body);
                response->body_length = 0;
            }
            header->reason = (uint8_t*)strdup("Processing");
            break;
        case 103:
            if (response->body != NULL) {
                free(response->body);
                response->body_length = 0;
            }
            header->reason = (uint8_t*)strdup("Early Hints");
            break;

        // Success
        case 200:
            header->reason = (uint8_t*)strdup("OK");
            ht_set(response->fields, strdup("Content-Type"), strdup("text/plain"));
            ht_set(response->fields, strdup("Content-Length"), strdup("47"));
            break;
        case 204:
            header->reason = (uint8_t*)strdup("No Content");
            if (response->body != NULL) {
                free(response->body);
                response->body_length = 0;
            }
            break;

        // Redirection
        case 304:
            header->reason = (uint8_t*)strdup("Not Modified");
            if (response->body != NULL) {
                free(response->body);
                response->body_length = 0;
            }
            break;

        // Client Error
        case 400:
            header->reason = (uint8_t*)strdup("Bad Request");
            break;
        case 401:
            header->reason = (uint8_t*)strdup("Unauthorized");
            break;
        case 402:
            header->reason = (uint8_t*)strdup("Payment Required");
            break;
        case 403:
            header->reason = (uint8_t*)strdup("Forbidden");
            break;
        case 404:
            header->reason = (uint8_t*)strdup("Not Found");
            break;

        // Server error
        case 500:
            header->reason = (uint8_t*)strdup("Internal Server Error");
            break;
        default:
            fprintf(stderr, "Invalid response type: %d\n", header->status);
    }

    free_message(data);
    return response;
}

static int parse_header(const request_header* header, const char* raw_data) {
    size_t index = 0;
    size_t start_index = index;
    while (raw_data[index] != (uint8_t)' ') (index)++;
    if (index - start_index > MAX_SIZE_METHOD) return -1;
    memcpy(header->method, raw_data + start_index, index - start_index);
    (index)++;
    start_index = index;
    while (raw_data[index] != (uint8_t)' ') (index)++;
    if (index - start_index > MAX_SIZE_TARGET) return -1;
    memcpy(header->target, raw_data + start_index, index - start_index);
    (index)++;
    start_index = index;
    while (raw_data[index] != (uint8_t)'\r' && raw_data[index + 1] != (uint8_t)'\n') (index)++;
    if (index - start_index > MAX_SIZE_VERSION) return -1;
    memcpy(header->version, raw_data + start_index, index - start_index);
    index += 2;
    return (int)index;
}

static int parse_fields(hashtable* fields, const char* raw_data) {
    size_t index = 0;
    while (raw_data[index] != '\r' && raw_data[index + 1] != '\n') {
        size_t start_index = index;
        while (raw_data[index] != (uint8_t)':') (index)++;
        uint8_t *key = calloc(index - start_index, sizeof(uint8_t));
        memcpy(key, raw_data + start_index, index - start_index);
        index += 2;
        start_index = index;
        while (raw_data[index] != '\r' && raw_data[index + 1] != '\n') (index)++;
        uint8_t *value = calloc(index - start_index, sizeof(uint8_t));
        memcpy(value, raw_data + start_index, index - start_index);
        ht_set(fields, (char *)key, value);
        index += 2;
    }
    return (int)index + 2;
}

static uint16_t parse_message_body(message* data, const char* raw_data) {
    uint8_t* raw_transfer_encoding = ht_get(data->fields, "Transfer-Encoding");
    uint8_t* content_length = ht_get(data->fields, "Content-Length");

    if (raw_transfer_encoding != NULL && content_length != NULL) {
        fprintf(stderr, "Request smuggling detected.");
        return 400;
    }

    if (raw_transfer_encoding != NULL) {
        transfer_encoding* encodings = calloc(8, sizeof(transfer_encoding));
        size_t encoding_length = get_encodings(raw_transfer_encoding, encodings);
        if (encodings[encoding_length - 1] != CHUNKED) {
            fprintf(stderr, "400: Bad request.\n");
            return 400;
        }
        data->body_length = decode_body(data->body, encodings, encoding_length, raw_data);
    }

    if (content_length != NULL) {
        char* endptr;
        const size_t length = (size_t)strtol((char*)content_length, &endptr, 10);
        data->body = calloc(length, sizeof(uint8_t));
        if (data->body == NULL) {
            fprintf(stderr, "Failed to allocate memory for body.\n");
        }
        if (length > 0) {
            while (raw_data[0] == '\n' || raw_data[0] == '\r' || raw_data[0] == ' ') {
                raw_data++;
            }
            for (size_t i = 0; i < length; i++) {
                data->body[i] = (uint8_t)raw_data[i];
            }
        }
        data->body_length = length;
    }

    return 200;
}

static size_t get_encodings(uint8_t* data, transfer_encoding* encodings) {
    size_t index = 0;
    const char* ptr = strtok((char*)data, ",");
    while (ptr != NULL) {
        if (strcmp(ptr, "chunked") == 0) {
            encodings[index] = CHUNKED;
        } else if (strcmp(ptr, "compress") == 0) {
            encodings[index] = COMPRESS;
        } else if (strcmp(ptr, "deflate") == 0) {
            encodings[index] = DEFLATE;
        } else if (strcmp(ptr, "gzip") == 0) {
            encodings[index] = GZIP;
        } else if (strcmp(ptr, "identity") == 0) {
            encodings[index] = IDENTITY;
        } else if (strcmp(ptr, "trailers") == 0) {
            encodings[index] = TRAILERS;
        } else if (strcmp(ptr, "x-compress") == 0) {
            encodings[index] = X_COMPRESS;
        } else if (strcmp(ptr, "x-gzip") == 0) {
            encodings[index] = X_GZIP;
        } else {
            fprintf(stderr, "Unknown encoding type.\n");
            return -1;
        }
        ptr = strtok(NULL, ",");
        index++;
    }
    return index;
}

static size_t decode_body(uint8_t* body, const transfer_encoding* encodings, size_t length, const char* message) {
    for (size_t i = 0; i < length; i++) {
        switch (encodings[i]) {
            case CHUNKED:
                // return results of chunk body function
                return 0;
                break;
            default:
                fprintf(stderr, "Unknown encoding type.\n");
                break;
        }
    }
    return 0;
}

char* create_raw_http_response(const message* data) {
    const response_header* header = data->header;
    char* raw_data = (char*)calloc(BUFFER, sizeof(char));
    snprintf(raw_data, BUFFER, "%s %d %s\r\n", (char*)header->version, header->status, (char*)header->reason);
    size_t length = strlen(raw_data);
    ht_iterator iterator = ht_iterator_init(data->fields);
    while (ht_iterator_next(&iterator)) {
        length = strlen(raw_data);
    }
    snprintf(raw_data + length, BUFFER - length, "\r\n");
    length = strlen(raw_data);
    if (data->body_length > 0 && data->body != NULL) {
        snprintf(raw_data + length, BUFFER - length, "%s", (char*)data->body);
        length = strlen(raw_data);
    }

    return raw_data;
}