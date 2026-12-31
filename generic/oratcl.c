/*
 * oratcl.c
 *
 * Oracle interface to Tcl
 *
 * Copyright 2017 Todd M. Helfter
 *
 * See the file "license.terms" for information on usage and redistribution
 * of this file, and for a DISCLAIMER OF ALL WARRANTIES.
 *
 */

#if defined(WIN32) || defined(_WIN32)
#ifndef __WIN32__
#define __WIN32__
#endif
#endif

#if defined(__WIN32__)
#include <windows.h>
#endif

#include "oratclInt.h"
#include "oratcl.h"
#include <tcl.h>
#include <fcntl.h>
#include <sys/stat.h>

#ifdef NO_STRING_H
#include <strings.h>
#else
#include <string.h>
#endif

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef __WIN32__
#undef TCL_STORAGE_CLASS
#define TCL_STORAGE_CLASS DLLEXPORT

EXTERN int Oratcl_Init(Tcl_Interp *interp);

BOOL APIENTRY
DllEntryPoint(HINSTANCE hInst, DWORD reason, LPVOID reserved)
/* hInst Library instance handle. */
/* reason Reason this function is being called. */
/* reserved Not used. */
{
    (void) hInst;
    (void) reason;
    (void) reserved;
    return TRUE;
}

#define DLOPEN(libname, flags) LoadLibrary(libname)
#define DLCLOSE(path) ((void) FreeLibrary((HMODULE) (path)))
#define DLSYM(handle, symbol, proc, type)                                                          \
    ((proc) = (type) GetProcAddress((HINSTANCE) (handle), (symbol)))

#else /* __WIN32__ */

#if defined(__hpux)

/* HPUX requires shl_* routines */
#include <dl.h>
#define HMODULE shl_t
#define DLOPEN(libname, flags) shl_load(libname, BIND_DEFERRED | BIND_VERBOSE | DYNAMIC_PATH, 0L)
#define DLCLOSE(path) shl_unload((shl_t) (path))
#define DLERROR ""
#define DLSYM(handle, symbol, proc, type)                                                          \
    if (shl_findsym(&(handle), (symbol), (short) TYPE_PROCEDURE, (void *) &(proc)) != 0) {         \
        (proc) = NULL;                                                                             \
    }

#else /* __hpux */

#include <dlfcn.h>
#define HMODULE void *
#define DLOPEN dlopen
#define DLCLOSE dlclose
#define DLERROR dlerror()
#define DLSYM(handle, symbol, proc, type) ((proc) = (type) dlsym((handle), (symbol)))

#endif /* __hpux */

#endif /* __WIN32__ */

#include "oratclTypes.h"

/*
 * prefix is used to identify handles
 * login handles are:  prefix , login index                     e.g. oratcl0
 * statement handles are:  login handle , '.', statement index  e.g. oratcl0.0
 */

#include "oratclExtern.h"

extern int Oratcl_Init(Tcl_Interp *interp);
extern int Oralob_Init(Tcl_Interp *interp);
extern int Oralong_Init(Tcl_Interp *interp);

/*
 * Definitions of the Oracle function vectors. Taken from
 * oratclTypes.h which now only declares the variables, avoiding
 * multiple definitions.
 */

OCIENVCREATE OCI_EnvCreate;
OCIENVNLSCREATE OCI_EnvNlsCreate;
OCIINITIALIZE OCI_Initialize;
OCIENVINIT OCI_EnvInit;
OCIHANDLEALLOC OCI_HandleAlloc;
OCIHANDLEFREE OCI_HandleFree;
OCIDESCRIPTORALLOC OCI_DescriptorAlloc;
OCIDESCRIPTORFREE OCI_DescriptorFree;
OCIATTRGET OCI_AttrGet;
OCIATTRSET OCI_AttrSet;
OCISERVERATTACH OCI_ServerAttach;
OCISERVERDETACH OCI_ServerDetach;
OCISESSIONBEGIN OCI_SessionBegin;
OCISESSIONEND OCI_SessionEnd;
OCIERRORGET OCI_ErrorGet;
OCITRANSCOMMIT OCI_TransCommit;
OCIPING OCI_Ping;
OCITRANSROLLBACK OCI_TransRollback;
OCITERMINATE OCI_Terminate;
OCISERVERVERSION OCI_ServerVersion;
OCISERVERRELEASE OCI_ServerRelease;
OCISERVERRELEASE2 OCI_ServerRelease2;
OCICLIENTVERSION OCI_ClientVersion;
OCISTMTPREPARE OCI_StmtPrepare;
OCISTMTGETBINDINFO OCI_StmtGetBindInfo;
OCISTMTGETPIECEINFO OCI_StmtGetPieceInfo;
OCISTMTSETPIECEINFO OCI_StmtSetPieceInfo;
OCISTMTEXECUTE OCI_StmtExecute;
OCISTMTFETCH OCI_StmtFetch;
OCIDESCRIBEANY OCI_DescribeAny;
OCIPARAMGET OCI_ParamGet;
OCIPARAMSET OCI_ParamSet;
OCIBREAK OCI_Break;
OCIRESET OCI_Reset;
OCIDEFINEBYPOS OCI_DefineByPos;
OCIBINDBYNAME OCI_BindByName;
OCILOBREAD OCI_LobRead;
OCILOBGETLENGTH OCI_LobGetLength;
OCILOBREAD2 OCI_LobRead2;
OCILOBGETLENGTH2 OCI_LobGetLength2;
OCIBINDDYNAMIC OCI_BindDynamic;
OCINLSGETINFO OCI_NlsGetInfo;
OCINLSNUMERICINFOGET OCI_NlsNumericInfoGet;

/*
 *----------------------------------------------------------------------
 * Oratcl_ErrorMsg
 *    This procedure generates a Oratcl error message in interpreter.
 *
 * Results: None
 *
 * Side effects:
 *      An error message is generated in interp's result object to
 *      indicate that a command was invoked that resulted in an error.
 *      The message has the form
 *              "obj0 msg0 obj1 msg1"
 *
 *----------------------------------------------------------------------
 */

void
Oratcl_ErrorMsg(Tcl_Interp *interp, Tcl_Obj *obj0, const char *msg0, Tcl_Obj *obj1,
                const char *msg1)
{
    Tcl_Obj *newPtr;

    newPtr = Tcl_NewObj();
    if (obj0) {
        Tcl_AppendObjToObj(newPtr, obj0);
    }
    if (msg0) {
        Tcl_AppendToObj(newPtr, msg0, -1);
    }
    if (obj1) {
        Tcl_AppendObjToObj(newPtr, obj1);
    }
    if (msg1) {
        Tcl_AppendToObj(newPtr, msg1, -1);
    }
    Tcl_SetObjResult(interp, newPtr);
}

/*
 *----------------------------------------------------------------------
 * Oratcl_Delete --
 *   close any handles left open when an interpreter is deleted
 *----------------------------------------------------------------------
 */

void
Oratcl_Delete(ClientData clientData, Tcl_Interp *interp)
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *entryPtr;
    Tcl_HashSearch srch;

    (void) interp;

    if (OratclStatePtr == NULL) {
        return;
    }

    if (OratclStatePtr->logHash != NULL) {
        for (entryPtr = Tcl_FirstHashEntry(OratclStatePtr->logHash, &srch); entryPtr != NULL;
             entryPtr = Tcl_NextHashEntry(&srch)) {
            OratclLogs *LogPtr = (OratclLogs *) Tcl_GetHashValue(entryPtr);
            sword rc;
            int cancelled = 0;
            int pingFailed = 0;

            if (LogPtr->pending_op == ORATCL_PENDING_NONE && !LogPtr->reset_required &&
                !LogPtr->async_active) {
                continue;
            }
            if (LogPtr->async_active) {
                fprintf(stderr, "Oratcl: retaining an active connection during interpreter "
                                "deletion\n");
                LogPtr->pending_op = ORATCL_PENDING_ABANDONED;
                continue;
            }
            do {
                rc = LogPtr->reset_required ? OCI_SUCCESS : OCI_Break(LogPtr->svchp, LogPtr->errhp);
                if (rc == OCI_STILL_EXECUTING) {
                    Tcl_Sleep(1);
                }
            } while (rc == OCI_STILL_EXECUTING);
            if (rc == OCI_SUCCESS) {
                if (!LogPtr->reset_required) {
                    LogPtr->reset_required = 1;
                    LogPtr->cancel_drained = 0;
                }
                if (!LogPtr->cancel_drained) {
                    rc = Oratcl_AsyncDrain(LogPtr);
                    cancelled = Oratcl_AsyncErrorCode(LogPtr, rc) == 1013;
                    if (rc == OCI_SUCCESS || rc == OCI_SUCCESS_WITH_INFO || rc == OCI_NO_DATA ||
                        rc == OCI_ERROR) {
                        LogPtr->cancel_drained = 1;
                        rc = OCI_SUCCESS;
                    }
                }
            }
            if (rc == OCI_SUCCESS) {
                rc = Oratcl_AsyncReset(LogPtr, cancelled, &pingFailed);
            }
            if (rc != OCI_SUCCESS) {
                fprintf(stderr,
                        "Oratcl: cannot cancel an asynchronous operation%s during "
                        "interpreter deletion (OCI status %d); retaining the connection\n",
                        pingFailed ? " (recovery ping failed)" : "", (int) rc);
                LogPtr->pending_op = ORATCL_PENDING_ABANDONED;
            } else {
                LogPtr->pending_op = ORATCL_PENDING_NONE;
                LogPtr->pending_stm = NULL;
            }
        }
    }

    /* Close all open statement handles. */
    if (OratclStatePtr->stmHash != NULL) {
        while ((entryPtr = Tcl_FirstHashEntry(OratclStatePtr->stmHash, &srch)) != NULL) {
            OratclStms *StmPtr = (OratclStms *) Tcl_GetHashValue(entryPtr);
            OratclLogs *LogPtr = (OratclLogs *) Tcl_GetHashValue(StmPtr->logHashPtr);

            if (LogPtr->pending_op != ORATCL_PENDING_ABANDONED) {
                Oratcl_StmFree(StmPtr);
            }
            Tcl_DeleteHashEntry(entryPtr);
        }

        Tcl_DeleteHashTable(OratclStatePtr->stmHash);
        ckfree((char *) OratclStatePtr->stmHash);
        OratclStatePtr->stmHash = NULL;
    }

    /* Close all open logon handles. */
    if (OratclStatePtr->logHash != NULL) {
        while ((entryPtr = Tcl_FirstHashEntry(OratclStatePtr->logHash, &srch)) != NULL) {
            OratclLogs *LogPtr = (OratclLogs *) Tcl_GetHashValue(entryPtr);

            if (LogPtr->pending_op != ORATCL_PENDING_ABANDONED) {
                sword rc;

                ORATCL_OCI_WAIT(
                    LogPtr, rc,
                    OCI_SessionEnd(LogPtr->svchp, LogPtr->errhp, LogPtr->usrhp, OCI_DEFAULT));
                if (rc != OCI_SUCCESS && rc != OCI_SUCCESS_WITH_INFO) {
                    fprintf(stderr,
                            "Oratcl: session end failed during interpreter deletion "
                            "(OCI status %d)\n",
                            (int) rc);
                }
                ORATCL_OCI_WAIT(LogPtr, rc,
                                OCI_ServerDetach(LogPtr->srvhp, LogPtr->errhp, (ub4) OCI_DEFAULT));
                if (rc != OCI_SUCCESS && rc != OCI_SUCCESS_WITH_INFO) {
                    fprintf(stderr,
                            "Oratcl: server detach failed during interpreter deletion "
                            "(OCI status %d)\n",
                            (int) rc);
                }
                Oratcl_LogFree(LogPtr);
            }
            Tcl_DeleteHashEntry(entryPtr);
        }

        Tcl_DeleteHashTable(OratclStatePtr->logHash);
        ckfree((char *) OratclStatePtr->logHash);
        OratclStatePtr->logHash = NULL;
    }

    ckfree((char *) OratclStatePtr);
}

#ifndef __WIN32__

/*
 * Oratcl_TryLoad --
 *    Try to load one candidate for the Oracle client library. On failure the
 *    path and the loader's complaint are added to tried, for the error message.
 */

static HMODULE
Oratcl_TryLoad(const char *path, Tcl_DString *tried)
{
    HMODULE handle = DLOPEN(path, RTLD_NOW | RTLD_GLOBAL);

    if (handle == NULL) {
        const char *err = DLERROR;

        Tcl_DStringAppend(tried, "\n    ", -1);
        Tcl_DStringAppend(tried, path, -1);
        Tcl_DStringAppend(tried, ": ", -1);
        Tcl_DStringAppend(tried, (err != NULL && *err != '\0') ? err : "cannot open", -1);
    }
    return handle;
}

/*
 * Oratcl_OpenClient --
 *    Load the Oracle client library: env(ORACLE_LIBRARY) if it is set (and
 *    nothing else is tried then), otherwise $env(ORACLE_HOME)/lib/libclntsh and
 *    $env(ORACLE_HOME)/libclntsh (the Instant Client layout), and finally
 *    libclntsh from the system's library search path.
 */

static HMODULE
Oratcl_OpenClient(Tcl_Interp *interp)
{
    const char *lib = Tcl_GetVar2(interp, "env", "ORACLE_LIBRARY", TCL_GLOBAL_ONLY);
    const char *home = Tcl_GetVar2(interp, "env", "ORACLE_HOME", TCL_GLOBAL_ONLY);
    Tcl_DString tried;
    HMODULE handle = NULL;

    Tcl_DStringInit(&tried);

    if (lib != NULL) {
        handle = Oratcl_TryLoad(lib, &tried);
    } else {
        static const char *const subdirs[] = {"/lib/libclntsh" SHLIB_SUFFIX,
                                              "/libclntsh" SHLIB_SUFFIX, NULL};
        int i;

        for (i = 0; home != NULL && subdirs[i] != NULL && handle == NULL; i++) {
            Tcl_DString path;

            Tcl_DStringInit(&path);
            Tcl_DStringAppend(&path, home, -1);
            Tcl_DStringAppend(&path, subdirs[i], -1);
            handle = Oratcl_TryLoad(Tcl_DStringValue(&path), &tried);
            Tcl_DStringFree(&path);
        }
        if (handle == NULL) {
            handle = Oratcl_TryLoad("libclntsh" SHLIB_SUFFIX, &tried);
        }
    }

    if (handle == NULL) {
        Tcl_SetObjResult(interp,
                         Tcl_ObjPrintf("Oratcl: cannot load the Oracle client library; set "
                                       "ORACLE_LIBRARY to its full path, or ORACLE_HOME to the "
                                       "Oracle or Instant Client directory. Tried:%s",
                                       Tcl_DStringValue(&tried)));
    }
    Tcl_DStringFree(&tried);
    return handle;
}

#else /* __WIN32__ */

static HMODULE
Oratcl_OpenClient(Tcl_Interp *interp)
{
    HMODULE handle = LoadLibrary(TEXT("OCI.DLL"));

    if (handle == NULL || handle == INVALID_HANDLE_VALUE) {
        Tcl_SetObjResult(interp,
                         Tcl_ObjPrintf("Oratcl: cannot load OCI.DLL (Windows error %lu); put the "
                                       "directory of the Oracle client on the PATH",
                                       (unsigned long) GetLastError()));
        return NULL;
    }
    return handle;
}

#endif /* __WIN32__ */

/* Look up the OCI functions in the client library. */
static void
Oratcl_LoadSymbols(HMODULE handle)
{
    DLSYM(handle, "OCIEnvCreate", OCI_EnvCreate, OCIENVCREATE);
    DLSYM(handle, "OCIEnvNlsCreate", OCI_EnvNlsCreate, OCIENVNLSCREATE);
    DLSYM(handle, "OCIInitialize", OCI_Initialize, OCIINITIALIZE);
    DLSYM(handle, "OCIEnvInit", OCI_EnvInit, OCIENVINIT);
    DLSYM(handle, "OCIHandleAlloc", OCI_HandleAlloc, OCIHANDLEALLOC);
    DLSYM(handle, "OCIHandleFree", OCI_HandleFree, OCIHANDLEFREE);
    DLSYM(handle, "OCIAttrGet", OCI_AttrGet, OCIATTRGET);
    DLSYM(handle, "OCIAttrSet", OCI_AttrSet, OCIATTRSET);
    DLSYM(handle, "OCIServerAttach", OCI_ServerAttach, OCISERVERATTACH);
    DLSYM(handle, "OCIServerDetach", OCI_ServerDetach, OCISERVERDETACH);
    DLSYM(handle, "OCISessionBegin", OCI_SessionBegin, OCISESSIONBEGIN);
    DLSYM(handle, "OCISessionEnd", OCI_SessionEnd, OCISESSIONEND);
    DLSYM(handle, "OCIErrorGet", OCI_ErrorGet, OCIERRORGET);
    DLSYM(handle, "OCITransCommit", OCI_TransCommit, OCITRANSCOMMIT);
    DLSYM(handle, "OCIPing", OCI_Ping, OCIPING);
    DLSYM(handle, "OCITransRollback", OCI_TransRollback, OCITRANSROLLBACK);
    DLSYM(handle, "OCIServerVersion", OCI_ServerVersion, OCISERVERVERSION);
    DLSYM(handle, "OCIServerRelease", OCI_ServerRelease, OCISERVERRELEASE);
    DLSYM(handle, "OCIServerRelease2", OCI_ServerRelease2, OCISERVERRELEASE2);
    DLSYM(handle, "OCIClientVersion", OCI_ClientVersion, OCICLIENTVERSION);
    DLSYM(handle, "OCITerminate", OCI_Terminate, OCITERMINATE);
    DLSYM(handle, "OCIParamGet", OCI_ParamGet, OCIPARAMGET);
    DLSYM(handle, "OCIParamSet", OCI_ParamSet, OCIPARAMSET);
    DLSYM(handle, "OCIDescribeAny", OCI_DescribeAny, OCIDESCRIBEANY);
    DLSYM(handle, "OCIBreak", OCI_Break, OCIBREAK);
    DLSYM(handle, "OCIReset", OCI_Reset, OCIRESET);
    DLSYM(handle, "OCIDefineByPos", OCI_DefineByPos, OCIDEFINEBYPOS);
    DLSYM(handle, "OCIBindByName", OCI_BindByName, OCIBINDBYNAME);
    DLSYM(handle, "OCIBindDynamic", OCI_BindDynamic, OCIBINDDYNAMIC);
    DLSYM(handle, "OCINlsGetInfo", OCI_NlsGetInfo, OCINLSGETINFO);
    DLSYM(handle, "OCINlsNumericInfoGet", OCI_NlsNumericInfoGet, OCINLSNUMERICINFOGET);
    DLSYM(handle, "OCIStmtPrepare", OCI_StmtPrepare, OCISTMTPREPARE);
    DLSYM(handle, "OCIStmtGetBindInfo", OCI_StmtGetBindInfo, OCISTMTGETBINDINFO);
    DLSYM(handle, "OCIStmtExecute", OCI_StmtExecute, OCISTMTEXECUTE);
    DLSYM(handle, "OCIStmtFetch", OCI_StmtFetch, OCISTMTFETCH);
    DLSYM(handle, "OCIStmtGetPieceInfo", OCI_StmtGetPieceInfo, OCISTMTGETPIECEINFO);
    DLSYM(handle, "OCIStmtSetPieceInfo", OCI_StmtSetPieceInfo, OCISTMTSETPIECEINFO);
    DLSYM(handle, "OCIDescriptorAlloc", OCI_DescriptorAlloc, OCIDESCRIPTORALLOC);
    DLSYM(handle, "OCIDescriptorFree", OCI_DescriptorFree, OCIDESCRIPTORFREE);
    DLSYM(handle, "OCILobRead", OCI_LobRead, OCILOBREAD);
    DLSYM(handle, "OCILobGetLength", OCI_LobGetLength, OCILOBGETLENGTH);
    DLSYM(handle, "OCILobRead2", OCI_LobRead2, OCILOBREAD2);
    DLSYM(handle, "OCILobGetLength2", OCI_LobGetLength2, OCILOBGETLENGTH2);
}

/*
 * Oratcl_MissingSymbol --
 *    The name of the first OCI function that Oratcl calls without checking it
 *    and that the client library did not provide, or NULL if there is none.
 *    OCIServerRelease2, OCIClientVersion, OCIPing, OCINlsGetInfo and OCINlsNumericInfoGet
 *    are optional (their callers check), and OCIInitialize, OCIEnvInit,
 *    OCITerminate and OCIParamSet are not used.
 */

static const char *
Oratcl_MissingSymbol(void)
{
    const struct {
        const char *name;
        const void *loaded;
    } required[] = {
        {"OCIEnvCreate", (const void *) OCI_EnvCreate},
        {"OCIEnvNlsCreate", (const void *) OCI_EnvNlsCreate},
        {"OCIHandleAlloc", (const void *) OCI_HandleAlloc},
        {"OCIHandleFree", (const void *) OCI_HandleFree},
        {"OCIDescriptorAlloc", (const void *) OCI_DescriptorAlloc},
        {"OCIDescriptorFree", (const void *) OCI_DescriptorFree},
        {"OCIAttrGet", (const void *) OCI_AttrGet},
        {"OCIAttrSet", (const void *) OCI_AttrSet},
        {"OCIServerAttach", (const void *) OCI_ServerAttach},
        {"OCIServerDetach", (const void *) OCI_ServerDetach},
        {"OCISessionBegin", (const void *) OCI_SessionBegin},
        {"OCISessionEnd", (const void *) OCI_SessionEnd},
        {"OCIErrorGet", (const void *) OCI_ErrorGet},
        {"OCITransCommit", (const void *) OCI_TransCommit},
        {"OCITransRollback", (const void *) OCI_TransRollback},
        {"OCIServerVersion", (const void *) OCI_ServerVersion},
        {"OCIServerRelease", (const void *) OCI_ServerRelease},
        {"OCIStmtPrepare", (const void *) OCI_StmtPrepare},
        {"OCIStmtGetBindInfo", (const void *) OCI_StmtGetBindInfo},
        {"OCIStmtExecute", (const void *) OCI_StmtExecute},
        {"OCIStmtFetch", (const void *) OCI_StmtFetch},
        {"OCIStmtGetPieceInfo", (const void *) OCI_StmtGetPieceInfo},
        {"OCIStmtSetPieceInfo", (const void *) OCI_StmtSetPieceInfo},
        {"OCIDescribeAny", (const void *) OCI_DescribeAny},
        {"OCIParamGet", (const void *) OCI_ParamGet},
        {"OCIBreak", (const void *) OCI_Break},
        {"OCIReset", (const void *) OCI_Reset},
        {"OCIDefineByPos", (const void *) OCI_DefineByPos},
        {"OCIBindByName", (const void *) OCI_BindByName},
        {"OCIBindDynamic", (const void *) OCI_BindDynamic},
        {"OCILobRead", (const void *) OCI_LobRead},
        {"OCILobGetLength", (const void *) OCI_LobGetLength},
        {"OCILobRead2", (const void *) OCI_LobRead2},
        {"OCILobGetLength2", (const void *) OCI_LobGetLength2},
    };
    size_t i;

    for (i = 0; i < sizeof(required) / sizeof(required[0]); i++) {
        if (required[i].loaded == NULL) {
            return required[i].name;
        }
    }
    return NULL;
}

int
Oratcl_AsyncReady(Tcl_Interp *interp, Tcl_Obj *cmdObj, OratclLogs *log, const OratclStms *stm,
                  int operation)
{
    if (!log->reset_required && !log->async_active &&
        (log->pending_op == ORATCL_PENDING_NONE ||
         (log->pending_op == operation && log->pending_stm == stm))) {
        return TCL_OK;
    }

    Tcl_SetObjResult(interp, Tcl_ObjPrintf("%s: another asynchronous operation is pending on this "
                                           "connection",
                                           Tcl_GetString(cmdObj)));
    Tcl_SetErrorCode(interp, "ORATCL", "ASYNC_BUSY", NULL);
    return TCL_ERROR;
}

typedef struct {
    OratclState *state;
    Tcl_ObjCmdProc *proc;
    int handleIndex;
} OratclCommandBinding;

static int
Oratcl_AsyncRetryMatches(Tcl_Interp *interp, const OratclLogs *log,
                         const OratclCommandBinding *binding, int objc, Tcl_Obj *const objv[])
{
    Tcl_Size savedc;
    Tcl_Obj **savedv;

    if (log->pending_args == NULL) {
        return TCL_OK;
    }
    if (log->pending_proc == binding->proc &&
        Tcl_ListObjGetElements(interp, log->pending_args, &savedc, &savedv) == TCL_OK &&
        savedc == objc - 1) {
        int i;

        for (i = 1; i < objc; i++) {
            Tcl_Size savedLength, length;
            const char *saved = Tcl_GetStringFromObj(savedv[i - 1], &savedLength);
            const char *current = Tcl_GetStringFromObj(objv[i], &length);

            if (savedLength != length || memcmp(saved, current, (size_t) length) != 0) {
                break;
            }
        }
        if (i == objc) {
            return TCL_OK;
        }
    }

    Tcl_SetObjResult(interp,
                     Tcl_ObjPrintf("%s: retry the pending asynchronous command with the same "
                                   "arguments",
                                   Tcl_GetString(objv[0])));
    Tcl_SetErrorCode(interp, "ORATCL", "ASYNC_RETRY", NULL);
    return TCL_ERROR;
}

static int
Oratcl_Dispatch(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclCommandBinding *binding = (OratclCommandBinding *) clientData;
    OratclState *state = binding->state;
    OratclLogs *log = NULL;
    OratclStms *stm = NULL;
    Tcl_HashEntry *entry;
    Tcl_HashEntry *logEntry = NULL;
    Tcl_Obj *logKey = NULL;
    Tcl_ObjCmdProc *proc = binding->proc;
    int operation = ORATCL_PENDING_NONE;
    int trackPending = 0;
    int result;

    if (binding->proc == Oratcl_Client && objc >= 3) {
        Tcl_HashSearch search;

        for (entry = Tcl_FirstHashEntry(state->logHash, &search); entry != NULL;
             entry = Tcl_NextHashEntry(&search)) {
            log = (OratclLogs *) Tcl_GetHashValue(entry);
            if (Oratcl_AsyncReady(interp, objv[0], log, NULL, operation) != TCL_OK) {
                return TCL_ERROR;
            }
        }
    } else if (binding->handleIndex > 0 && objc > binding->handleIndex) {
        const char *handle = Tcl_GetString(objv[binding->handleIndex]);

        entry = Tcl_FindHashEntry(state->logHash, handle);
        if (entry != NULL) {
            logEntry = entry;
            log = (OratclLogs *) Tcl_GetHashValue(entry);
        } else {
            entry = Tcl_FindHashEntry(state->stmHash, handle);
            if (entry != NULL) {
                stm = (OratclStms *) Tcl_GetHashValue(entry);
                logEntry = stm->logHashPtr;
                log = (OratclLogs *) Tcl_GetHashValue(logEntry);
            }
        }

        if (binding->proc == Oratcl_Ping) {
            operation = ORATCL_PENDING_PING;
        } else if (binding->proc == Oratcl_Parse) {
            operation = ORATCL_PENDING_PARSE;
        } else if (binding->proc == Oratcl_Exec ||
                   (log != NULL && stm != NULL && log->pending_stm == stm &&
                    binding->proc == Oratcl_Bindexec && log->pending_op == ORATCL_PENDING_EXEC)) {
            operation = ORATCL_PENDING_EXEC;
        } else if (binding->proc == Oratcl_Fetch) {
            operation = ORATCL_PENDING_FETCH;
        } else if (binding->proc == Oratcl_Commit ||
                   (log != NULL && stm != NULL && log->pending_stm == stm &&
                    binding->proc == Oratcl_Sql && log->pending_op == ORATCL_PENDING_COMMIT)) {
            operation = ORATCL_PENDING_COMMIT;
        } else if (binding->proc == Oratcl_Roll) {
            operation = ORATCL_PENDING_ROLLBACK;
        } else if (log != NULL && stm != NULL && log->pending_stm == stm &&
                   (binding->proc == Oratcl_Sql || binding->proc == Oratcl_PLexec) &&
                   (log->pending_op == ORATCL_PENDING_PARSE ||
                    log->pending_op == ORATCL_PENDING_EXEC)) {
            operation = log->pending_op;
        }
        if (log != NULL && binding->proc != Oratcl_Message && binding->proc != Oratcl_Stm_List &&
            !(binding->proc == Oratcl_Break && !log->async_active) &&
            Oratcl_AsyncReady(interp, objv[0], log, stm, operation) != TCL_OK) {
            return TCL_ERROR;
        }
        trackPending = binding->proc == Oratcl_Ping || binding->proc == Oratcl_Parse ||
                       binding->proc == Oratcl_Exec || binding->proc == Oratcl_Fetch ||
                       binding->proc == Oratcl_Commit || binding->proc == Oratcl_Roll ||
                       binding->proc == Oratcl_Sql || binding->proc == Oratcl_PLexec ||
                       binding->proc == Oratcl_Bindexec;
        if (log != NULL && log->pending_args != NULL && log->pending_op == ORATCL_PENDING_NONE &&
            !log->async_active && !log->reset_required) {
            Tcl_DecrRefCount(log->pending_args);
            log->pending_args = NULL;
            log->pending_proc = NULL;
        }
        if (log != NULL && trackPending &&
            Oratcl_AsyncRetryMatches(interp, log, binding, objc, objv) != TCL_OK) {
            return TCL_ERROR;
        }
    }

    if (logEntry != NULL && (trackPending || proc == Oratcl_Break)) {
        logKey = Tcl_NewStringObj(Tcl_GetHashKey(state->logHash, logEntry), -1);
        Tcl_IncrRefCount(logKey);
    }
    Tcl_Preserve(interp);
    result = proc((ClientData) state, interp, objc, objv);
    log = NULL;
    if (logKey != NULL && !Tcl_InterpDeleted(interp)) {
        entry = Tcl_FindHashEntry(state->logHash, Tcl_GetString(logKey));
        if (entry != NULL) {
            log = (OratclLogs *) Tcl_GetHashValue(entry);
        }
    }
    if (log != NULL) {
        if (log->pending_op == ORATCL_PENDING_NONE && !log->reset_required) {
            if (log->pending_args != NULL) {
                Tcl_DecrRefCount(log->pending_args);
                log->pending_args = NULL;
                log->pending_proc = NULL;
            }
        } else if (trackPending && log->pending_args == NULL) {
            log->pending_args = Tcl_NewListObj(objc - 1, objv + 1);
            Tcl_IncrRefCount(log->pending_args);
            log->pending_proc = proc;
        }
    }
    if (logKey != NULL) {
        Tcl_DecrRefCount(logKey);
    }
    Tcl_Release(interp);
    return result;
}

static void
Oratcl_DeleteBinding(ClientData clientData)
{
    ckfree((char *) clientData);
}

/* The Tcl commands, each created with the interpreter's OratclState as its clientData. */
static const struct {
    const char *name;
    Tcl_ObjCmdProc *proc;
} oratclCommands[] = {{"oralogon", Oratcl_Logon},
                      {"oralogoff", Oratcl_Logoff},
                      {"oracommit", Oratcl_Commit},
                      {"oraping", Oratcl_Ping},
                      {"oraroll", Oratcl_Roll},
                      {"oraautocom", Oratcl_Autocom},
                      {"orainfo", Oratcl_Info},
                      {"oramsg", Oratcl_Message},
                      {"oradesc", Oratcl_Describe},
                      {"oraldalist", Oratcl_Lda_List},
                      {"oraopen", Oratcl_Open},
                      {"oraclose", Oratcl_Close},
                      {"orasql", Oratcl_Sql},
                      {"oracols", Oratcl_Cols},
                      {"orabindexec", Oratcl_Bindexec},
                      {"oraplexec", Oratcl_PLexec},
                      {"orastmlist", Oratcl_Stm_List},
                      {"oraconfig", Oratcl_Config},
                      {"oraclient", Oratcl_Client},
                      {"::oratcl::longread", Oratcl_LongRead},
                      {"::oratcl::longwrite", Oratcl_LongWrite},
                      {"oraparse", Oratcl_Parse},
                      {"::oratcl::oraparse", Oratcl_Parse},
                      {"orabind", Oratcl_Bind},
                      {"::oratcl::orabind", Oratcl_Bind},
                      {"oraexec", Oratcl_Exec},
                      {"::oratcl::oraexec", Oratcl_Exec},
                      {"orafetch", Oratcl_Fetch},
                      {"::oratcl::orafetch", Oratcl_Fetch},
                      {"orabreak", Oratcl_Break},
                      {"::oratcl::orabreak", Oratcl_Break},
                      {"oralob2", Oratcl_Lob2}};

/* the OCI return codes and TAF failover constants, available to scripts in ::oratcl::codes */
static const struct {
    const char *name;
    const char *value;
} oratclCodes[] = {{"OCI_SUCCESS", STR_OCI_SUCCESS},
                   {"OCI_SUCCESS_WITH_INFO", STR_OCI_SUCCESS_WITH_INFO},
                   {"OCI_ERROR", STR_OCI_ERROR},
                   {"OCI_INVALID_HANDLE", STR_OCI_INVALID_HANDLE},
                   {"OCI_STILL_EXECUTING", STR_OCI_STILL_EXECUTING},
                   {"OCI_NO_DATA", STR_OCI_NO_DATA},
                   {"OCI_NEED_DATA", STR_OCI_NEED_DATA},
                   {"OCI_FO_END", STR_OCI_FO_END},
                   {"OCI_FO_ABORT", STR_OCI_FO_ABORT},
                   {"OCI_FO_REAUTH", STR_OCI_FO_REAUTH},
                   {"OCI_FO_BEGIN", STR_OCI_FO_BEGIN},
                   {"OCI_FO_ERROR", STR_OCI_FO_ERROR},
                   {"OCI_FO_NONE", STR_OCI_FO_NONE},
                   {"OCI_FO_SESSION", STR_OCI_FO_SESSION},
                   {"OCI_FO_SELECT", STR_OCI_FO_SELECT},
                   {"OCI_FO_TXNAL", STR_OCI_FO_TXNAL},
                   {"OCI_FO_RETRY", STR_OCI_FO_RETRY}};

/*
 * Oratcl_LoadClient --
 *    Load the Oracle client library and fill in the OCI_* function table, once
 *    per process. The table is shared by every interpreter and thread, so it
 *    must not be rewritten while another thread is calling through it: the
 *    first interpreter to get here does the work under the mutex, and every
 *    later one (on any thread) only finds the flag set. The library stays
 *    loaded for the life of the process. A failure is not remembered, so a
 *    later interpreter can try again (after ORACLE_HOME was corrected, say);
 *    nothing uses the table until a load succeeds.
 */

TCL_DECLARE_MUTEX(clientLoadMutex)
static int clientLoaded = 0;

static int
Oratcl_LoadClient(Tcl_Interp *interp)
{
    int result = TCL_OK;

    Tcl_MutexLock(&clientLoadMutex);
    if (!clientLoaded) {
        HMODULE handle = Oratcl_OpenClient(interp);

        if (handle == NULL) {
            result = TCL_ERROR;
        } else {
            const char *missing;

            Oratcl_LoadSymbols(handle);
            missing = Oratcl_MissingSymbol();
            if (missing != NULL) {
                DLCLOSE(handle);
                Tcl_SetObjResult(interp,
                                 Tcl_ObjPrintf("Oratcl: the Oracle client library does not provide "
                                               "%s; Oratcl needs an Oracle 10g or later client",
                                               missing));
                result = TCL_ERROR;
            } else {
                clientLoaded = 1;
            }
        }
    }
    Tcl_MutexUnlock(&clientLoadMutex);
    return result;
}

/*
 *----------------------------------------------------------------------
 * Oratcl_Init --
 *   perform all initialization for the Oracle - Tcl interface.
 *   adds additional commands to interp, creates message array
 *
 *   a call to Oratcl_Init should exist in Tcl_CreateInterp or
 *   Tcl_CreateExtendedInterp.
 *----------------------------------------------------------------------
 */

int
Oratcl_Init(Tcl_Interp *interp)
{
    OratclState *OratclStatePtr;
    size_t i;

    if (Tcl_InitStubs(interp, "9.0", 0) == NULL) {
        return TCL_ERROR;
    }

    if (Oratcl_LoadClient(interp) != TCL_OK) {
        return TCL_ERROR;
    }

    OratclStatePtr = (OratclState *) ckalloc(sizeof(OratclState));

    OratclStatePtr->logHash = (Tcl_HashTable *) ckalloc(sizeof(Tcl_HashTable));
    Tcl_InitHashTable(OratclStatePtr->logHash, TCL_STRING_KEYS);
    OratclStatePtr->logid = -1;

    OratclStatePtr->stmHash = (Tcl_HashTable *) ckalloc(sizeof(Tcl_HashTable));
    Tcl_InitHashTable(OratclStatePtr->stmHash, TCL_STRING_KEYS);
    OratclStatePtr->stmid = -1;

    /* clean up handles left open on interpreter deletion */
    Tcl_CallWhenDeleted(interp, (Tcl_InterpDeleteProc *) Oratcl_Delete,
                        (ClientData) OratclStatePtr);

    for (i = 0; i < sizeof(oratclCommands) / sizeof(oratclCommands[0]); i++) {
        OratclCommandBinding *binding = (OratclCommandBinding *) ckalloc(sizeof(*binding));

        binding->state = OratclStatePtr;
        binding->proc = oratclCommands[i].proc;
        binding->handleIndex = binding->proc == Oratcl_Logon || binding->proc == Oratcl_Client ||
                                       binding->proc == Oratcl_Lda_List
                                   ? 0
                               : binding->proc == Oratcl_Info || binding->proc == Oratcl_Lob2 ? 2
                                                                                              : 1;
        Tcl_CreateObjCommand(interp, oratclCommands[i].name, Oratcl_Dispatch, (ClientData) binding,
                             Oratcl_DeleteBinding);
    }

    /* set some OCI constants for ease of use */
    for (i = 0; i < sizeof(oratclCodes) / sizeof(oratclCodes[0]); i++) {
        if (Tcl_SetVar2(interp, "::oratcl::codes", oratclCodes[i].name, oratclCodes[i].value,
                        TCL_LEAVE_ERR_MSG) == NULL) {
            return TCL_ERROR;
        }
    }

    /* the oralob and oralong commands are Tcl procedures; they must evaluate */
    if (Oralob_Init(interp) != TCL_OK || Oralong_Init(interp) != TCL_OK) {
        return TCL_ERROR;
    }

    return Tcl_PkgProvide(interp, PACKAGE_NAME, PACKAGE_VERSION);
}

/*
 *----------------------------------------------------------------------
 * Oratcl_Checkerr
 *   set the oracle return code and error message
 *----------------------------------------------------------------------
 */

void
Oratcl_Checkerr(Tcl_Interp *interp, OCIError *errhp, sword rc, int flag, int *rcPtr,
                Tcl_DString *errPtr)
{
    char errstr[ORA_MSG_SIZE];
    sb4 errcode = 0;

    errstr[0] = '\0';

    switch (rc) {
    case OCI_SUCCESS_WITH_INFO:
    case OCI_NEED_DATA:
    case OCI_NO_DATA:
    case OCI_ERROR:
    case OCI_STILL_EXECUTING: {
        size_t len;

        OCI_ErrorGet((dvoid *) errhp, (ub4) 1, (text *) NULL, &errcode, (text *) errstr,
                     (ub4) ORA_MSG_SIZE, (ub4) OCI_HTYPE_ERROR);
        errstr[ORA_MSG_SIZE - 1] = '\0';

        /* remove the trailing newline of the Oracle message; there is none if it is empty */
        len = strlen(errstr);
        while (len > 0 && (errstr[len - 1] == '\n' || errstr[len - 1] == '\r')) {
            errstr[--len] = '\0';
        }
        break;
    }
    case OCI_SUCCESS:
    case OCI_INVALID_HANDLE:
    case OCI_CONTINUE:
        errcode = rc;
        break;
    default:
        strcpy(errstr, "Error - Unknown");
    }

    if (flag == 1) {
        Tcl_SetObjResult(interp, Tcl_NewStringObj(errstr, -1));
    }

    if (rcPtr) {
        *rcPtr = errcode;
    }

    if (errPtr) {
        Tcl_DStringAppend(errPtr, errstr, -1);
    }
}

/*
 *----------------------------------------------------------------------
 * Oratcl_ColAlloc
 *   return a new OratclCols with nulled pointers and zeroed fields
 *----------------------------------------------------------------------
 */

OratclCols *
Oratcl_ColAlloc(int fetchrows)
{
    OratclCols *ColPtr;
    size_t rows = fetchrows > 0 ? (size_t) fetchrows : 1;

    ColPtr = (OratclCols *) Tcl_AttemptAlloc(sizeof(OratclCols));
    if (ColPtr == NULL) {
        return NULL;
    }

    ColPtr->indp = (sb2 *) Tcl_AttemptAlloc(rows * sizeof(*ColPtr->indp));
    ColPtr->rlenp = (ub2 *) Tcl_AttemptAlloc(rows * sizeof(*ColPtr->rlenp));
    ColPtr->rcodep = (ub2 *) Tcl_AttemptAlloc(rows * sizeof(*ColPtr->rcodep));
    if (ColPtr->indp == NULL || ColPtr->rlenp == NULL || ColPtr->rcodep == NULL) {
        if (ColPtr->indp != NULL) {
            ckfree((char *) ColPtr->indp);
        }
        if (ColPtr->rlenp != NULL) {
            ckfree((char *) ColPtr->rlenp);
        }
        if (ColPtr->rcodep != NULL) {
            ckfree((char *) ColPtr->rcodep);
        }
        ckfree((char *) ColPtr);
        return NULL;
    }
    memset(ColPtr->indp, 0, rows * sizeof(*ColPtr->indp));
    memset(ColPtr->rlenp, 0, rows * sizeof(*ColPtr->rlenp));
    memset(ColPtr->rcodep, 0, rows * sizeof(*ColPtr->rcodep));

    ColPtr->next = NULL;
    ColPtr->column.typecode = 0;
    Tcl_DStringInit(&ColPtr->column.typename);
    ColPtr->column.size = 0;
    ColPtr->column.name = NULL;
    ColPtr->column.namesz = 0;
    ColPtr->column.prec = 0;
    ColPtr->column.scale = 0;
    ColPtr->column.nullok = 0;
    ColPtr->column.valuep = NULL;
    ColPtr->column.valuesz = 0;
    ColPtr->defnp = NULL;
    ColPtr->bindp = NULL;
    ColPtr->nFetchRows = (int) rows;
    ColPtr->bindPtr = NULL;
    ColPtr->array_values = NULL;
    ColPtr->array_count = 0;
    ColPtr->dty = SQLT_STR;
    return ColPtr;
}

/*
 *----------------------------------------------------------------------
 * Oratcl_ColFree
 *      free elements of OratclCols or list of OratclCols
 *----------------------------------------------------------------------
 */

void
Oratcl_ColFree(OratclCols *ColPtr)
{
    OratclCols *next;

    while (ColPtr != NULL) {
        next = ColPtr->next;

        if (ColPtr->array_values != NULL) {
            Tcl_DecrRefCount(ColPtr->array_values);
        }

        if (ColPtr->column.name != NULL) {
            ckfree((char *) ColPtr->column.name);
        }

        if (ColPtr->column.valuep != NULL) {

            /* if column is a LOB, the LobLocators have been stored in valuep */
            if ((ColPtr->dty == SQLT_CLOB) || (ColPtr->dty == SQLT_BLOB)) {
                OCILobLocator **slots = (OCILobLocator **) ColPtr->column.valuep;
                int nRow;

                for (nRow = 0; nRow < ColPtr->nFetchRows; nRow++) {
                    if (slots[nRow] != NULL) {
                        OCI_DescriptorFree((dvoid *) slots[nRow], (ub4) OCI_DTYPE_LOB);
                    }
                }
            }

            ckfree(ColPtr->column.valuep);
        }

        Tcl_DStringFree(&ColPtr->column.typename);

        if (ColPtr->indp) {
            ckfree((char *) ColPtr->indp);
        }

        if (ColPtr->rlenp) {
            ckfree((char *) ColPtr->rlenp);
        }

        if (ColPtr->rcodep) {
            ckfree((char *) ColPtr->rcodep);
        }

        ckfree((char *) ColPtr);
        ColPtr = next;
    }
}

/*
 *----------------------------------------------------------------------
 * Oratcl_Stmfree
 *      free elements of OratclStms
 *----------------------------------------------------------------------
 */

void
Oratcl_StmFree(OratclStms *StmPtr)
{
    if (StmPtr != NULL) {

        OCI_HandleFree((dvoid *) StmPtr->stmhp, (ub4) OCI_HTYPE_STMT);

        Oratcl_ColFree(StmPtr->col_list);
        Oratcl_ColFree(StmPtr->bind_list);
        Tcl_DecrRefCount(StmPtr->nullvalue);
        if (StmPtr->array_dml_errors != NULL) {
            Tcl_DecrRefCount(StmPtr->array_dml_errors);
        }
        Tcl_DStringFree(&StmPtr->ora_err);
        ckfree((char *) StmPtr);
    }
}

/*
 *----------------------------------------------------------------------
 * Oratcl_Logfree
 *      free elements of OratclLogs
 *----------------------------------------------------------------------
 */

void
Oratcl_LogFree(OratclLogs *LogPtr)
{
    if (LogPtr != NULL) {

        if (LogPtr->usrhp)
            (void) OCI_HandleFree((dvoid *) LogPtr->usrhp, (ub4) OCI_HTYPE_SESSION);
        if (LogPtr->svchp)
            (void) OCI_HandleFree((dvoid *) LogPtr->svchp, (ub4) OCI_HTYPE_SVCCTX);
        if (LogPtr->srvhp)
            (void) OCI_HandleFree((dvoid *) LogPtr->srvhp, (ub4) OCI_HTYPE_SERVER);
        if (LogPtr->errhp)
            (void) OCI_HandleFree((dvoid *) LogPtr->errhp, (ub4) OCI_HTYPE_ERROR);
        if (LogPtr->envhp)
            (void) OCI_HandleFree((dvoid *) LogPtr->envhp, (ub4) OCI_HTYPE_ENV);
        if (LogPtr->failovercallback != NULL) {
            ckfree(LogPtr->failovercallback);
            LogPtr->failovercallback = NULL;
        }
        if (LogPtr->pending_args != NULL) {
            Tcl_DecrRefCount(LogPtr->pending_args);
        }
        {
            size_t i;

            for (i = 0; i < sizeof(LogPtr->trace_labels) / sizeof(LogPtr->trace_labels[0]); i++) {
                if (LogPtr->trace_labels[i] != NULL) {
                    Tcl_DecrRefCount(LogPtr->trace_labels[i]);
                }
            }
        }

        Tcl_DStringFree(&LogPtr->ora_err);
        ckfree((char *) LogPtr);
    }
}

/*
 * Oratcl_ReadLob --
 *    Read the whole LOB of column col in row rn, one lobpsize piece at a time,
 *    into lobStr. buf is a lobpsize + 1 byte buffer. On failure the interpreter
 *    result is set and TCL_ERROR returned.
 */

static int
Oratcl_ReadLob(Tcl_Interp *interp, OratclStms *StmPtr, OratclLogs *LogPtr, const OratclCols *col,
               int rn, char *buf, Tcl_DString *lobStr)
{
    OCILobLocator *locator = ((OCILobLocator **) col->column.valuep)[rn];
    ub4 nLength = 0;
    ub4 nAMTP;
    sword rc;

    ORATCL_OCI_WAIT(LogPtr, rc, OCI_LobGetLength(LogPtr->svchp, LogPtr->errhp, locator, &nLength));
    if (rc != OCI_SUCCESS) {
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        return TCL_ERROR;
    }
    if (nLength == 0) {
        return TCL_OK;
    }

    nAMTP = nLength;
    do {
        ORATCL_OCI_WAIT(LogPtr, rc,
                        OCI_LobRead(LogPtr->svchp, LogPtr->errhp, locator, &nAMTP, (ub4) 1,
                                    (dvoid *) buf, (ub4) StmPtr->lobpsize, (dvoid *) 0,
                                    (sb4(*)(dvoid *, const dvoid *, ub4, ub1)) 0, (ub2) 0,
                                    (ub1) SQLCS_IMPLICIT));
        if (rc != OCI_SUCCESS && rc != OCI_NEED_DATA) {
            Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
            return TCL_ERROR;
        }
        if (nAMTP == 0) {
            Tcl_SetObjResult(interp, Tcl_ObjPrintf("reading the LOB of column %s returned no data",
                                                   (char *) col->column.name));
            return TCL_ERROR;
        }
        Tcl_DStringAppend(lobStr, buf, (Tcl_Size) nAMTP);
    } while (rc == OCI_NEED_DATA);

    return TCL_OK;
}

/*
 * Oratcl_ColValue --
 *    The Tcl object for the value of column col in row rn, or NULL (with the
 *    interpreter result set) if a LOB could not be read. buf is the LOB read
 *    buffer, used only for LOB columns.
 */

static Tcl_Obj *
Oratcl_ColValue(Tcl_Interp *interp, OratclStms *StmPtr, OratclLogs *LogPtr, const OratclCols *col,
                int rn, const char *null_str, char *buf)
{
    const char *data;
    size_t stride;

    if (col->indp[rn] == -1) {
        /* NULL: for a cursor "", by default "0" for a number and "", else the user's nullvalue */
        if (col->column.typecode == SQLT_CUR) {
            data = "";
        } else if (strcmp(null_str, "default") == 0) {
            data = (col->column.typecode == SQLT_NUM) ? "0" : "";
        } else {
            data = null_str;
        }
        return Tcl_NewStringObj(data, -1);
    }

    if (col->column.valuesz == 0) {
        return Tcl_NewStringObj("", 0);
    }

    stride = (size_t) col->column.valuesz + (col->dty == SQLT_BOL ? 0 : 1);
    data = col->column.valuep + stride * (size_t) rn;

    if (col->dty == SQLT_BOL) {
        int value;

        memcpy(&value, data, sizeof(value));
        return Tcl_NewBooleanObj(value != 0);
    }

    /*
     * Oracle cuts a LONG or LONG RAW value that does not fit the buffer and sets the column's
     * return code to ORA-01406, so a cut-off value is an error and not a short value.
     */
    if ((col->column.typecode == SQLT_LNG || col->column.typecode == SQLT_LBI) &&
        col->rcodep[rn] == 1406) {
        Tcl_SetObjResult(
            interp,
            Tcl_ObjPrintf("column %s: the %s value is longer than %u characters; raise longsize "
                          "with oraconfig",
                          (char *) col->column.name,
                          col->column.typecode == SQLT_LNG ? "LONG" : "LONG RAW",
                          (unsigned) col->column.valuesz));
        return NULL;
    }

    /*
     * Oracle cuts a JSON or VECTOR value that does not fit the buffer without any indicator, and
     * a cut-off document or vector is not valid, so a value that fills the buffer is an error.
     */
    if ((col->column.typecode == SQLT_VEC || col->column.typecode == SQLT_JSON) &&
        strlen(data) >= (size_t) col->column.valuesz) {
        Tcl_SetObjResult(
            interp,
            Tcl_ObjPrintf(
                "column %s: the %s is not shorter than %u bytes%s", (char *) col->column.name,
                col->column.typecode == SQLT_VEC ? "vector" : "JSON document",
                (unsigned) col->column.valuesz,
                col->column.typecode == SQLT_JSON ? "; raise longsize with oraconfig" : ""));
        return NULL;
    }

    if (col->dty == SQLT_BLOB || col->dty == SQLT_CLOB) {
        Tcl_DString lobStr;
        Tcl_Obj *obj;

        Tcl_DStringInit(&lobStr);
        if (Oratcl_ReadLob(interp, StmPtr, LogPtr, col, rn, buf, &lobStr) != TCL_OK) {
            Tcl_DStringFree(&lobStr);
            return NULL;
        }
        if (col->dty == SQLT_BLOB) {
            /* binary data: it may hold NUL bytes, and no encoding applies */
            obj = Tcl_NewByteArrayObj((const unsigned char *) Tcl_DStringValue(&lobStr),
                                      Tcl_DStringLength(&lobStr));
        } else {
            obj = Tcl_NewStringObj(Tcl_DStringValue(&lobStr), Tcl_DStringLength(&lobStr));
        }
        Tcl_DStringFree(&lobStr);
        return obj;
    }

    return Tcl_NewStringObj(data, -1);
}

/*
 *----------------------------------------------------------------------
 * Oratcl_ColAppend
 *      appends column results to tcl result
 *      returns 0, or -1 (with the interpreter result set) on error
 *----------------------------------------------------------------------
 */

int
Oratcl_ColAppend(Tcl_Interp *interp, OratclStms *StmPtr, Tcl_Obj *listvar, Tcl_Obj *arrayvar,
                 int hashType)
{
    int rn = StmPtr->fetchidx;
    const OratclCols *ColPtr;
    const OratclCols *col;
    OratclLogs *LogPtr;
    const char *null_str;
    char *lobBuf = NULL;
    Tcl_Obj *lst_obj = NULL;
    int idx;
    int tcl_return = -1;

    /* quick sanity check */
    if (rn < 0 || rn >= StmPtr->fetchmem) {
        return 0;
    }

    /* If PL/SQL, use bind_list else use col_list. */
    if (StmPtr->sqltype == OCI_STMT_BEGIN || StmPtr->sqltype == OCI_STMT_DECLARE) {
        ColPtr = StmPtr->bind_list;
    } else {
        ColPtr = StmPtr->col_list;
    }

    null_str = Tcl_GetString(StmPtr->nullvalue);
    LogPtr = (OratclLogs *) Tcl_GetHashValue(StmPtr->logHashPtr);

    /* One LOB buffer is allocated for all the LOB columns. */
    for (col = ColPtr; col != NULL; col = col->next) {
        if (col->dty == SQLT_BLOB || col->dty == SQLT_CLOB) {
            lobBuf = Tcl_AttemptAlloc((size_t) StmPtr->lobpsize + 1);
            if (lobBuf == NULL) {
                Tcl_SetObjResult(interp, Tcl_NewStringObj("cannot allocate lobpsize bytes", -1));
                return -1;
            }
            lobBuf[0] = '\0';
            break;
        }
    }

    if (arrayvar) {
        (void) Tcl_UnsetVar2(interp, Tcl_GetString(arrayvar), (char *) NULL, 0);
    }
    if (listvar) {
        lst_obj = Tcl_NewListObj(0, NULL);
        Tcl_IncrRefCount(lst_obj);
    }

    for (col = ColPtr, idx = 1; col != NULL; col = col->next, idx++) {
        Tcl_Obj *val_obj = Oratcl_ColValue(interp, StmPtr, LogPtr, col, rn, null_str, lobBuf);

        if (val_obj == NULL) {
            goto common_exit;
        }
        Tcl_IncrRefCount(val_obj);

        if (arrayvar) {
            Tcl_Obj *key_obj;
            Tcl_Obj *stored;

            if (hashType) {
                key_obj =
                    Tcl_NewStringObj((char *) col->column.name, (Tcl_Size) col->column.namesz);
            } else {
                key_obj = Tcl_NewIntObj(idx);
            }
            Tcl_IncrRefCount(key_obj);
            stored = Tcl_ObjSetVar2(interp, arrayvar, key_obj, val_obj, TCL_LEAVE_ERR_MSG);
            Tcl_DecrRefCount(key_obj);
            if (stored == NULL) {
                Tcl_DecrRefCount(val_obj);
                goto common_exit;
            }
        }

        if (lst_obj) {
            Tcl_ListObjAppendElement(interp, lst_obj, val_obj);
        }
        Tcl_DecrRefCount(val_obj);
    }

    if (listvar && Tcl_ObjSetVar2(interp, listvar, NULL, lst_obj, TCL_LEAVE_ERR_MSG) == NULL) {
        goto common_exit;
    }

    StmPtr->fetchidx += 1;
    StmPtr->append_cnt += 1;
    StmPtr->ora_rc = 0;
    StmPtr->ora_row = StmPtr->append_cnt;
    Tcl_SetObjResult(interp, Tcl_NewIntObj(0));
    tcl_return = 0;

common_exit:

    if (lst_obj) {
        Tcl_DecrRefCount(lst_obj);
    }
    if (lobBuf) {
        ckfree(lobBuf);
    }
    return tcl_return;
}

/*
 * Oratcl_ColSizes --
 *    Choose the OCI type that column col is fetched as and the size of its
 *    buffer (in characters) from its Oracle type.
 */

static void
Oratcl_ColSizes(const OratclStms *StmPtr, OratclCols *col)
{
    col->dty = SQLT_STR;
    col->column.valuesz = col->column.size;

    switch (col->column.typecode) {
    case SQLT_BOL:
        if (StmPtr->nativeboolean) {
            col->dty = SQLT_BOL;
            col->column.valuesz = sizeof(int);
        }
        break;
    case SQLT_CHR: /* 1 */
    case SQLT_CUR: /* 102 */
        break;
    case SQLT_LNG: /* 8 */
    case SQLT_LBI: /* 24 */
        col->column.valuesz = (ub4) StmPtr->longsize;
        break;
    case SQLT_BIN: /* 23 */
        col->column.valuesz = (ub4) col->column.size * 2;
        break;
    case SQLT_NUM:      /* 2 */
    case SQLT_IBFLOAT:  /* 100: the text of a float is longer than its 4 bytes */
    case SQLT_IBDOUBLE: /* 101: and that of a double longer than its 8 */
        col->column.valuesz = (ub4) StmPtr->numbsize;
        break;
    case SQLT_DAT: /* 12 */
        col->column.valuesz = (ub4) StmPtr->datesize;
        break;
    case SQLT_RID: /* 11 */
    case SQLT_RDD: /* 104 */
        col->column.valuesz = 140;
        break;
    case SQLT_TIMESTAMP:     /* 187 */
    case SQLT_TIMESTAMP_TZ:  /* 188  */
    case SQLT_INTERVAL_YM:   /* 189  */
    case SQLT_INTERVAL_DS:   /* 190  */
    case SQLT_TIMESTAMP_LTZ: /* 232  */
        col->column.valuesz = 75;
        break;
    case SQLT_CLOB: /* 112  */
    case SQLT_BLOB: /* 113  */
        col->column.valuesz = sizeof(OCILobLocator *);
        col->dty = col->column.typecode;
        break;
    case SQLT_VEC: /* 127: the text of a vector; longsize if its length is not known */
    {
        ub4 want = col->column.textsize != 0 ? col->column.textsize : (ub4) StmPtr->longsize;

        if (want > col->column.valuesz) {
            col->column.valuesz = want;
        }
        break;
    }
    case SQLT_JSON: /* 119: the text of a document; no size is known, so longsize is the limit */
        if ((ub4) StmPtr->longsize > col->column.valuesz) {
            col->column.valuesz = (ub4) StmPtr->longsize;
        }
        break;
    default:
        /* the size Oracle reports */
        break;
    }
}

/*
 * Oratcl_ColDefine --
 *    Allocate the fetch buffer of column col (one slot per fetched row) and
 *    define it as output position pos of the statement. A failure sets the
 *    interpreter result; what was allocated is released with the column.
 */

static int
Oratcl_ColDefine(Tcl_Interp *interp, OratclStms *StmPtr, OratclLogs *LogPtr, OratclCols *col,
                 ub4 pos)
{
    size_t rows = (size_t) StmPtr->fetchrows;
    sword rc;

    if (col->dty == SQLT_BLOB || col->dty == SQLT_CLOB) {
        OCILobLocator **slots;
        size_t i;

        slots = (OCILobLocator **) Tcl_AttemptAlloc(rows * (size_t) col->column.valuesz);
        if (slots == NULL) {
            Tcl_SetObjResult(interp, Tcl_NewStringObj("cannot allocate the LOB locators", -1));
            return TCL_ERROR;
        }
        memset(slots, 0, rows * (size_t) col->column.valuesz);

        /* the column owns the slots from here on, so a failure below frees the locators made */
        col->column.valuep = (char *) slots;
        for (i = 0; i < rows; i++) {
            rc = OCI_DescriptorAlloc((dvoid *) LogPtr->envhp, (dvoid **) &slots[i],
                                     (ub4) OCI_DTYPE_LOB, (size_t) 0, (dvoid **) 0);
            if (rc != OCI_SUCCESS) {
                Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
                return TCL_ERROR;
            }
        }

        rc = OCI_DefineByPos(StmPtr->stmhp, &col->defnp, LogPtr->errhp, pos,
                             (dvoid *) col->column.valuep, (sb4) col->column.valuesz, col->dty,
                             (sb2 *) col->indp, (ub2 *) col->rlenp, (ub2 *) col->rcodep,
                             (ub4) OCI_DEFAULT);
    } else {
        size_t stride = (size_t) col->column.valuesz + (col->dty == SQLT_BOL ? 0 : 1);

        if (stride > INT_MAX || (rows != 0 && stride > SIZE_MAX / rows)) {
            Tcl_SetObjResult(interp,
                             Tcl_ObjPrintf("column %s needs too much memory for fetchrows %d: "
                                           "reduce longsize or fetchrows",
                                           (char *) col->column.name, StmPtr->fetchrows));
            return TCL_ERROR;
        }
        col->column.valuep = Tcl_AttemptAlloc(stride * rows);
        if (col->column.valuep == NULL) {
            Tcl_SetObjResult(interp, Tcl_ObjPrintf("cannot allocate %lu bytes for column %s",
                                                   (unsigned long) (stride * rows),
                                                   (char *) col->column.name));
            return TCL_ERROR;
        }

        rc =
            OCI_DefineByPos(StmPtr->stmhp, &col->defnp, LogPtr->errhp, pos,
                            (dvoid *) col->column.valuep, (sb4) stride, col->dty, (sb2 *) col->indp,
                            (ub2 *) col->rlenp, (ub2 *) col->rcodep, (ub4) OCI_DEFAULT);
    }

    if (rc != OCI_SUCCESS) {
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        return TCL_ERROR;
    }
    return TCL_OK;
}

/*
 *----------------------------------------------------------------------
 * Oratcl_ColDescribe
 *   parse result columns, allocate memory for fetches
 *   return -1 on error, else the number of columns
 *----------------------------------------------------------------------
 */

int
Oratcl_ColDescribe(Tcl_Interp *interp, OratclStms *StmPtr)
{
    OratclLogs *LogPtr = (OratclLogs *) Tcl_GetHashValue(StmPtr->logHashPtr);
    OratclCols *head = NULL;
    OratclCols *tail = NULL;
    ub4 parmcnt = 0;
    ub4 parmix;
    sword rc;

    /* get the parameter count info */
    rc = OCI_AttrGet((dvoid *) StmPtr->stmhp, (ub4) OCI_HTYPE_STMT, (ub4 *) &parmcnt, NULL,
                     OCI_ATTR_PARAM_COUNT, LogPtr->errhp);
    Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
    if (rc != OCI_SUCCESS) {
        return -1;
    }

    StmPtr->fetchmem = StmPtr->fetchrows;

    for (parmix = 1; parmix <= parmcnt; parmix++) {
        OCIParam *parmdp;
        OratclCols *col = Oratcl_ColAlloc(StmPtr->fetchrows);

        if (col == NULL) {
            Tcl_SetObjResult(interp, Tcl_NewStringObj("cannot allocate a column", -1));
            Oratcl_ColFree(head);
            return -1;
        }
        /* in the list from here on, so that any failure frees it with the others */
        if (tail == NULL) {
            head = col;
        } else {
            tail->next = col;
        }
        tail = col;

        rc = OCI_ParamGet((dvoid *) StmPtr->stmhp, (ub4) OCI_HTYPE_STMT, (OCIError *) LogPtr->errhp,
                          (dvoid *) &parmdp, parmix);
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        if (rc != OCI_SUCCESS) {
            Oratcl_ColFree(head);
            return -1;
        }

        rc = Oratcl_Attributes(interp, LogPtr->errhp, parmdp, &col->column, 0);
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        if (rc != OCI_SUCCESS) {
            Oratcl_ColFree(head);
            return -1;
        }

        Oratcl_ColSizes(StmPtr, col);
        if (Oratcl_ColDefine(interp, StmPtr, LogPtr, col, parmix) != TCL_OK) {
            Oratcl_ColFree(head);
            return -1;
        }
    }

    Oratcl_ColFree(StmPtr->col_list);
    StmPtr->col_list = head;

    return (int) parmcnt;
}

/* the options of oracols: the fields of a column, in the order "all" returns them */
enum {
    OPT_COLS_ALL,
    OPT_COLS_NAME,
    OPT_COLS_SIZE,
    OPT_COLS_TYPE,
    OPT_COLS_PREC,
    OPT_COLS_SCALE,
    OPT_COLS_NULLOK
};

/* The value of one field of the oracols result for column col. */
static Tcl_Obj *
Oratcl_ColField(const OratclCols *col, int field)
{
    switch (field) {
    case OPT_COLS_NAME:
        return Tcl_NewStringObj((char *) col->column.name, -1);
    case OPT_COLS_SIZE:
        return Tcl_NewIntObj(col->column.size);
    case OPT_COLS_TYPE:
        return Tcl_NewStringObj(Tcl_DStringValue(&col->column.typename),
                                Tcl_DStringLength(&col->column.typename));
    case OPT_COLS_PREC:
        return col->column.typecode == SQLT_NUM || col->column.typecode == SQLT_VEC
                   ? Tcl_NewIntObj(col->column.prec)
                   : Tcl_NewStringObj("", 0);
    case OPT_COLS_SCALE:
        return col->column.typecode == SQLT_NUM ? Tcl_NewIntObj(col->column.scale)
                                                : Tcl_NewStringObj("", 0);
    default:
        return Tcl_NewIntObj(col->column.nullok);
    }
}

/*
 *----------------------------------------------------------------------
 * Oratcl_Cols --
 *    Implements the oracols command:
 *    usage: oracols stm_handle ?option?
 *
 *    results:
 *    latest column names as tcl list
 *      TCL_OK - handle is opened
 *      TCL_ERROR - wrong # args, or handle not opened,
 *----------------------------------------------------------------------
 */

int
Oratcl_Cols(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *stmHashPtr;
    const OratclStms *StmPtr;
    const OratclCols *ColPtr;
    const OratclCols *col;
    Tcl_Obj *result;
    int mode = OPT_COLS_NAME; /* oracols without an option returns the names */

    static const char *const options[] = {"all",       "name",  "size",   "type",
                                          "precision", "scale", "nullok", NULL};

    if (objc < 2 || objc > 3) {
        Tcl_WrongNumArgs(interp, 1, objv, "stm_handle ?-option?");
        return TCL_ERROR;
    }

    if (objc == 3 && Tcl_GetIndexFromObj(interp, objv[2], options, "option", 0, &mode) != TCL_OK) {
        return TCL_ERROR;
    }

    stmHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash, Tcl_GetString(objv[1]));
    if (stmHashPtr == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": handle ", objv[1], " not open");
        return TCL_ERROR;
    }
    StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);

    /* If PL/SQL, use bind_list else use col_list. */
    if (StmPtr->sqltype == OCI_STMT_BEGIN || StmPtr->sqltype == OCI_STMT_DECLARE) {
        ColPtr = StmPtr->bind_list;
    } else {
        ColPtr = StmPtr->col_list;
    }

    result = Tcl_NewListObj(0, NULL);
    for (col = ColPtr; col != NULL; col = col->next) {
        if (mode == OPT_COLS_ALL) {
            Tcl_Obj *row = Tcl_NewListObj(0, NULL);
            int field;

            for (field = OPT_COLS_NAME; field <= OPT_COLS_NULLOK; field++) {
                Tcl_ListObjAppendElement(interp, row, Oratcl_ColField(col, field));
            }
            Tcl_ListObjAppendElement(interp, result, row);
        } else {
            Tcl_ListObjAppendElement(interp, result, Oratcl_ColField(col, mode));
        }
    }

    Tcl_SetObjResult(interp, result);
    return TCL_OK;
}

sword
Oratcl_Attributes(Tcl_Interp *interp, OCIError *errhp, OCIParam *parmh, OratclDesc *column,
                  int explicit)
{
    text *namep;
    ub4 namesz;
    sword rc;
    ub1 prec_ub1;
    sb2 prec_sb2;

    (void) interp;

    /* column name */
    rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &namep,
                     (ub4 *) &column->namesz, (ub4) OCI_ATTR_NAME, (OCIError *) errhp);

    if (rc != OCI_SUCCESS) {
        return rc;
    }

    if (column->name != NULL) {
        ckfree((char *) column->name);
    }
    column->name = (text *) ckalloc((size_t) column->namesz + 1);
    memcpy(column->name, namep, (size_t) column->namesz);
    column->name[column->namesz] = '\0';

    /* column length */
    rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &column->size, (ub4 *) 0,
                     (ub4) OCI_ATTR_DATA_SIZE, (OCIError *) errhp);

    if (rc != OCI_SUCCESS) {
        return rc;
    }

    /* data type code */
    rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &column->typecode, (ub4 *) 0,
                     (ub4) OCI_ATTR_DATA_TYPE, (OCIError *) errhp);

    if (rc != OCI_SUCCESS) {
        return rc;
    }

    /* precision */
    if (explicit) {
        rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &prec_ub1, (ub4 *) 0,
                         (ub4) OCI_ATTR_PRECISION, (OCIError *) errhp);

        if (rc != OCI_SUCCESS) {
            return rc;
        }
        column->prec = prec_ub1;
    } else {
        rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &prec_sb2, (ub4 *) 0,
                         (ub4) OCI_ATTR_PRECISION, (OCIError *) errhp);

        if (rc != OCI_SUCCESS) {
            return rc;
        }

        column->prec = prec_sb2;
    }

    /* scale */
    rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &column->scale, (ub4 *) 0,
                     (ub4) OCI_ATTR_SCALE, (OCIError *) errhp);

    if (rc != OCI_SUCCESS) {
        return rc;
    }

    /* null allowed */
    rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (ub1 *) &column->nullok, (ub4 *) 0,
                     (ub4) OCI_ATTR_IS_NULL, (OCIError *) errhp);

    if (rc != OCI_SUCCESS) {
        return rc;
    }

    /* these types have no precision or scale; what Oracle answers for them means nothing */
    column->textsize = 0;
    if (column->typecode == SQLT_BOL || column->typecode == SQLT_VEC ||
        column->typecode == SQLT_JSON) {
        column->prec = 0;
        column->scale = 0;
    }
    if (column->typecode == SQLT_VEC) {
        /* the number of dimensions becomes the precision; the text form can be much longer
         * than the 8200 bytes Oracle reports as the size, so ask for its real maximum */
        ub4 dimension = 0;
        ub4 maxstr = 0;
        ub1 format = 0;

        if (OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &dimension, (ub4 *) 0,
                        (ub4) OCI_ATTR_VECTOR_DIMENSION, (OCIError *) errhp) == OCI_SUCCESS) {
            column->prec = (int) dimension;
        }
        if (OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &maxstr, (ub4 *) 0,
                        (ub4) OCI_ATTR_VECTOR_MAX_STRING_SIZE, (OCIError *) errhp) == OCI_SUCCESS) {
            column->textsize = maxstr;
        }
        if (column->textsize == 0 &&
            OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &format, (ub4 *) 0,
                        (ub4) OCI_ATTR_VECTOR_DATA_FORMAT, (OCIError *) errhp) == OCI_SUCCESS) {
            /* the client does not say: the longest text of one element and its comma, times the
             * number of elements, and the brackets (a binary vector holds 8 dimensions a byte) */
            switch (format) {
            case OCI_ATTR_VECTOR_FORMAT_FLOAT16:
            case OCI_ATTR_VECTOR_FORMAT_FLOAT32:
                column->textsize = dimension * 17 + 3;
                break;
            case OCI_ATTR_VECTOR_FORMAT_FLOAT64:
                column->textsize = dimension * 25 + 3;
                break;
            case OCI_ATTR_VECTOR_FORMAT_INT8:
                column->textsize = dimension * 5 + 3;
                break;
            case OCI_ATTR_VECTOR_FORMAT_BINARY:
                column->textsize = (dimension / 8 + 1) * 4 + 3;
                break;
            default: /* a flexible vector: the number of dimensions can differ from row to row */
                break;
            }
        }
    }

    /* data type name */
    Tcl_DStringSetLength(&column->typename, 0);
    switch (column->typecode) {
    case SQLT_CHR: /* 1 */
        Tcl_DStringAppend(&column->typename, "VARCHAR2", -1);
        break;
    case SQLT_AFC: /* 96 */
        Tcl_DStringAppend(&column->typename, "CHAR", -1);
        break;
    case SQLT_LNG: /* 8 */
        Tcl_DStringAppend(&column->typename, "LONG", -1);
        break;
    case SQLT_BIN: /* 23 */
        Tcl_DStringAppend(&column->typename, "RAW", -1);
        break;
    case SQLT_LBI: /* 24 */
        Tcl_DStringAppend(&column->typename, "LONG RAW", -1);
        break;
    case SQLT_NUM: /* 2 */
        Tcl_DStringAppend(&column->typename, "NUMBER", -1);
        break;
    case SQLT_IBFLOAT: /* 100 */
        Tcl_DStringAppend(&column->typename, "BINARY_FLOAT", -1);
        break;
    case SQLT_IBDOUBLE: /* 101 */
        Tcl_DStringAppend(&column->typename, "BINARY_DOUBLE", -1);
        break;
    case SQLT_DAT: /* 12 */
        Tcl_DStringAppend(&column->typename, "DATE", -1);
        break;
    case SQLT_RID: /* 11 */
    case SQLT_RDD: /* 104 */
        Tcl_DStringAppend(&column->typename, "ROWID", -1);
        break;
    case SQLT_CUR: /* 102 */
        Tcl_DStringAppend(&column->typename, "CURSOR", -1);
        break;
    case SQLT_CLOB:
        Tcl_DStringAppend(&column->typename, "CLOB", -1);
        break;
    case SQLT_BLOB:
        Tcl_DStringAppend(&column->typename, "BLOB", -1);
        break;
    case 105:
        Tcl_DStringAppend(&column->typename, "MSLABEL", -1);
        break;
    case 106:
        Tcl_DStringAppend(&column->typename, "RAW MSLABEL", -1);
        break;
    case SQLT_TIMESTAMP:
        Tcl_DStringAppend(&column->typename, "TIMESTAMP", -1);
        break;
    case SQLT_TIMESTAMP_TZ:
        Tcl_DStringAppend(&column->typename, "TIMESTAMP WITH TIME ZONE", -1);
        break;
    case SQLT_INTERVAL_YM:
        Tcl_DStringAppend(&column->typename, "INTERVAL YEAR TO MONTH", -1);
        break;
    case SQLT_INTERVAL_DS:
        Tcl_DStringAppend(&column->typename, "INTERVAL DAY TO SECOND", -1);
        break;
    case SQLT_TIMESTAMP_LTZ:
        Tcl_DStringAppend(&column->typename, "TIMESTAMP WITH LOCAL TIME ZONE", -1);
        break;
    case SQLT_BOL: /* 252 */
        Tcl_DStringAppend(&column->typename, "BOOLEAN", -1);
        break;
    case SQLT_VEC: /* 127 */
        Tcl_DStringAppend(&column->typename, "VECTOR", -1);
        break;
    case SQLT_JSON: /* 119 */
        Tcl_DStringAppend(&column->typename, "JSON", -1);
        break;
    case SQLT_NTY:
        /* named type - get the name */
        rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &namep, (ub4 *) &namesz,
                         (ub4) OCI_ATTR_TYPE_NAME, (OCIError *) errhp);
        if (rc != OCI_SUCCESS) {
            return rc;
        }
        Tcl_DStringAppend(&column->typename, (char *) namep, namesz);
        break;
    default:
        Tcl_DStringAppend(&column->typename, "UNKNOWN", -1);
    }

    return rc;
}

/* finis */
