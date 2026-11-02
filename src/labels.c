#include <stdlib.h>
#include <string.h>

#include "../include/cmd.h"
#include "../include/labels.h"
#include "../lib/spdebug.h"

LabelContainer label_container_new() {
    return (LabelContainer){
        .labels = NULL,
        .addrs = NULL,
        .size = 0,
        .capacity = 0,
    };
}

static LabelContainerError lc_realloc(LabelContainer* lc) {
    size_t capacity = (lc->capacity >= 32) ? lc->capacity * 2 : 32;

    char** labels = reallocarray(lc->labels, capacity, sizeof(char*));
    if (labels == NULL) {
        $errno;
        $err("[lc_realloc] Couldn't reallocate array of labels");
        return LABEL_ERR_ALLOC;
    }

    int32_t* addrs = reallocarray(lc->addrs, capacity, sizeof(int32_t));
    if (addrs == NULL) {
        $errno;
        $err("[lc_realloc] Couldn't reallocate array of addrs");
        return LABEL_ERR_ALLOC;
    }

    lc->capacity = capacity;
    lc->labels = labels;
    lc->addrs = addrs;

    return LABEL_OK;
}

// FIXME: remove strdup
// не чето не хочу пока
LabelContainerError label_container_add(LabelContainer* lc, char* label, size_t label_size, int32_t addr) {
    assert(lc != NULL);
    assert(label != NULL);

    LabelContainerError err;

    if (lc->size + 1 >= lc->capacity) {
        err = lc_realloc(lc);
        if (err) return err;
    }

    char* label_copy = strndup(label, label_size);
    // $debug("copied %.*s to %s, saving to lc_labels[%zu]", label_size, label, label_copy, lc->size);
    if (label_copy == NULL) {
        $errno;
        $err("[label_add] Couldn't copy label");
        return LABEL_ERR_COPY;
    }

    // Check if it's a register
    for (size_t i = 0; i < REGISTERS_COUNT; i++) {
        if (strcmp(label_copy, register_names[i]) == 0) {
            $err("[label_add] Label \"%s\" is a register name", label_copy);
            return LABEL_ERR_INVALID;
        }
    }

    // Check if it's an operation name
    for (size_t i = 0; i < OPERATIONS_COUNT; i++) {
        if (strcmp(label_copy, op_info[i].name) == 0) {
            $err("[label_add] Label \"%s\" is an operation name", label_copy);
            return LABEL_ERR_INVALID;
        }
    }

    assert(lc->labels != NULL);
    assert(lc->addrs != NULL);
    lc->labels[lc->size] = label_copy;
    lc->addrs[lc->size] = addr;

    lc->size += 1;

    return LABEL_OK;
}

LabelContainerError label_container_get(LabelContainer* lc, const char* label, size_t label_size, int32_t* addr) {
    assert(lc != NULL);
    assert(label != NULL);
    assert(addr != NULL);

    for (size_t i = 0; i < lc->size; i++) {
        // $debug("comparing %s and %.*s", lc->labels[i], label_size, label);
        if (strlen(lc->labels[i]) == label_size && strncmp(label, lc->labels[i], label_size) == 0) {
            *addr = lc->addrs[i];
            return LABEL_OK;
        }
    }

    return LABEL_ERR_NOT_FOUND;
}

void label_container_free(LabelContainer lc) {
    // Free labels
    for (size_t i = 0; i < lc.size; i++) free(lc.labels[i]);

    free(lc.labels);
    free(lc.addrs);
}

