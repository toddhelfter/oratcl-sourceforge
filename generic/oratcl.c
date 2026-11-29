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
OCITRANSROLLBACK OCI_TransRollback;
OCITERMINATE OCI_Terminate;
OCISERVERVERSION OCI_ServerVersion;
OCISERVERRELEASE OCI_ServerRelease;
OCISERVERRELEASE2 OCI_ServerRelease2;
OCICLIENTVERSION OCI_ClientVersion;
OCISTMTPREPARE OCI_StmtPrepare;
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

    /* Close all open statement handles. */
    if (OratclStatePtr->stmHash != NULL) {
        while ((entryPtr = Tcl_FirstHashEntry(OratclStatePtr->stmHash, &srch)) != NULL) {
            Oratcl_StmFree((OratclStms *) Tcl_GetHashValue(entryPtr));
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

            OCI_SessionEnd(LogPtr->svchp, LogPtr->errhp, LogPtr->usrhp, OCI_DEFAULT);
            OCI_ServerDetach(LogPtr->srvhp, LogPtr->errhp, (ub4) OCI_DEFAULT);
            Oratcl_LogFree(LogPtr);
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
 *    OCIServerRelease2, OCIClientVersion, OCINlsGetInfo and OCINlsNumericInfoGet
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

/* The Tcl commands, each created with the interpreter's OratclState as its clientData. */
static const struct {
    const char *name;
    Tcl_ObjCmdProc *proc;
} oratclCommands[] = {{"oralogon", Oratcl_Logon},
                      {"oralogoff", Oratcl_Logoff},
                      {"oracommit", Oratcl_Commit},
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

/* the OCI return codes, as they are available to scripts in ::oratcl::codes */
static const struct {
    const char *name;
    const char *value;
} oratclCodes[] = {{"OCI_SUCCESS", STR_OCI_SUCCESS},
                   {"OCI_SUCCESS_WITH_INFO", STR_OCI_SUCCESS_WITH_INFO},
                   {"OCI_ERROR", STR_OCI_ERROR},
                   {"OCI_INVALID_HANDLE", STR_OCI_INVALID_HANDLE},
                   {"OCI_STILL_EXECUTING", STR_OCI_STILL_EXECUTING},
                   {"OCI_NO_DATA", STR_OCI_NO_DATA},
                   {"OCI_NEED_DATA", STR_OCI_NEED_DATA}};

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
    HMODULE handle;
    const char *missing;
    size_t i;

    if (Tcl_InitStubs(interp, "9.0", 0) == NULL) {
        return TCL_ERROR;
    }

    handle = Oratcl_OpenClient(interp);
    if (handle == NULL) {
        return TCL_ERROR;
    }

    Oratcl_LoadSymbols(handle);

    missing = Oratcl_MissingSymbol();
    if (missing != NULL) {
        DLCLOSE(handle);
        Tcl_SetObjResult(interp, Tcl_ObjPrintf("Oratcl: the Oracle client library does not provide "
                                               "%s; Oratcl needs an Oracle 10g or later client",
                                               missing));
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
        Tcl_CreateObjCommand(interp, oratclCommands[i].name, oratclCommands[i].proc,
                             (ClientData) OratclStatePtr, (Tcl_CmdDeleteProc *) NULL);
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
                int nRow;

                for (nRow = 0; nRow < ColPtr->nFetchRows; nRow++) {
                    OCILobLocator *locator;

                    const unsigned char *slot = (const unsigned char *) ColPtr->column.valuep +
                                                (size_t) ColPtr->column.valuesz * (size_t) nRow;

                    /* the slot holds a pointer, but it may not be aligned for one */
                    memcpy(&locator, slot,
                           sizeof(OCILobLocator *)); /* NOLINT(bugprone-sizeof-expression) */
                    if (locator != NULL) {
                        OCI_DescriptorFree((dvoid *) locator, (ub4) OCI_DTYPE_LOB);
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

        Tcl_DStringFree(&LogPtr->ora_err);
        ckfree((char *) LogPtr);
    }
}

/*
 *----------------------------------------------------------------------
 * Oratcl_ColAppend
 *      appends column results to tcl result
 *----------------------------------------------------------------------
 */

int
Oratcl_ColAppend(Tcl_Interp *interp, OratclStms *StmPtr, Tcl_Obj *listvar, Tcl_Obj *arrayvar,
                 int hashType)
{
    int rn;
    OratclCols *ColPtr;
    OratclCols *col;
    char *null_str;
    int idx;

    Tcl_DString uniStr;
    Tcl_DString lobStr;
    char *tmp = NULL;
    char *pValue = NULL;
    Tcl_Obj *val_obj;
    Tcl_Obj *tmp_obj;
    Tcl_Obj *lst_obj = NULL;
    OratclLogs *LogPtr;

    /* quick sanity check */
    rn = StmPtr->fetchidx;
    if (rn < 0 || rn >= StmPtr->fetchmem) {
        /* TMH Does this ever happen ??? if so can it be tested for? */
        return 0;
    }

    if (arrayvar) {
        (void) Tcl_UnsetVar2(interp, Tcl_GetStringFromObj(arrayvar, NULL), (char *) NULL, 0);
    }

    /*
     * If PL/SQL, use bind_list else use col_list.
     */
    if (StmPtr->sqltype == OCI_STMT_BEGIN || StmPtr->sqltype == OCI_STMT_DECLARE) {
        ColPtr = StmPtr->bind_list;
    } else {
        ColPtr = StmPtr->col_list;
    }

    null_str = Tcl_GetStringFromObj(StmPtr->nullvalue, NULL);
    LogPtr = (OratclLogs *) Tcl_GetHashValue(StmPtr->logHashPtr);
    if (listvar) {
        lst_obj = Tcl_NewListObj(0, NULL);
    }

    /*
     * Check for a LOB column and allocate a buffer piece.
     * The buffer piece can be used for multiple columns.
     */
    for (col = ColPtr, idx = 1; col != NULL; col = col->next, idx++) {
        if ((col->dty == SQLT_BLOB) || (col->dty == SQLT_CLOB)) {
            pValue = ckalloc(StmPtr->lobpsize + 1);
            if (pValue == NULL) {
                return -1;
            }
            pValue[0] = '\0';
            break;
        }
    }

    for (col = ColPtr, idx = 1; col != NULL; col = col->next, idx++) {

        Tcl_DStringInit(&uniStr);
        Tcl_DStringInit(&lobStr);

        /* for cursor type, just return a null */
        /* get pointer to next row column data buffer */

        if ((sb2) col->indp[rn] == -1) {
            if (col->column.typecode == SQLT_CUR) {
                tmp = "";
            } else {
                /* default :: if number "0" else "" */
                if (*null_str == 'd' && strcmp(null_str, "default") == 0) {

                    if (col->column.typecode == SQLT_NUM) {
                        tmp = "0";
                    } else {
                        tmp = "";
                    }
                } else {
                    /* return user defined nullvalue */
                    tmp = null_str;
                }
            }
        } else if (col->column.valuesz > 0) {

            /*
             *  Read the LOB value
             */

            if ((col->dty == SQLT_BLOB) || (col->dty == SQLT_CLOB)) {
                OCILobLocator **pLocator;
                ub4 nLength = 0;
                ub4 nAMTP;
                sword nStatus;
                ub4 nOffset = 1;

                pLocator = (OCILobLocator **) (col->column.valuep + (rn * col->column.valuesz));

                (void) OCI_LobGetLength(LogPtr->svchp, LogPtr->errhp, *pLocator, &nLength);

                if (nLength > 0) {

                    nAMTP = nLength;

                    do {

                        nStatus =
                            OCI_LobRead(LogPtr->svchp, LogPtr->errhp, *pLocator, &nAMTP,
                                        (ub4) nOffset, (dvoid *) (pValue), StmPtr->lobpsize,
                                        (dvoid *) 0, (sb4(*)(dvoid *, CONST dvoid *, ub4, ub1)) 0,
                                        (ub2) 0, (ub1) SQLCS_IMPLICIT);

                        if ((nStatus != OCI_SUCCESS) && (nStatus != OCI_NEED_DATA)) {
                            ckfree(pValue);
                            Tcl_DStringFree(&lobStr);
                            return -3;
                        }

                        if (nAMTP == 0) {
                            Tcl_DStringFree(&lobStr);
                            return -4;
                        }

                        Tcl_DStringAppend(&lobStr, pValue, nAMTP);

                    } while (nStatus == OCI_NEED_DATA);

                    tmp = Tcl_DStringValue(&lobStr);

                } else {
                    tmp = "";
                }

            } else {
                if (StmPtr->unicode) {
                    tmp = (char *) col->column.valuep +
                          (col->column.valuesz + 1) * sizeof(utext) * rn;
                } else {
                    tmp = col->column.valuep + (rn * (col->column.valuesz + 1));
                }
            }

            if (StmPtr->utfmode) {
                Tcl_ExternalToUtfDString(NULL, tmp, -1, &uniStr);
                tmp = Tcl_DStringValue(&uniStr);
            }

        } else {
            tmp = "";
        }

        if (arrayvar) {

            if (StmPtr->unicode) {
                val_obj = Tcl_NewUnicodeObj((const Tcl_UniChar *) tmp, col->rlenp[rn]);
            } else {
                val_obj = Tcl_NewStringObj((char *) tmp, strlen(tmp));
            }
            Tcl_IncrRefCount(val_obj);

            if (hashType) {
                tmp_obj = Tcl_NewStringObj((char *) col->column.name, (int) col->column.namesz);
            } else {
                tmp_obj = Tcl_NewIntObj(idx);
            }

            Tcl_IncrRefCount(tmp_obj);
            Tcl_ObjSetVar2(interp, arrayvar, tmp_obj, val_obj, TCL_LEAVE_ERR_MSG);
            Tcl_DecrRefCount(tmp_obj);

            Tcl_DecrRefCount(val_obj);
        }

        if (listvar) {
            if (StmPtr->unicode) {
                tmp_obj = Tcl_NewUnicodeObj((const Tcl_UniChar *) tmp, col->rlenp[rn]);
            } else {
                tmp_obj = Tcl_NewStringObj(tmp, strlen(tmp));
            }
            Tcl_IncrRefCount(tmp_obj);
            Tcl_ListObjAppendElement(interp, lst_obj, tmp_obj);
            Tcl_DecrRefCount(tmp_obj);
        }

        Tcl_DStringFree(&uniStr);
        Tcl_DStringFree(&lobStr);
    }

    if (listvar) {
        Tcl_ObjSetVar2(interp, listvar, NULL, lst_obj, 0);
    }

    if (pValue) {
        ckfree(pValue);
    }

    StmPtr->fetchidx += 1;
    StmPtr->append_cnt += 1;
    StmPtr->ora_rc = 0;
    StmPtr->ora_row = StmPtr->append_cnt;
    Tcl_SetObjResult(interp, Tcl_NewIntObj(0));
    return 0;
}

/*
 *----------------------------------------------------------------------
 * Oratcl_ColDescribe
 *   parse result columns, allocate memory for fetches
 *   return -1 on error, 1 if ok
 *----------------------------------------------------------------------
 */

int
Oratcl_ColDescribe(Tcl_Interp *interp, OratclStms *StmPtr)
{
    OratclLogs *LogPtr;

    sword rc;
    ub2 myucs2id = OCI_UCS2ID;
    sb4 mybindmax = 0;

    OratclCols *new_col_head;
    OratclCols *new_col;
    OratclCols *last_col;

    OCIParam *parmdp;
    ub4 parmcnt;
    ub4 parmix;

    LogPtr = (OratclLogs *) Tcl_GetHashValue(StmPtr->logHashPtr);

    /* get the parameter count info */
    parmcnt = 0;
    rc = OCI_AttrGet((dvoid *) StmPtr->stmhp, (ub4) OCI_HTYPE_STMT, (ub4 *) &parmcnt, NULL,
                     OCI_ATTR_PARAM_COUNT, LogPtr->errhp);

    Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);

    if (rc != OCI_SUCCESS) {
        return -1;
    }

    new_col_head = Oratcl_ColAlloc(StmPtr->fetchrows);
    if (new_col_head == NULL) {
        return -1;
    }
    new_col = new_col_head;
    last_col = new_col_head;

    for (parmix = 1; parmix <= parmcnt; parmix++) {

        rc = OCI_ParamGet((dvoid *) StmPtr->stmhp, (ub4) OCI_HTYPE_STMT, (OCIError *) LogPtr->errhp,
                          (dvoid *) &parmdp, (ub4) parmix);

        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);

        if (rc != OCI_SUCCESS) {
            Oratcl_ColFree(new_col_head);
            return -1;
        }

        rc = Oratcl_Attributes(interp, LogPtr->errhp, parmdp, &new_col->column, 0);
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        if (rc != OCI_SUCCESS) {
            Oratcl_ColFree(new_col_head);
            return -1;
        }

        new_col->dty = SQLT_STR;
        new_col->column.valuesz = new_col->column.size;

        switch (new_col->column.typecode) {
        case SQLT_CHR: /* 1 */
        case SQLT_CUR: /* 102 */
            break;
        case SQLT_LNG: /* 8 */
        case SQLT_LBI: /* 24 */
            new_col->column.valuesz = StmPtr->longsize;
            break;
        case SQLT_BIN: /* 23 */
            new_col->column.valuesz = new_col->column.size * 2;
            break;
        case SQLT_NUM: /* 2 */
            new_col->column.valuesz = StmPtr->numbsize;
            break;
        case SQLT_DAT: /* 12 */
            new_col->column.valuesz = StmPtr->datesize;
            break;
        case SQLT_RID: /* 11 */
        case SQLT_RDD: /* 104 */
            new_col->column.valuesz = 140;
            break;
        case SQLT_TIMESTAMP:     /* 187 */
        case SQLT_TIMESTAMP_TZ:  /* 188  */
        case SQLT_INTERVAL_YM:   /* 189  */
        case SQLT_INTERVAL_DS:   /* 190  */
        case SQLT_TIMESTAMP_LTZ: /* 232  */
            new_col->column.valuesz = 75;
            break;
        case SQLT_CLOB: /* 112  */
        case SQLT_BLOB: /* 113  */
            new_col->column.valuesz = sizeof(OCILobLocator *);
            new_col->dty = new_col->column.typecode;
            break;
        default:
            /* Should not be reached */
            break;
        }

        StmPtr->fetchmem = StmPtr->fetchrows;

        if ((new_col->dty == SQLT_BLOB) || (new_col->dty == SQLT_CLOB)) {

            int nRow;
            char *pLocators;
            pLocators = ckalloc(new_col->column.valuesz * StmPtr->fetchrows);
            if (pLocators == NULL) {
                return -1;
            }
            for (nRow = 0; nRow < StmPtr->fetchrows; nRow++) {
                OCILobLocator **pLocator;
                pLocator = (OCILobLocator **) (pLocators + nRow * new_col->column.valuesz);
                rc = OCI_DescriptorAlloc((dvoid *) LogPtr->envhp, (dvoid **) pLocator,
                                         (ub4) OCI_DTYPE_LOB, (size_t) 0, (dvoid **) 0);

                Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);

                if (rc != OCI_SUCCESS) {
                    Oratcl_ColFree(new_col_head);
                    return -1;
                }
            }

            new_col->column.valuep = pLocators;
            rc = OCI_DefineByPos(StmPtr->stmhp, &new_col->defnp, LogPtr->errhp, (ub4) parmix,
                                 (dvoid *) new_col->column.valuep, (sb4) 0, new_col->dty,
                                 (sb2 *) new_col->indp, (ub2 *) new_col->rlenp,
                                 (ub2 *) new_col->rcodep, (ub4) OCI_DEFAULT);

        } else {

            if (StmPtr->unicode) {
                mybindmax = (new_col->column.valuesz + 1) * sizeof(utext);
                new_col->column.valuep = ckalloc(mybindmax * StmPtr->fetchrows);
            } else {
                mybindmax = new_col->column.valuesz + 1;
                new_col->column.valuep = ckalloc(mybindmax * StmPtr->fetchrows);
            }

            if (new_col->column.valuep == NULL) {
                return -1;
            }

            rc = OCI_DefineByPos(StmPtr->stmhp, &new_col->defnp, LogPtr->errhp, (ub4) parmix,
                                 (dvoid *) new_col->column.valuep, (sb4) mybindmax, new_col->dty,
                                 (sb2 *) new_col->indp, (ub2 *) new_col->rlenp,
                                 (ub2 *) new_col->rcodep, (ub4) OCI_DEFAULT);

            /* if unicode, we must set the character set attribute */
            if (rc == OCI_SUCCESS && StmPtr->unicode) {
                OCI_AttrSet((dvoid *) new_col->defnp, OCI_HTYPE_DEFINE, &myucs2id, 0,
                            OCI_ATTR_CHARSET_ID, LogPtr->errhp);
            }
        }

        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);

        if (rc != OCI_SUCCESS) {
            Oratcl_ColFree(new_col_head);
            return -1;
        }

        last_col = new_col;
        new_col = Oratcl_ColAlloc(StmPtr->fetchrows);
        if (new_col == NULL) {
            Oratcl_ColFree(new_col_head);
            return -1;
        }
        last_col->next = new_col;
    }

    last_col->next = NULL;
    Oratcl_ColFree(new_col);
    Oratcl_ColFree(StmPtr->col_list);
    StmPtr->col_list = new_col_head;

    return (parmcnt);
}

/*
 *----------------------------------------------------------------------
 * Oratcl_Cols --
 *    Implements the oracols command:
 *    usage: oracols stm_handle
 *
 *    results:
 * latest column names as tcl list
 *      TCL_OK - handle is opened
 *      TCL_ERROR - wrong # args, or handle not opened,
 *----------------------------------------------------------------------
 */

int
Oratcl_Cols(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *stmHashPtr;
    OratclStms *StmPtr;

    int mode = 1;

    OratclCols *ColPtr;
    OratclCols *col;
    int oColsc;
    Tcl_Obj **oCols = NULL;
    int oColslen = 6;
    Tcl_Obj *oResult;

    static const char *options[] = {"all",       "name",  "size",   "type",
                                    "precision", "scale", "nullok", NULL};

    enum optindex { OPT_ALL, OPT_NAME, OPT_SIZE, OPT_TYPE, OPT_PREC, OPT_SCALE, OPT_NULLOK };

    int tcl_return = TCL_OK;

    if (objc == 1 || objc > 3) {
        Tcl_WrongNumArgs(interp, objc, objv, "stm_handle ?-option?");
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    if (objc == 3) {
        if (Tcl_GetIndexFromObj(interp, objv[2], (const char **) options, "option", 0, &mode)) {
            tcl_return = TCL_ERROR;
            goto common_exit;
        }
    }

    stmHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash, Tcl_GetStringFromObj(objv[1], NULL));

    if (stmHashPtr == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": handle ", objv[1], " not open");
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);

    oResult = Tcl_GetObjResult(interp);
    oCols = (Tcl_Obj **) ckalloc(oColslen * sizeof(*oCols));

    /*
     * If PL/SQL, use bind_list else use col_list.
     */
    if (StmPtr->sqltype == OCI_STMT_BEGIN || StmPtr->sqltype == OCI_STMT_DECLARE) {
        ColPtr = StmPtr->bind_list;
    } else {
        ColPtr = StmPtr->col_list;
    }

    for (col = ColPtr; col != NULL; col = col->next) {

        oColsc = 0;
        if (mode == OPT_ALL || mode == OPT_NAME) {
            oCols[oColsc++] = Tcl_NewStringObj((char *) col->column.name, -1);
        }
        if (mode == OPT_ALL || mode == OPT_SIZE) {
            oCols[oColsc++] = Tcl_NewIntObj(col->column.size);
        }

        if (mode == OPT_ALL || mode == OPT_TYPE) {
            oCols[oColsc++] = Tcl_NewStringObj(Tcl_DStringValue(&col->column.typename),
                                               Tcl_DStringLength(&col->column.typename));
        }

        if (mode == OPT_ALL || mode == OPT_PREC) {
            if (col->column.typecode == 2) {
                oCols[oColsc++] = Tcl_NewIntObj(col->column.prec);
            } else {
                oCols[oColsc++] = Tcl_NewStringObj("", -1);
                ;
            }
        }

        if (mode == OPT_ALL || mode == OPT_SCALE) {
            if (col->column.typecode == 2) {
                oCols[oColsc++] = Tcl_NewIntObj(col->column.scale);
            } else {
                oCols[oColsc++] = Tcl_NewStringObj("", -1);
                ;
            }
        }

        if (mode == OPT_ALL || mode == OPT_NULLOK) {
            oCols[oColsc++] = Tcl_NewIntObj(col->column.nullok);
        }

        if (mode == OPT_ALL) {
            Tcl_ListObjAppendElement(interp, oResult, Tcl_NewListObj(oColslen, oCols));
        } else {
            Tcl_ListObjAppendElement(interp, oResult, oCols[0]);
        }
    }

common_exit:

    if (oCols)
        ckfree((char *) oCols);

    return tcl_return;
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

    /* column name */
    rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &namep,
                     (ub4 *) &column->namesz, (ub4) OCI_ATTR_NAME, (OCIError *) errhp);

    if (rc != OCI_SUCCESS) {
        return rc;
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

    /* data type name */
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
