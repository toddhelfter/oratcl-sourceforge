/*
 * orabreak.c
 *
 * Oracle interface to Tcl
 *
 * Copyright 2017 Todd M. Helfter
 *
 * See the file "license.terms" for information on usage and redistribution
 * of this file, and for a DISCLAIMER OF ALL WARRANTIES.
 *
 */

#include "oratclInt.h"
#include "oratclTypes.h"
#include "oratclExtern.h"

static int
Oratcl_BreakError(Tcl_Interp *interp, OratclLogs *log, OratclStms *stm, sword rc)
{
    int *code = stm != NULL ? &stm->ora_rc : &log->ora_rc;
    Tcl_DString *message = stm != NULL ? &stm->ora_err : &log->ora_err;

    if (rc == OCI_ERROR) {
        Oratcl_Checkerr(interp, log->errhp, rc, 1, code, message);
    }
    if (rc != OCI_ERROR || Tcl_DStringLength(message) == 0) {
        *code = (int) rc;
        Tcl_SetObjResult(interp,
                         Tcl_ObjPrintf("orabreak: OCI cancellation failed (status %d)", (int) rc));
        Tcl_DStringAppend(message, Tcl_GetStringResult(interp), -1);
    }
    return TCL_ERROR;
}

/*
 *----------------------------------------------------------------------
 * Oratcl_Break --
 *    Implements the orabreak command:
 *    usage: orabreak stm_handle
 *    usage: ::oratcl::orabreak stm_handle
 *
 *    results:
 *    return code from OCIBreak or OCIReset
 *      TCL_OK - handle is reset
 *      TCL_ERROR - wrong # args, or handle not opened,  OCI error
 *----------------------------------------------------------------------
 */

int
Oratcl_Break(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *stmHashPtr;
    OratclStms *StmPtr = NULL;
    OratclLogs *LogPtr;

    if (objc < 2) {
        Tcl_WrongNumArgs(interp, 1, objv, "stm_handle");
        return TCL_ERROR;
    }

    stmHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash, Tcl_GetStringFromObj(objv[1], NULL));

    if (stmHashPtr == NULL) {
        Tcl_HashEntry *logHashPtr =
            Tcl_FindHashEntry(OratclStatePtr->logHash, Tcl_GetString(objv[1]));

        if (logHashPtr == NULL ||
            (((OratclLogs *) Tcl_GetHashValue(logHashPtr))->pending_op == ORATCL_PENDING_NONE &&
             !((OratclLogs *) Tcl_GetHashValue(logHashPtr))->reset_required)) {
            Oratcl_ErrorMsg(interp, objv[0], ": handle ", objv[1], " not open");
            return TCL_ERROR;
        }
        LogPtr = (OratclLogs *) Tcl_GetHashValue(logHashPtr);
    } else {
        StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);
        LogPtr = (OratclLogs *) Tcl_GetHashValue(StmPtr->logHashPtr);
    }

    if (StmPtr != NULL) {
        StmPtr->ora_rc = 0;
        Tcl_DStringSetLength(&StmPtr->ora_err, 0);
    } else {
        LogPtr->ora_rc = 0;
        Tcl_DStringSetLength(&LogPtr->ora_err, 0);
    }

    if (LogPtr->async == 1) {
        sword rc;

        LogPtr->async_active = 1;
        do {
            rc = LogPtr->reset_required ? OCI_SUCCESS
                                        : OCI_Break((dvoid *) LogPtr->srvhp, LogPtr->errhp);
            if (rc == OCI_STILL_EXECUTING) {
                Tcl_Sleep(1);
            }
        } while (rc == OCI_STILL_EXECUTING);
        if (rc != OCI_SUCCESS) {
            LogPtr->async_active = 0;
            return Oratcl_BreakError(interp, LogPtr, StmPtr, rc);
        }

        LogPtr->reset_required = 1;
        do {
            rc = OCI_Reset((dvoid *) LogPtr->srvhp, LogPtr->errhp);
            if (rc == OCI_STILL_EXECUTING) {
                Tcl_Sleep(1);
            }
        } while (rc == OCI_STILL_EXECUTING);
        LogPtr->async_active = 0;

        if (rc != OCI_SUCCESS) {
            return Oratcl_BreakError(interp, LogPtr, StmPtr, rc);
        }
        LogPtr->reset_required = 0;
        if (LogPtr->pending_stm != NULL) {
            LogPtr->pending_stm->ora_rc = OCI_SUCCESS;
        }
        if (LogPtr->pending_stm == NULL) {
            LogPtr->ora_rc = OCI_SUCCESS;
            Tcl_DStringSetLength(&LogPtr->ora_err, 0);
        }
        LogPtr->pending_op = ORATCL_PENDING_NONE;
        LogPtr->pending_stm = NULL;
    }

    Tcl_SetObjResult(interp, Tcl_NewIntObj(0));

    return TCL_OK;
}
