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
#include "oratcl_utils_embedded.h"

extern int Oratcl_Init(Tcl_Interp *interp);
extern int Oralob_Init(Tcl_Interp *interp);
extern int Oralong_Init(Tcl_Interp *interp);

static int
Oratcl_InitUtils(Tcl_Interp *interp)
{
    Tcl_DString script;
    size_t i;
    int result;

    Tcl_DStringInit(&script);
    for (i = 0; oratclUtilsScript[i] != NULL; i++) {
        Tcl_DStringAppend(&script, oratclUtilsScript[i], -1);
    }
    result =
        Tcl_EvalEx(interp, Tcl_DStringValue(&script), Tcl_DStringLength(&script), TCL_EVAL_GLOBAL);
    Tcl_DStringFree(&script);
    return result;
}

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
    if (Oralob_Init(interp) != TCL_OK || Oralong_Init(interp) != TCL_OK ||
        Oratcl_InitUtils(interp) != TCL_OK) {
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

/* finis */
