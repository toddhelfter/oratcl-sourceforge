/* Linux/glibc test shim: override only the OCIPing lookup and its diagnostics. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int
mock_ping(void *svc, void *err, unsigned int mode)
{
    const char *test = getenv("ORATCL_PING_MOCK");

    (void) svc;
    (void) err;
    (void) mode;
    if (strcmp(test, "invalid") == 0) {
        return -2;
    }
    if (strcmp(test, "success") == 0) {
        return 0;
    }
    return strcmp(test, "info") == 0 ? 1 : -1;
}

static int
mock_error_get(void *handle, unsigned int record, unsigned char *state, int *code,
               unsigned char *buffer, unsigned int size, unsigned int type)
{
    const char *test = getenv("ORATCL_PING_MOCK");

    (void) handle;
    (void) record;
    (void) state;
    (void) type;
    *code = strcmp(test, "info") == 0 ? 24344 : 3135;
    snprintf((char *) buffer, size, "%s",
             strcmp(test, "empty") == 0 ? "" : "simulated OCIPing diagnostic");
    return 0;
}

void *
dlsym(void *handle, const char *name)
{
    void *(*real_dlsym)(void *, const char *) =
        (void *(*)(void *, const char *)) dlvsym(RTLD_NEXT, "dlsym", "GLIBC_2.2.5");
    const char *test = getenv("ORATCL_PING_MOCK");

    if (test != NULL && strcmp(name, "OCIPing") == 0) {
        return strcmp(test, "missing") == 0 ? NULL : (void *) mock_ping;
    }
    if (test != NULL && strcmp(name, "OCIErrorGet") == 0 &&
        (strcmp(test, "failure") == 0 || strcmp(test, "info") == 0 || strcmp(test, "empty") == 0)) {
        return (void *) mock_error_get;
    }
    return real_dlsym(handle, name);
}
