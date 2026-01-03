#ifndef UTILS_H
#define UTILS_H

#include <stdlib.h>
#include <string.h>

#ifndef strdup
static char *strdup(const char *s) {
    char *dup = malloc(strlen(s) + 1);
    if (dup) {
        strcpy(dup, s);
    }
    return dup;
}
#endif

#endif