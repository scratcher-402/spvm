#pragma once

#include <stddef.h>
#include <stdint.h>

typedef struct {
    char** labels;
    int32_t* addrs;
    size_t size;
    size_t capacity;
} LabelContainer;

typedef enum {
    LABEL_OK,
    LABEL_ERR_ALLOC,
    LABEL_ERR_COPY,
    LABEL_ERR_NOT_FOUND,
    LABEL_ERR_INVALID,
} LabelContainerError;

LabelContainer label_container_new();
LabelContainerError label_container_add(LabelContainer* lc, char* label, size_t label_size, int32_t addr);
LabelContainerError label_container_get(LabelContainer* lc, const char* label, size_t label_size, int32_t* addr);
void label_container_free(LabelContainer lc);
