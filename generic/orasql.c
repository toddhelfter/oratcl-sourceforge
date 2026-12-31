/*
 * orasql.c
 *
 * Oracle interface to Tcl
 *
 * Copyright 2017 Todd M. Helfter
 *
 * See the file "license.terms" for information on usage and redistribution
 * of this file, and for a DISCLAIMER OF ALL WARRANTIES.
 *
 */

#include <string.h>

#include "oratcl.h"
#include "oratclInt.h"
#include "oratclTypes.h"
#include "oratclExtern.h"

/*
 *----------------------------------------------------------------------
 * Oratcl_Sql --
 *    Implements the orasql command:
 *    usage: orasql stm_handle sql_string ?-parseonly? ?-commit?
 *
 *    results:
 *    return code from OCI_StmtExecute
 *      TCL_OK - handle is opened, sql executed ok
 *      TCL_ERROR - wrong # args, or handle not opened,  bad sql stmt
 *----------------------------------------------------------------------
 */

int
Oratcl_Sql(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    int parseonly = 0;
    char *p;

    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *stmHashPtr;
    OratclStms *StmPtr;
    OratclLogs *LogPtr = NULL;
    int postcommit = 0;
    Tcl_Obj *commitObjv[2];
    char *logHashKey;
    Tcl_Obj *res_obj;

    int tcl_return;

    if (objc < 3) {
        Tcl_WrongNumArgs(interp, 1, objv, "stm_handle sql_str ?-parseonly? | ?-commit?");
        return TCL_ERROR;
    }

    /* check for options and deprecated keywords */
    if (objc >= 4) {
        p = Tcl_GetStringFromObj(objv[3], NULL);
        if (*p == '-') {
            p++;
        }
        if (strcmp(p, "parseonly") == 0) {
            parseonly = 1;
        }
        if (strcmp(p, "commit") == 0) {
            postcommit = 1;
        }
    }

    stmHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash, Tcl_GetString(objv[1]));
    if (stmHashPtr != NULL) {
        StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);
        LogPtr = (OratclLogs *) Tcl_GetHashValue(StmPtr->logHashPtr);
    }

    if (LogPtr != NULL && LogPtr->pending_op == ORATCL_PENDING_COMMIT &&
        LogPtr->pending_stm == StmPtr) {
        goto postcommit_call;
    }

    if (LogPtr == NULL || LogPtr->pending_op != ORATCL_PENDING_EXEC ||
        LogPtr->pending_stm != StmPtr) {
        tcl_return = Oratcl_Parse(clientData, interp, objc, objv);
        if (tcl_return != TCL_OK || parseonly ||
            (LogPtr != NULL && LogPtr->pending_op == ORATCL_PENDING_PARSE)) {
            return tcl_return;
        }
    }

    tcl_return = Oratcl_Exec(clientData, interp, objc, objv);

    /*
     * Commit only a statement that executed. Committing after a failure would
     * replace the Oracle error message in the result with the commit's "0".
     */
    if (!postcommit || tcl_return != TCL_OK ||
        (LogPtr != NULL && LogPtr->pending_op == ORATCL_PENDING_EXEC)) {
        return tcl_return;
    }

postcommit_call:
    stmHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash, Tcl_GetStringFromObj(objv[1], NULL));
    if (stmHashPtr == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": stm_handle ", objv[1], " not open");
        return TCL_ERROR;
    }

    StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);
    logHashKey = Tcl_GetHashKey(OratclStatePtr->logHash, StmPtr->logHashPtr);

    res_obj = Tcl_NewStringObj((char *) logHashKey, -1);
    Tcl_IncrRefCount(res_obj);
    commitObjv[0] = objv[0];
    commitObjv[1] = res_obj;
    tcl_return = Oratcl_Commit(clientData, interp, 2, commitObjv);
    Tcl_DecrRefCount(res_obj);
    if (LogPtr != NULL && LogPtr->pending_op == ORATCL_PENDING_COMMIT) {
        LogPtr->pending_stm = StmPtr;
    }

    return tcl_return;
}
