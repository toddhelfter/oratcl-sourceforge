/*
 * oralogon.c
 *
 * Oracle interface to Tcl
 *
 * Copyright 2017-2026 Todd M. Helfter
 *
 * See the file "license.terms" for information on usage and redistribution
 * of this file, and for a DISCLAIMER OF ALL WARRANTIES.
 *
 */

#include <string.h>

#include "oratclInt.h"
#include "oratclTypes.h"
#include "oratclExtern.h"

sb4 callback_fn(dvoid *, dvoid *, dvoid *, ub4, ub4);

/*
 * Zero a buffer in a way the optimizer cannot drop. A plain memset() right
 * before ckfree() is removed at -O2, which left credentials in freed memory.
 */
static void
Oratcl_Scrub(void *buf, size_t len)
{
    volatile unsigned char *p = (volatile unsigned char *) buf;

    while (len--) {
        *p++ = 0;
    }
}

/*
 *----------------------------------------------------------------------
 * Oratcl_Logon --
 *    Implements the oralogon command:
 *    usage: oralogon connect_string ?-async? ?-failovercallback <procname>?
 *    connect_string should be a valid oracle logon string:
 *         name
 *         name/password
 *         name@d:dbname
 *         name/password@d:dbname
 *       sysdba
 *       sysoper
 *
 *    results:
 *    handle - a character string of newly open logon handle
 *      TCL_OK - connect successful
 *      TCL_ERROR - connect not successful - error message returned
 *----------------------------------------------------------------------
 */

int
Oratcl_Logon(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    OCIFocbkStruct failover;
    int i;
    Tcl_HashEntry *logHashPtr = NULL;
    OratclLogs *LogPtr = NULL;
    int new;

    static char *OraHandlePrefix = "oratcl";

    int tcl_return = TCL_OK;

    char *con_str = NULL;
    char *cpy_str = NULL;
    char *cpy_pos1 = NULL;
    char *cpy_pos2 = NULL;
    Tcl_Size con_len = 0;
    sword rc = 0;

    int attached = 0;

    char *ora_name = NULL;
    char *ora_pass = NULL;
    char *ora_conn = NULL;

    size_t ora_namelen = 0;
    size_t ora_passlen = 0;
    size_t ora_connlen = 0;

    ub4 oci_cred = OCI_CRED_RDBMS;
    ub4 oci_conn = OCI_DEFAULT;
    ub4 envmode;

    Tcl_Obj *focbProc = NULL;
    const char *opt;
    char buf[25];

    if (objc < 2) {
        Tcl_WrongNumArgs(interp, 1, objv, "connect_string ?-async?");
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    LogPtr = (OratclLogs *) ckalloc(sizeof(OratclLogs));
    if (LogPtr == NULL) {
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    /* generate an lda name and put it in the hash table. */
    OratclStatePtr->logid++;
    (void) snprintf(buf, sizeof(buf), "%s%d", OraHandlePrefix, OratclStatePtr->logid);
    logHashPtr = Tcl_CreateHashEntry(OratclStatePtr->logHash, buf, &new);

    LogPtr->envhp = NULL;
    LogPtr->errhp = NULL;
    LogPtr->svchp = NULL;
    LogPtr->srvhp = NULL;
    LogPtr->usrhp = (OCISession *) 0;
    LogPtr->autocom = 0;
    LogPtr->async = 0;
    LogPtr->pending_op = ORATCL_PENDING_NONE;
    LogPtr->async_active = 0;
    LogPtr->reset_required = 0;
    LogPtr->cancel_drained = 0;
    LogPtr->pending_stm = NULL;
    LogPtr->pending_mode = OCI_DEFAULT;
    LogPtr->pending_args = NULL;
    LogPtr->pending_proc = NULL;
    memset(LogPtr->trace_labels, 0, sizeof(LogPtr->trace_labels));
    LogPtr->ora_rc = OCI_SUCCESS;
    LogPtr->failovercallback = NULL;
    LogPtr->interp = NULL;
    Tcl_DStringInit(&LogPtr->ora_err);
    LogPtr->logid = OratclStatePtr->logid;

    Tcl_SetHashValue(logHashPtr, LogPtr);

    con_str = Tcl_GetStringFromObj(objv[1], &con_len);
    cpy_str = ckalloc(con_len + 1);
    if (cpy_str == NULL) {
        tcl_return = TCL_ERROR;
        goto common_exit;
    }
    memcpy(cpy_str, con_str, con_len);
    cpy_str[con_len] = '\0';

    /* break the connect string into components. */
    cpy_pos1 = strchr(cpy_str, '/');
    cpy_pos2 = strchr(cpy_str, '@');

    if (cpy_pos1 != NULL && cpy_pos2 != NULL) {
        *cpy_pos1 = '\0';
        *cpy_pos2 = '\0';
        ora_name = cpy_str;
        ora_pass = cpy_pos1 + 1;
        ora_conn = cpy_pos2 + 1;
    } else if (cpy_pos1 != NULL) {
        *cpy_pos1 = '\0';
        ora_name = cpy_str;
        ora_pass = cpy_pos1 + 1;
    } else if (cpy_pos2 != NULL) {
        *cpy_pos2 = '\0';
        ora_name = cpy_str;
        ora_conn = cpy_pos2 + 1;
    } else {
        if (strcasecmp(cpy_str, "sysdba") == 0) {
            oci_conn = OCI_SYSDBA;
            ora_name = "";
            ora_pass = "";
        } else if (strcasecmp(cpy_str, "sysoper") == 0) {
            oci_conn = OCI_SYSOPER;
            ora_name = "";
            ora_pass = "";
        } else if (strcasecmp(cpy_str, "sysasm") == 0) {
            oci_conn = OCI_SYSASM;
            ora_name = "";
            ora_pass = "";
        } else {
            ora_name = cpy_str;
        }
    }

    /*
     * check for options: AS SYSDBA | SYSOPER | SYSASM, -async and
     * -failovercallback <procname>. They are all validated here, before any
     * OCI call, so a bad option cannot leave a half-open connection behind.
     */
    for (i = 2; i < objc; i++) {
        opt = Tcl_GetString(objv[i]);

        if (0 == strcasecmp(opt, "-sysdba")) {
            oci_conn = OCI_SYSDBA;
        }

        if (0 == strcasecmp(opt, "-sysoper")) {
            oci_conn = OCI_SYSOPER;
        }

        if (0 == strcasecmp(opt, "-sysasm")) {
            oci_conn = OCI_SYSASM;
        }

        if (0 == strcmp(opt, "-async")) {
            LogPtr->async = 1;
        }

        if (0 == strcmp(opt, "-failovercallback")) {
            if (i + 1 >= objc) {
                Oratcl_ErrorMsg(interp, objv[0], ": -failovercallback requires a procedure name",
                                (Tcl_Obj *) NULL, (char *) NULL);
                tcl_return = TCL_ERROR;
                goto common_exit;
            }
            focbProc = objv[++i];
        }
    }

    if (ora_name)
        ora_namelen = strlen(ora_name);

    if (ora_pass)
        ora_passlen = strlen(ora_pass);

    if (ora_conn)
        ora_connlen = strlen(ora_conn);

    /* Tcl 9 is always threaded, so OCI must be too */
    envmode = OCI_OBJECT | OCI_THREADED;

    if (Oratcl_ClientUsesUtf8(interp)) {
        /* NLS_LANG names no character set: talk UTF-8, which is what Tcl strings are */
        rc = OCI_EnvNlsCreate((OCIEnv **) &LogPtr->envhp, envmode, (dvoid *) 0, NULL, NULL, NULL, 0,
                              (dvoid *) 0, (ub2) OCI_AL32UTF8ID, (ub2) OCI_AL32UTF8ID);
    } else {
        rc = OCI_EnvCreate((OCIEnv **) &LogPtr->envhp, envmode, (dvoid *) 0, NULL, NULL, NULL, 0,
                           (dvoid *) 0);
    }

    if (rc != OCI_SUCCESS) {
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    /* the client has read NLS_LANG by now, so oraclient can no longer change it */
    Oratcl_ClientStarted(interp);

    (void) OCI_HandleAlloc((const dvoid *) LogPtr->envhp, (dvoid **) (dvoid *) &LogPtr->errhp,
                           OCI_HTYPE_ERROR, (size_t) 0, (dvoid **) 0);

    /* settings chosen with oraclient, applied before the logon can fail */
    Oratcl_ClientApply(LogPtr);

    /* server contexts */
    (void) OCI_HandleAlloc((const dvoid *) LogPtr->envhp, (dvoid **) (dvoid *) &LogPtr->srvhp,
                           OCI_HTYPE_SERVER, (size_t) 0, (dvoid **) 0);

    (void) OCI_HandleAlloc((const dvoid *) LogPtr->envhp, (dvoid **) (dvoid *) &LogPtr->svchp,
                           OCI_HTYPE_SVCCTX, (size_t) 0, (dvoid **) 0);

    /*
     * Attach to Server
     */

    rc = OCI_ServerAttach(LogPtr->srvhp, LogPtr->errhp, (text *) ora_conn, (sb4) ora_connlen,
                          OCI_DEFAULT);

    if (rc != OCI_SUCCESS) {
        tcl_return = TCL_ERROR;
        goto common_exit;
    }
    attached = 1;

    /*
     * set attribute server context in the service context
     */

    rc = OCI_AttrSet((dvoid *) LogPtr->svchp, OCI_HTYPE_SVCCTX, (dvoid *) LogPtr->srvhp, (ub4) 0,
                     OCI_ATTR_SERVER, (OCIError *) LogPtr->errhp);

    if (rc != OCI_SUCCESS) {
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    /*
     * allocate a session handle
     */

    rc = OCI_HandleAlloc((dvoid *) LogPtr->envhp, (dvoid **) (dvoid *) &LogPtr->usrhp,
                         (ub4) OCI_HTYPE_SESSION, (size_t) 0, (dvoid **) 0);

    if (rc != OCI_SUCCESS) {
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    /*
     * set the username attribute
     */

    rc = OCI_AttrSet((dvoid *) LogPtr->usrhp, (ub4) OCI_HTYPE_SESSION, (dvoid *) ora_name,
                     (ub4) ora_namelen, (ub4) OCI_ATTR_USERNAME, LogPtr->errhp);

    if (rc != OCI_SUCCESS) {
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    /*
     * set the password attribute
     */

    rc = OCI_AttrSet((dvoid *) LogPtr->usrhp, (ub4) OCI_HTYPE_SESSION, (dvoid *) ora_pass,
                     (ub4) ora_passlen, (ub4) OCI_ATTR_PASSWORD, LogPtr->errhp);

    if (rc != OCI_SUCCESS) {
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    rc = OCI_AttrSet((dvoid *) LogPtr->usrhp, (ub4) OCI_HTYPE_SESSION, (dvoid *) PACKAGE_NAME,
                     (ub4) strlen(PACKAGE_NAME), (ub4) OCI_ATTR_DRIVER_NAME, LogPtr->errhp);

    if (rc != OCI_SUCCESS) {
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    if ((ora_namelen + ora_passlen) == 0) {
        oci_cred = OCI_CRED_EXT;
    }

    rc = OCI_SessionBegin(LogPtr->svchp, LogPtr->errhp, LogPtr->usrhp, (ub4) oci_cred,
                          (ub4) oci_conn);

    if (rc == OCI_SUCCESS_WITH_INFO) {
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 0, &LogPtr->ora_rc, &LogPtr->ora_err);
    } else if (rc != OCI_SUCCESS) {
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    if (focbProc != NULL) {
        Tcl_Obj *cbListObj;
        char *cbStr;
        Tcl_Size cbLen;

        /* store as proper Tcl list: {procname handle} */
        cbListObj = Tcl_NewListObj(0, NULL);
        Tcl_ListObjAppendElement(interp, cbListObj, focbProc);
        Tcl_ListObjAppendElement(interp, cbListObj, Tcl_NewStringObj(buf, -1));
        Tcl_IncrRefCount(cbListObj);
        cbStr = Tcl_GetStringFromObj(cbListObj, &cbLen);
        LogPtr->failovercallback = ckalloc(cbLen + 1);
        memcpy(LogPtr->failovercallback, cbStr, cbLen + 1);
        Tcl_DecrRefCount(cbListObj);
        LogPtr->interp = interp;
        failover.fo_ctx = (dvoid *) LogPtr;
        failover.callback_function = &callback_fn;

        /* OCI callback registration */
        rc = OCI_AttrSet(LogPtr->srvhp, (ub4) OCI_HTYPE_SERVER, (dvoid *) &failover, (ub4) 0,
                         (ub4) OCI_ATTR_FOCBK, LogPtr->errhp);

        if (rc != OCI_SUCCESS) {
            tcl_return = TCL_ERROR;
            goto common_exit;
        }
    }

    if (LogPtr->async == 1) {
        rc = OCI_AttrSet((dvoid *) LogPtr->srvhp, (ub4) OCI_HTYPE_SERVER, (dvoid *) 0, (ub4) 0,
                         (ub4) OCI_ATTR_NONBLOCKING_MODE, LogPtr->errhp);
        if (rc != OCI_SUCCESS) {
            tcl_return = TCL_ERROR;
            goto common_exit;
        }
    }

    rc = OCI_AttrSet((dvoid *) LogPtr->svchp, (ub4) OCI_HTYPE_SVCCTX, (dvoid *) LogPtr->usrhp,
                     (ub4) 0, (ub4) OCI_ATTR_SESSION, LogPtr->errhp);

    if (rc != OCI_SUCCESS) {
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    Tcl_SetObjResult(interp, Tcl_NewStringObj(buf, -1));

common_exit:

    if (tcl_return == TCL_ERROR) {

        if (rc != OCI_SUCCESS) {
            Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &LogPtr->ora_rc, &LogPtr->ora_err);
        }

        if (attached) {
            (void) OCI_ServerDetach(LogPtr->srvhp, LogPtr->errhp, (ub4) OCI_DEFAULT);
        }

        if (logHashPtr) {
            Tcl_DeleteHashEntry(logHashPtr);
        }

        if (LogPtr) {
            Oratcl_LogFree(LogPtr);
        }
    }

    if (cpy_str != NULL) {
        Oratcl_Scrub(cpy_str, (size_t) con_len);
        ckfree(cpy_str);
    }

    return tcl_return;
}

/*
 *----------------------------------------------------------------------
 * TAF Callback
 *----------------------------------------------------------------------
 */
sb4
callback_fn(dvoid *svchp, dvoid *envhp, dvoid *fo_ctx, ub4 fo_type, ub4 fo_event)
{
    int res;
    sb4 retry = 0;
    Tcl_Size cbObjc;
    Tcl_Obj **cbObjv;
    Tcl_Obj *cmdObj;

    OratclLogs *LogPtr = (OratclLogs *) fo_ctx;

    /* required by the OCI callback signature, not needed here */
    (void) svchp;
    (void) envhp;

    /*
     * Build the command as a Tcl list: {procname handle fo_type fo_event}
     * failovercallback contains "procname handle" from registration.
     * Using a list avoids script injection and buffer overflow.
     */
    cmdObj = Tcl_NewStringObj(LogPtr->failovercallback, -1);
    Tcl_IncrRefCount(cmdObj);

    if (Tcl_ListObjAppendElement(LogPtr->interp, cmdObj, Tcl_NewIntObj((int) fo_type)) != TCL_OK ||
        Tcl_ListObjAppendElement(LogPtr->interp, cmdObj, Tcl_NewIntObj((int) fo_event)) != TCL_OK) {
        Tcl_BackgroundError(LogPtr->interp);
        Tcl_DecrRefCount(cmdObj);
        return 0;
    }

    if (Tcl_ListObjGetElements(LogPtr->interp, cmdObj, &cbObjc, &cbObjv) != TCL_OK) {
        Tcl_BackgroundError(LogPtr->interp);
        Tcl_DecrRefCount(cmdObj);
        return 0;
    }

    res = Tcl_EvalObjv(LogPtr->interp, cbObjc, cbObjv, 0);
    if (res != TCL_OK) {
        Tcl_BackgroundError(LogPtr->interp);
    } else if (fo_event == OCI_FO_ERROR) {
        /*
         * Only OCI_FO_ERROR looks at the result: OCI_FO_RETRY asks the client to try the
         * failover again. Any other result, which an older callback is likely to leave
         * (the value of its last command), means no retry.
         */
        int answer = 0;

        if (Tcl_GetIntFromObj(NULL, Tcl_GetObjResult(LogPtr->interp), &answer) == TCL_OK &&
            answer == OCI_FO_RETRY) {
            retry = OCI_FO_RETRY;
        }
    }

    Tcl_DecrRefCount(cmdObj);

    return retry;
}
