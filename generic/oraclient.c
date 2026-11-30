/*
 * oraclient.c
 *
 * Oracle interface to Tcl
 *
 * Copyright 2026 Todd M. Helfter
 *
 * See the file "license.terms" for information on usage and redistribution
 * of this file, and for a DISCLAIMER OF ALL WARRANTIES.
 *
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "oratclInt.h"
#include "oratclTypes.h"
#include "oratclExtern.h"

/*
 * The settings of oraclient belong to the Oracle client library, not to a
 * connection or an interpreter: the library reads them once per process. They
 * are kept here, under a mutex because every interpreter (and so every thread)
 * of the process shares them.
 */

TCL_DECLARE_MUTEX(clientMutex)

/* set when the first OCI environment has been created; NLS_LANG is read at that moment */
static int clientStarted = 0;

/* NLS_LANG as the client read it, kept because changing the variable afterwards has no effect */
static char nlsAtStart[128];

/* the value the script chose for suppresserrorurl, or -1 if it did not choose one */
static int suppressUrl = -1;

enum { CLI_SUPPRESSURL, CLI_NLSLANG };

typedef struct {
    const char *name; /* must stay first: Tcl_GetIndexFromObjStruct reads it */
} ClientOpt;

/* the options in the order oraclient lists them; the NULL name ends the table */
static const ClientOpt clientOpts[] = {{"suppresserrorurl"}, {"nls_lang"}, {NULL}};

/*
 * Oratcl_ClientUsesUtf8 --
 *    Whether oralogon should create its OCI environment with the UTF-8 character
 *    set: yes unless NLS_LANG names a character set (the part after the dot), in
 *    which case the client uses that one. Tcl strings are UTF-8, so a client that
 *    falls back to US7ASCII turns every non-ASCII character into a question mark.
 *    Before the first logon this looks at ::env(NLS_LANG); afterwards at the value
 *    the client read then, which it keeps using whatever the variable says now.
 */

int
Oratcl_ClientUsesUtf8(Tcl_Interp *interp)
{
    char nls[sizeof(nlsAtStart)];
    const char *dot;
    int started;

    Tcl_MutexLock(&clientMutex);
    started = clientStarted;
    if (started) {
        snprintf(nls, sizeof(nls), "%s", nlsAtStart);
    }
    Tcl_MutexUnlock(&clientMutex);

    if (!started) {
        const char *live = Tcl_GetVar2(interp, "env", "NLS_LANG", TCL_GLOBAL_ONLY);

        snprintf(nls, sizeof(nls), "%s", live != NULL ? live : "");
    }
    dot = strchr(nls, '.');
    return dot == NULL || dot[1] == '\0';
}

/*
 * Oratcl_ClientStarted --
 *    Called by oralogon once it has created an OCI environment. From then on
 *    the Oracle client has read NLS_LANG, so it can no longer be changed.
 *    NLS_LANG is read through the interpreter's ::env, not with getenv, which
 *    could race with another thread changing the process environment.
 */

void
Oratcl_ClientStarted(Tcl_Interp *interp)
{
    const char *nls = Tcl_GetVar2(interp, "env", "NLS_LANG", TCL_GLOBAL_ONLY);

    Tcl_MutexLock(&clientMutex);
    if (!clientStarted) {
        clientStarted = 1;
        snprintf(nlsAtStart, sizeof(nlsAtStart), "%s", nls != NULL ? nls : "");
    }
    Tcl_MutexUnlock(&clientMutex);
}

/* Set OCI_ATTR_SUPPRESS_ERROR_URL on the logon's environment; the client applies it process-wide.
 */
static sword
Oratcl_SetUrlAttr(OratclLogs *LogPtr, int value)
{
    ub4 flag = (ub4) (value ? 1 : 0);

    return OCI_AttrSet((dvoid *) LogPtr->envhp, (ub4) OCI_HTYPE_ENV, (dvoid *) &flag, (ub4) 0,
                       (ub4) OCI_ATTR_SUPPRESS_ERROR_URL, (OCIError *) LogPtr->errhp);
}

/*
 * Oratcl_ClientApply --
 *    Called by oralogon for each new logon, before it attaches to the server,
 *    so that what the script chose with oraclient also applies to the errors of
 *    the logon itself (ORA-01017 and the like).
 */

void
Oratcl_ClientApply(OratclLogs *LogPtr)
{
    int want;

    Tcl_MutexLock(&clientMutex);
    want = suppressUrl;
    Tcl_MutexUnlock(&clientMutex);

    if (want >= 0) {
        /* a client that does not know the attribute never adds the URL, so a failure is harmless */
        (void) Oratcl_SetUrlAttr(LogPtr, want);
    }
}

/* Whether the Oracle client knows OCI_ATTR_SUPPRESS_ERROR_URL (23c and later). */
static int
Oratcl_UrlAttrSupported(OratclLogs *LogPtr)
{
    ub4 flag = 0;

    return OCI_AttrGet((dvoid *) LogPtr->envhp, (ub4) OCI_HTYPE_ENV, (dvoid *) &flag, (ub4 *) NULL,
                       (ub4) OCI_ATTR_SUPPRESS_ERROR_URL,
                       (OCIError *) LogPtr->errhp) == OCI_SUCCESS;
}

/*
 * Oratcl_IsNlsLang --
 *    Returns 1 if s has the form of NLS_LANG, language_territory.characterset,
 *    where each of the three parts may be left out: a language and a territory
 *    are letters (and spaces), a character set letters, digits, _ and -. A
 *    character set alone needs its leading dot (.AL32UTF8).
 */

static int
Oratcl_IsNlsLang(const char *s)
{
    const char *p = s;

    if (*s == '\0') {
        return 0;
    }
    while (isalpha((unsigned char) *p) || *p == ' ') {
        p++;
    }
    if (*p == '_') {
        p++;
        if (!isalpha((unsigned char) *p)) {
            return 0;
        }
        while (isalpha((unsigned char) *p) || *p == ' ') {
            p++;
        }
    }
    if (*p == '.') {
        p++;
        if (!isalnum((unsigned char) *p)) {
            return 0;
        }
        while (isalnum((unsigned char) *p) || *p == '_' || *p == '-') {
            p++;
        }
    }
    return *p == '\0';
}

/*
 * The NLS_LANG in effect, or the empty string if there is none: before the first
 * logon the environment variable (which the client will read), afterwards what the
 * client read, whatever the variable says now.
 */
static Tcl_Obj *
Oratcl_GetNlsLang(Tcl_Interp *interp)
{
    Tcl_Obj *value;
    int started;

    Tcl_MutexLock(&clientMutex);
    started = clientStarted;
    if (started) {
        value = Tcl_NewStringObj(nlsAtStart, -1);
    }
    Tcl_MutexUnlock(&clientMutex);
    if (started) {
        return value;
    }

    value = Tcl_GetVar2Ex(interp, "env", "NLS_LANG", TCL_GLOBAL_ONLY);
    return value != NULL ? Tcl_DuplicateObj(value) : Tcl_NewObj();
}

static int
Oratcl_SetNlsLang(Tcl_Interp *interp, Tcl_Obj *cmdObj, Tcl_Obj *valueObj)
{
    const char *value = Tcl_GetString(valueObj);
    Tcl_Obj *current;
    int started;
    int same;

    /* the empty string removes NLS_LANG, so the client falls back to its default */
    if (*value != '\0' && !Oratcl_IsNlsLang(value)) {
        Tcl_SetObjResult(interp,
                         Tcl_ObjPrintf("%s: nls_lang \"%s\" is not valid; use "
                                       "language_territory.characterset, and for a character set "
                                       "alone put a dot first, as in .AL32UTF8",
                                       Tcl_GetString(cmdObj), value));
        return TCL_ERROR;
    }

    Tcl_MutexLock(&clientMutex);
    started = clientStarted;
    Tcl_MutexUnlock(&clientMutex);

    current = Oratcl_GetNlsLang(interp);
    same = strcmp(Tcl_GetString(current), value) == 0;
    Tcl_DecrRefCount(current);

    if (started && !same) {
        Tcl_SetObjResult(interp,
                         Tcl_ObjPrintf("%s: nls_lang can only be changed before the first "
                                       "oralogon, because the Oracle client reads NLS_LANG once "
                                       "per process",
                                       Tcl_GetString(cmdObj)));
        return TCL_ERROR;
    }

    if (*value == '\0') {
        (void) Tcl_UnsetVar2(interp, "env", "NLS_LANG", TCL_GLOBAL_ONLY);
    } else if (Tcl_SetVar2Ex(interp, "env", "NLS_LANG", valueObj, TCL_GLOBAL_ONLY) == NULL) {
        return TCL_ERROR;
    }
    return TCL_OK;
}

/* Whether error messages leave out the "Help: <url>" line: the script's choice, else the
 * environment's. */
static int
Oratcl_GetSuppressUrl(Tcl_Interp *interp)
{
    int value;

    Tcl_MutexLock(&clientMutex);
    value = suppressUrl;
    Tcl_MutexUnlock(&clientMutex);

    if (value < 0) {
        const char *env = Tcl_GetVar2(interp, "env", "ORA_SUPPRESS_ERROR_URL", TCL_GLOBAL_ONLY);
        if (env == NULL || Tcl_GetBoolean(NULL, env, &value) != TCL_OK) {
            value = 0;
        }
    }
    return value ? 1 : 0;
}

static int
Oratcl_SetSuppressUrl(Tcl_Interp *interp, const OratclState *OratclStatePtr, Tcl_Obj *cmdObj,
                      Tcl_Obj *valueObj)
{
    Tcl_HashSearch search;
    Tcl_HashEntry *entryPtr;
    OratclLogs *LogPtr = NULL;
    int value;

    if (Tcl_GetBooleanFromObj(NULL, valueObj, &value) != TCL_OK) {
        Tcl_SetObjResult(
            interp, Tcl_ObjPrintf("%s: suppresserrorurl: expected boolean value but got \"%s\"",
                                  Tcl_GetString(cmdObj), Tcl_GetString(valueObj)));
        return TCL_ERROR;
    }

    /* with a logon open, an old client can be told so; without one, the logon applies it */
    entryPtr = Tcl_FirstHashEntry(OratclStatePtr->logHash, &search);
    if (entryPtr != NULL) {
        LogPtr = (OratclLogs *) Tcl_GetHashValue(entryPtr);
        if (value && !Oratcl_UrlAttrSupported(LogPtr)) {
            Tcl_SetObjResult(interp,
                             Tcl_ObjPrintf("%s: suppresserrorurl is not supported by this Oracle "
                                           "client",
                                           Tcl_GetString(cmdObj)));
            return TCL_ERROR;
        }
    }

    Tcl_MutexLock(&clientMutex);
    suppressUrl = value ? 1 : 0;
    Tcl_MutexUnlock(&clientMutex);

    if (LogPtr != NULL) {
        (void) Oratcl_SetUrlAttr(LogPtr, value);
    }
    return TCL_OK;
}

/* The value of one option. */
static Tcl_Obj *
Oratcl_ClientGet(Tcl_Interp *interp, int index)
{
    if (index == CLI_SUPPRESSURL) {
        return Tcl_NewBooleanObj(Oratcl_GetSuppressUrl(interp));
    }
    return Oratcl_GetNlsLang(interp);
}

/*
 *----------------------------------------------------------------------
 *
 * Oratcl_Client --
 *    Implements the oraclient command:
 *    usage: oraclient ?optionName? ?value?
 *
 *    The settings of the Oracle client library, which apply to the whole
 *    process rather than to a statement handle (see oraconfig for those).
 *
 *    results:
 *    no arguments:  list of alternating option names and values
 *    one option:    the current value of that option
 *    option/value:  sets the option
 *      TCL_OK -
 *      TCL_ERROR -
 *----------------------------------------------------------------------
 */

int
Oratcl_Client(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    const OratclState *OratclStatePtr = (OratclState *) clientData;
    int index;

    if (objc > 3) {
        Tcl_WrongNumArgs(interp, 1, objv, "?optionName? ?value?");
        return TCL_ERROR;
    }

    if (objc == 1) {
        Tcl_Obj *list = Tcl_NewListObj(0, NULL);
        int i;

        for (i = 0; clientOpts[i].name != NULL; i++) {
            Tcl_ListObjAppendElement(interp, list, Tcl_NewStringObj(clientOpts[i].name, -1));
            Tcl_ListObjAppendElement(interp, list, Oratcl_ClientGet(interp, i));
        }
        Tcl_SetObjResult(interp, list);
        return TCL_OK;
    }

    if (Tcl_GetIndexFromObjStruct(interp, objv[1], clientOpts, sizeof(ClientOpt), "optionName",
                                  TCL_EXACT, &index) != TCL_OK) {
        return TCL_ERROR;
    }

    if (objc == 2) {
        Tcl_SetObjResult(interp, Oratcl_ClientGet(interp, index));
        return TCL_OK;
    }

    if (index == CLI_SUPPRESSURL) {
        return Oratcl_SetSuppressUrl(interp, OratclStatePtr, objv[0], objv[2]);
    }
    return Oratcl_SetNlsLang(interp, objv[0], objv[2]);
}
