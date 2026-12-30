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
    if (strcmp(test, "pending") == 0 || strcmp(test, "break_error") == 0 ||
        strcmp(test, "reset_error") == 0) {
        return -3123;
    }
    return strcmp(test, "info") == 0 ? 1 : -1;
}

static int (*real_stmt_execute)(void *, void *, void *, unsigned int, unsigned int, void *, void *,
                                unsigned int);

static int
mock_stmt_execute(void *svc, void *stmt, void *err, unsigned int iters, unsigned int rowoff,
                  void *snapin, void *snapout, unsigned int mode)
{
    if (strcmp(getenv("ORATCL_PING_MOCK"), "pending_stmt") == 0) {
        return -3123;
    }
    return real_stmt_execute(svc, stmt, err, iters, rowoff, snapin, snapout, mode);
}

static int
mock_break(void *handle, void *err)
{
    static int completed;

    (void) handle;
    (void) err;
    if (strcmp(getenv("ORATCL_PING_MOCK"), "break_error") == 0 || completed) {
        return -2;
    }
    completed = 1;
    return 0;
}

static int
mock_reset(void *handle, void *err)
{
    (void) handle;
    (void) err;
    return strcmp(getenv("ORATCL_PING_MOCK"), "reset_error") == 0 ? -2 : 0;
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
        (strcmp(test, "failure") == 0 || strcmp(test, "info") == 0 || strcmp(test, "empty") == 0 ||
         strcmp(test, "pending") == 0)) {
        return (void *) mock_error_get;
    }
    if (test != NULL && strcmp(test, "pending_stmt") == 0 && strcmp(name, "OCIStmtExecute") == 0) {
        real_stmt_execute = (int (*)(void *, void *, void *, unsigned int, unsigned int, void *,
                                     void *, unsigned int)) real_dlsym(handle, name);
        return (void *) mock_stmt_execute;
    }
    if (test != NULL &&
        (strcmp(test, "pending") == 0 || strcmp(test, "pending_stmt") == 0 ||
         strcmp(test, "break_error") == 0 || strcmp(test, "reset_error") == 0)) {
        if (strcmp(name, "OCIBreak") == 0) {
            return (void *) mock_break;
        }
        if (strcmp(name, "OCIReset") == 0) {
            return (void *) mock_reset;
        }
    }
    return real_dlsym(handle, name);
}
