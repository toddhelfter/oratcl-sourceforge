/* Linux/glibc test shim: override only the OCIPing lookup and its diagnostics. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int break_completed;
static int operation_drained;
static int reset_calls;
static int recovery_ping_calls;
static int diagnostic_code;
static int (*real_attr_set)(void *, unsigned int, void *, unsigned int, unsigned int, void *);

static int
mock_attr_set(void *handle, unsigned int type, void *value, unsigned int length,
              unsigned int attribute, void *err)
{
    if (attribute == 367) {
        return -1;
    }
    return real_attr_set(handle, type, value, length, attribute, err);
}

static int
mock_ping(void *svc, void *err, unsigned int mode)
{
    const char *test = getenv("ORATCL_PING_MOCK");

    (void) svc;
    (void) err;
    (void) mode;
    if (strncmp(test, "recovery_", 9) == 0) {
        if (!break_completed) {
            return -3123;
        }
        if (!operation_drained) {
            operation_drained = 1;
            diagnostic_code = strcmp(test, "recovery_other_drain") == 0 ? 3135 : 1013;
            return -1;
        }
        if (strcmp(test, "recovery_other_reset") == 0 ||
            strcmp(test, "recovery_other_drain") == 0) {
            return -2;
        }
        if (recovery_ping_calls++ == 0) {
            return -3123;
        }
        diagnostic_code = 3135;
        return strcmp(test, "recovery_ping_fail") == 0 ? -1 : 0;
    }
    if (break_completed) {
        operation_drained = 1;
    }
    if (strcmp(test, "invalid") == 0) {
        return -2;
    }
    if (strcmp(test, "success") == 0) {
        return 0;
    }
    if (break_completed && (strcmp(test, "pending") == 0 || strcmp(test, "reset_error") == 0 ||
                            strcmp(test, "drain_error") == 0 ||
                            strcmp(test, "drain_reset_error") == 0)) {
        return -1;
    }
    if (strcmp(test, "pending") == 0 || strcmp(test, "break_error") == 0 ||
        strcmp(test, "reset_error") == 0 || strcmp(test, "drain_error") == 0 ||
        strcmp(test, "drain_reset_error") == 0) {
        return -3123;
    }
    return strcmp(test, "info") == 0 ? 1 : -1;
}

static int (*real_stmt_execute)(void *, void *, void *, unsigned int, unsigned int, void *, void *,
                                unsigned int);
static int track_execute_once;
static int execute_completed;

static int
mock_stmt_execute(void *svc, void *stmt, void *err, unsigned int iters, unsigned int rowoff,
                  void *snapin, void *snapout, unsigned int mode)
{
    int rc;

    if (strcmp(getenv("ORATCL_PING_MOCK"), "pending_stmt") == 0 ||
        strcmp(getenv("ORATCL_PING_MOCK"), "stmt_drain_error") == 0 ||
        strcmp(getenv("ORATCL_PING_MOCK"), "recovery_stmt") == 0 ||
        strcmp(getenv("ORATCL_PING_MOCK"), "recovery_missing") == 0) {
        if (break_completed) {
            operation_drained = 1;
            diagnostic_code = 1013;
        }
        return break_completed ? -1 : -3123;
    }
    if (track_execute_once && execute_completed) {
        return -2;
    }
    rc = real_stmt_execute(svc, stmt, err, iters, rowoff, snapin, snapout, mode);
    if (track_execute_once && rc != -3123) {
        execute_completed = 1;
    }
    return rc;
}

static int
mock_transaction(void *svc, void *err, unsigned int flags)
{
    (void) svc;
    (void) err;
    (void) flags;
    return strcmp(getenv("ORATCL_PING_MOCK"), "success") == 0 ? 0 : -3123;
}

static int
mock_server_release(void *svc, void *err, unsigned char *buffer, unsigned int size,
                    unsigned char handle_type, unsigned int *release, unsigned int mode)
{
    static int calls;
    static unsigned char *first_buffer;
    static unsigned int *first_release;

    (void) svc;
    (void) err;
    (void) size;
    (void) handle_type;
    (void) mode;
    if (calls++ == 0) {
        first_buffer = buffer;
        first_release = release;
        return -1;
    }
    if (buffer != first_buffer || release != first_release) {
        return -2;
    }
    *release = 0;
    return 0;
}

static int
mock_break(void *handle, void *err)
{
    (void) handle;
    (void) err;
    if (strcmp(getenv("ORATCL_PING_MOCK"), "break_error") == 0 || break_completed) {
        return -2;
    }
    break_completed = 1;
    return 0;
}

static int
mock_reset(void *handle, void *err)
{
    const char *test = getenv("ORATCL_PING_MOCK");

    (void) handle;
    (void) err;
    if (strncmp(test, "recovery_", 9) == 0) {
        reset_calls++;
        if (reset_calls == 1) {
            diagnostic_code = strcmp(test, "recovery_other_reset") == 0 ? 3135 : 1013;
            return -1;
        }
        if (recovery_ping_calls < 2) {
            return -2;
        }
        diagnostic_code = 3135;
        return strcmp(test, "recovery_reset_fail") == 0 ? -1 : 0;
    }
    return !operation_drained || strcmp(test, "reset_error") == 0 ||
                   strcmp(test, "drain_reset_error") == 0 ? -2 : 0;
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
    *code = strncmp(test, "recovery_", 9) == 0 ? diagnostic_code
            : break_completed && strcmp(test, "drain_error") != 0 &&
                    strcmp(test, "drain_reset_error") != 0 &&
                    strcmp(test, "stmt_drain_error") != 0    ? 1013
            : strcmp(test, "info") == 0              ? 24344
            : strcmp(test, "release_pending") == 0 ? 3123
            : strcmp(test, "release_error") == 0   ? 1234
                                                   : 3135;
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
        return strcmp(test, "missing") == 0 || strcmp(test, "recovery_missing") == 0
                   ? NULL
                   : (void *) mock_ping;
    }
    if (test != NULL && strcmp(name, "OCIErrorGet") == 0 &&
        (strncmp(test, "recovery_", 9) == 0 ||
         strcmp(test, "failure") == 0 || strcmp(test, "info") == 0 || strcmp(test, "empty") == 0 ||
         strcmp(test, "pending") == 0 || strcmp(test, "pending_stmt") == 0 ||
         strcmp(test, "stmt_drain_error") == 0 ||
         strcmp(test, "reset_error") == 0 || strcmp(test, "drain_error") == 0 ||
         strcmp(test, "drain_reset_error") == 0 || strcmp(test, "trace_error") == 0 ||
         strcmp(test, "release_pending") == 0 || strcmp(test, "release_error") == 0)) {
        return (void *) mock_error_get;
    }
    if (test != NULL && strcmp(test, "trace_error") == 0 && strcmp(name, "OCIAttrSet") == 0) {
        real_attr_set =
            (int (*)(void *, unsigned int, void *, unsigned int, unsigned int, void *))
                real_dlsym(handle, name);
        return (void *) mock_attr_set;
    }
    if (test != NULL && (strcmp(test, "release_pending") == 0 ||
                         strcmp(test, "release_error") == 0) &&
        strcmp(name, "OCIServerRelease2") == 0) {
        return (void *) mock_server_release;
    }
    if (test != NULL &&
        (strcmp(test, "pending_stmt") == 0 || strcmp(test, "stmt_drain_error") == 0 ||
         strcmp(test, "commit_once") == 0 || strcmp(test, "recovery_stmt") == 0 ||
         strcmp(test, "recovery_missing") == 0) &&
        strcmp(name, "OCIStmtExecute") == 0) {
        track_execute_once = strcmp(test, "commit_once") == 0;
        real_stmt_execute = (int (*)(void *, void *, void *, unsigned int, unsigned int, void *,
                                     void *, unsigned int)) real_dlsym(handle, name);
        return (void *) mock_stmt_execute;
    }
    if (test != NULL &&
        ((strcmp(test, "commit_once") == 0 && strcmp(name, "OCITransCommit") == 0) ||
         (strcmp(test, "pending_rollback") == 0 && strcmp(name, "OCITransRollback") == 0))) {
        return (void *) mock_transaction;
    }
    if (test != NULL &&
        (strncmp(test, "recovery_", 9) == 0 ||
         strcmp(test, "pending") == 0 || strcmp(test, "pending_stmt") == 0 ||
         strcmp(test, "stmt_drain_error") == 0 ||
         strcmp(test, "break_error") == 0 || strcmp(test, "reset_error") == 0 ||
         strcmp(test, "drain_error") == 0 || strcmp(test, "drain_reset_error") == 0)) {
        if (strcmp(name, "OCIBreak") == 0) {
            return (void *) mock_break;
        }
        if (strcmp(name, "OCIReset") == 0) {
            return (void *) mock_reset;
        }
    }
    return real_dlsym(handle, name);
}
