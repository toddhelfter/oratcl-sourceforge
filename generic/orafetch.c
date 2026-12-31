/*
 * orafetch.c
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
#include "oratcl.h"

/*
 *----------------------------------------------------------------------
 * Oratcl_Fetch --
 *    Implements the orafetch command:
 *    usage: orafetch statement-handle ?options? ...
 *
 * Results:
 *    return code from OCI_StmtFetch
 *      TCL_OK - handle is opened
 *      TCL_ERROR - wrong # args, or handle not opened
 *----------------------------------------------------------------------
 */

int
Oratcl_Fetch(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *stmHashPtr;
    OratclStms *StmPtr;
    OratclLogs *LogPtr;

    int ca = 0;
    int i;
    OratclCols *ColPtr;
    OratclCols *col;
    sword rc;
    int hashType = 1; /* default use column name for array index */

    int option;
    static const char *options[] = {"-datavariable", "-dataarray",     "-command",
                                    "-indexbyname",  "-indexbynumber", NULL};
    enum optindex { OPT_DVAR, OPT_DARR, OPT_EVAL, OPT_IBNA, OPT_IBNU };

    Tcl_Obj *dvarObjPtr = NULL;
    Tcl_Obj *avarObjPtr = NULL;
    Tcl_Obj *evalObjPtr = NULL;
    Tcl_Obj **target;

    int objix;
    int tcl_return = TCL_OK;

    if (objc < 2) {
        Tcl_WrongNumArgs(interp, 1, objv, "statement-handle ?options ...?");
        return TCL_ERROR;
    }

    stmHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash, Tcl_GetString(objv[1]));

    if (stmHashPtr == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": handle ", objv[1], " not open");
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);
    LogPtr = (OratclLogs *) Tcl_GetHashValue(StmPtr->logHashPtr);

    if (Oratcl_AsyncReady(interp, objv[0], LogPtr, StmPtr, ORATCL_PENDING_FETCH) != TCL_OK) {
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    for (objix = 2; objix < objc; objix++) {
        if (Tcl_GetIndexFromObj(interp, objv[objix], (const char **) options, "option", 0,
                                &option)) {
            tcl_return = TCL_ERROR;
            goto common_exit;
        }
        switch (option) {
        case OPT_IBNA:
            hashType = 1;
            break;
        case OPT_IBNU:
            hashType = 0;
            break;
        case OPT_DVAR:
        case OPT_DARR:
        case OPT_EVAL:
            if (objix + 1 >= objc) {
                Oratcl_ErrorMsg(interp, objv[0], ": option ", objv[objix], " requires an argument");
                tcl_return = TCL_ERROR;
                goto common_exit;
            }
            target = (option == OPT_DVAR)   ? &dvarObjPtr
                     : (option == OPT_DARR) ? &avarObjPtr
                                            : &evalObjPtr;
            /* a repeated option replaces the earlier value and releases its reference */
            if (*target) {
                Tcl_DecrRefCount(*target);
            }
            *target = objv[++objix];
            Tcl_IncrRefCount(*target);
            break;
        default:
            /*NOTREACHED*/
            break;
        }
    }

    /*
     * If PL/SQL, use bind_list else use col_list.
     */
    if (StmPtr->sqltype == OCI_STMT_BEGIN || StmPtr->sqltype == OCI_STMT_DECLARE) {
        ColPtr = StmPtr->bind_list;
    } else {
        ColPtr = StmPtr->col_list;
    }

    StmPtr->ora_rc = 0;
    Tcl_DStringSetLength(&StmPtr->ora_err, 0);

    /* check if already exhausted */

    if (StmPtr->fetch_end && StmPtr->append_cnt >= StmPtr->fetch_cnt && StmPtr->fetch_cnt > 0) {
        Tcl_SetObjResult(interp, Tcl_NewIntObj(NO_DATA_FOUND));
        StmPtr->ora_rc = NO_DATA_FOUND;
        tcl_return = TCL_OK;
        goto common_exit;
    }

    if (StmPtr->fetchidx >= StmPtr->fetchmem) {

        if (LogPtr->pending_op != ORATCL_PENDING_FETCH) {
            for (col = ColPtr; col != NULL; col = col->next) {
                for (i = 0; i < StmPtr->fetchmem; i++) {
                    col->rcodep[i] = 0;
                    col->rlenp[i] = 0;
                }
            }
        }

        if (LogPtr->async == 1) {
            LogPtr->pending_op = ORATCL_PENDING_FETCH;
            LogPtr->pending_stm = StmPtr;
            LogPtr->async_active = 1;
        }
        rc = OCI_StmtFetch(StmPtr->stmhp, LogPtr->errhp, StmPtr->fetchmem, OCI_FETCH_NEXT,
                           OCI_DEFAULT);
        LogPtr->async_active = 0;

        if (rc == OCI_STILL_EXECUTING) {
            StmPtr->ora_rc = rc;
            Tcl_SetObjResult(interp, Tcl_NewIntObj(rc));
            tcl_return = TCL_OK;
            goto common_exit;
        }

        if (LogPtr->pending_op == ORATCL_PENDING_FETCH && LogPtr->pending_stm == StmPtr) {
            LogPtr->pending_op = ORATCL_PENDING_NONE;
            LogPtr->pending_stm = NULL;
        }

        OCI_AttrGet((dvoid *) StmPtr->stmhp, (ub4) OCI_HTYPE_STMT, (ub4 *) &StmPtr->fetch_cnt, NULL,
                    OCI_ATTR_ROW_COUNT, LogPtr->errhp);

        if (rc == OCI_NO_DATA) {
            StmPtr->fetch_end = 1;
            if (StmPtr->append_cnt >= StmPtr->fetch_cnt) {
                Tcl_SetObjResult(interp, Tcl_NewIntObj(NO_DATA_FOUND));
                StmPtr->ora_rc = NO_DATA_FOUND;
                tcl_return = TCL_OK;
                goto common_exit;
            }

        } else if (rc == OCI_SUCCESS || rc == OCI_SUCCESS_WITH_INFO) {
            /* Null Statement */
        } else {
            StmPtr->fetch_cnt = 0;
            StmPtr->fetchidx = 0;
            StmPtr->fetch_end = 1;
            Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
            tcl_return = TCL_ERROR;
            goto common_exit;
        }

        StmPtr->fetchidx = 0;
    }

    if (LogPtr->async) {
        LogPtr->async_active = 1;
    }
    ca = Oratcl_ColAppend(interp, StmPtr, dvarObjPtr, avarObjPtr, hashType);
    if (LogPtr->async) {
        LogPtr->async_active = 0;
    }
    if (ca < 0) {
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    /* preserve the result we have set for this command */

    if (evalObjPtr) {
        tcl_return = Tcl_EvalObjEx(interp, evalObjPtr, 0);
        if (tcl_return == TCL_OK) {
            Tcl_SetObjResult(interp, Tcl_NewIntObj(0));
        }
    }

common_exit:

    if (dvarObjPtr) {
        Tcl_DecrRefCount(dvarObjPtr);
    }
    if (avarObjPtr) {
        Tcl_DecrRefCount(avarObjPtr);
    }
    if (evalObjPtr) {
        Tcl_DecrRefCount(evalObjPtr);
    }

    return tcl_return;
}
