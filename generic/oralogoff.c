/*
 * oralogoff.c
 *
 * Oracle interface to Tcl
 *
 * Copyright 2017-2026 Todd M. Helfter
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
 * Oratcl_Logoff --
 *    Implements the oralogoff command:
 *    usage: oralogon lda_handle
 *       lda_handle should be a valid, open lda handle from oralogon
 *
 *    results:
 *    null string
 *      TCL_OK - logoff successful
 *      TCL_ERROR - logoff not successful - error message returned
 *----------------------------------------------------------------------
 */

int
Oratcl_Logoff(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *logHashPtr;
    Tcl_HashEntry *stmHashPtr;
    OratclLogs *LogPtr;
    Tcl_HashSearch search;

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
    Tcl_DStringSetLength(&LogPtr->ora_err, 0);

    /* close the open statement handles for this connection */
    stmHashPtr = Tcl_FirstHashEntry(OratclStatePtr->stmHash, &search);
    while (stmHashPtr != NULL) {
        OratclStms *StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);

        if (StmPtr->logid == LogPtr->logid) {
            Oratcl_StmFree(StmPtr);
            Tcl_DeleteHashEntry(stmHashPtr);
            stmHashPtr = Tcl_FirstHashEntry(OratclStatePtr->stmHash, &search);
        } else {
            stmHashPtr = Tcl_NextHashEntry(&search);
        }
    }

    ORATCL_OCI_WAIT(LogPtr, rc,
                    OCI_SessionEnd(LogPtr->svchp, LogPtr->errhp, LogPtr->usrhp, OCI_DEFAULT));

    Oratcl_Checkerr(interp, LogPtr->errhp, rc, 0, &LogPtr->ora_rc, &LogPtr->ora_err);

    ORATCL_OCI_WAIT(LogPtr, rc, OCI_ServerDetach(LogPtr->srvhp, LogPtr->errhp, (ub4) OCI_DEFAULT));

    Oratcl_Checkerr(interp, LogPtr->errhp, rc, 0, &LogPtr->ora_rc, &LogPtr->ora_err);

    Oratcl_LogFree(LogPtr);

    Tcl_DeleteHashEntry(logHashPtr);

    Tcl_SetObjResult(interp, Tcl_NewIntObj(rc));

    return TCL_OK;
}
