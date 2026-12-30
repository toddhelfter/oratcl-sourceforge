/*
 * oracommit.c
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

/*
 *----------------------------------------------------------------------
 * Oratcl_Commit --
 *    Implements the oracommit command:
 *    usage: oracommit lda_handle
 *
 *    results:
 *    null string
 *      TCL_OK - transactions commited
 *      TCL_ERROR - wrong # args, or handle not opened,
 *----------------------------------------------------------------------
 */

int
Oratcl_Commit(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *logHashPtr;
    OratclLogs *LogPtr;
    sword rc;

    if (objc < 2) {
        Tcl_WrongNumArgs(interp, 1, objv, "lda_handle");
        return TCL_ERROR;
    }

    logHashPtr = Tcl_FindHashEntry(OratclStatePtr->logHash, Tcl_GetStringFromObj(objv[1], NULL));

    if (logHashPtr == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": lda_handle ", objv[1], " not valid");
        return TCL_ERROR;
    }

    LogPtr = (OratclLogs *) Tcl_GetHashValue(logHashPtr);
    if (Oratcl_AsyncReady(interp, objv[0], LogPtr,
                          LogPtr->pending_op == ORATCL_PENDING_COMMIT ? LogPtr->pending_stm : NULL,
                          ORATCL_PENDING_COMMIT) != TCL_OK) {
        return TCL_ERROR;
    }
    Tcl_DStringSetLength(&LogPtr->ora_err, 0);

    if (LogPtr->async) {
        LogPtr->pending_op = ORATCL_PENDING_COMMIT;
        LogPtr->async_active = 1;
    }
    rc = OCI_TransCommit((dvoid *) LogPtr->svchp, (dvoid *) LogPtr->errhp, (ub4) OCI_DEFAULT);
    LogPtr->async_active = 0;

    if (rc == OCI_STILL_EXECUTING && LogPtr->async) {
        LogPtr->ora_rc = rc;
        Tcl_SetObjResult(interp, Tcl_NewIntObj(rc));
        return TCL_OK;
    }
    if (LogPtr->pending_op == ORATCL_PENDING_COMMIT) {
        LogPtr->pending_op = ORATCL_PENDING_NONE;
        LogPtr->pending_stm = NULL;
    }

    if (rc != OCI_SUCCESS) {
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &LogPtr->ora_rc, &LogPtr->ora_err);
        return TCL_ERROR;
    }

    LogPtr->ora_rc = OCI_SUCCESS;
    Tcl_SetObjResult(interp, Tcl_NewIntObj(rc));

    return TCL_OK;
}
