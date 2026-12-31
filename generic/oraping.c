/*
 * oraping.c
 *
 * Oracle interface to Tcl
 *
 * Copyright 2026 Todd M. Helfter
 *
 * See the file "license.terms" for information on usage and redistribution
 * of this file, and for a DISCLAIMER OF ALL WARRANTIES.
 */

#include "oratclInt.h"
#include "oratclTypes.h"
#include "oratclExtern.h"

int
Oratcl_Ping(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *state = (OratclState *) clientData;
    Tcl_HashEntry *entry;
    OratclLogs *log;
    sword rc;

    if (objc != 2) {
        Tcl_WrongNumArgs(interp, 1, objv, "logon-handle");
        return TCL_ERROR;
    }

    entry = Tcl_FindHashEntry(state->logHash, Tcl_GetString(objv[1]));
    if (entry == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": logon handle ", objv[1], " not valid");
        return TCL_ERROR;
    }

    log = (OratclLogs *) Tcl_GetHashValue(entry);
    if (Oratcl_AsyncReady(interp, objv[0], log, NULL, ORATCL_PENDING_PING) != TCL_OK) {
        return TCL_ERROR;
    }
    if (OCI_Ping == NULL) {
        Tcl_SetObjResult(interp, Tcl_NewStringObj("oraping: the Oracle client does not provide "
                                                  "OCIPing",
                                                  -1));
        Tcl_SetErrorCode(interp, "ORATCL", "UNSUPPORTED", "OCIPing", NULL);
        return TCL_ERROR;
    }

    Tcl_DStringSetLength(&log->ora_err, 0);
    log->ora_rc = OCI_SUCCESS;
    if (log->async) {
        log->pending_op = ORATCL_PENDING_PING;
        log->async_active = 1;
    }
    rc = OCI_Ping(log->svchp, log->errhp, OCI_DEFAULT);
    log->async_active = 0;
    if (rc == OCI_STILL_EXECUTING && log->async) {
        log->ora_rc = rc;
        Tcl_SetObjResult(interp, Tcl_NewIntObj(rc));
        return TCL_OK;
    }
    if (log->pending_op == ORATCL_PENDING_PING) {
        log->pending_op = ORATCL_PENDING_NONE;
    }
    if (rc == OCI_SUCCESS_WITH_INFO) {
        Oratcl_Checkerr(interp, log->errhp, rc, 0, &log->ora_rc, &log->ora_err);
    } else if (rc != OCI_SUCCESS) {
        if (rc == OCI_ERROR) {
            Oratcl_Checkerr(interp, log->errhp, rc, 1, &log->ora_rc, &log->ora_err);
        }
        if (rc != OCI_ERROR || Tcl_DStringLength(&log->ora_err) == 0) {
            log->ora_rc = (int) rc;
            Tcl_SetObjResult(interp,
                             Tcl_ObjPrintf("oraping: OCIPing failed (OCI status %d)", (int) rc));
            Tcl_DStringAppend(&log->ora_err, Tcl_GetStringResult(interp), -1);
        }
        return TCL_ERROR;
    }

    Tcl_SetObjResult(interp, Tcl_NewIntObj(0));
    return TCL_OK;
}
