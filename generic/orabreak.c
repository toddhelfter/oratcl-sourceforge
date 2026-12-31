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

sword
Oratcl_AsyncDrain(OratclLogs *log)
{
    OratclStms *stm = log->pending_stm;
    sword rc;

    do {
        switch (log->pending_op) {
        case ORATCL_PENDING_PING:
            rc = OCI_Ping(log->svchp, log->errhp, OCI_DEFAULT);
            break;
        case ORATCL_PENDING_PARSE:
            rc = OCI_StmtExecute(log->svchp, stm->stmhp, log->errhp, stm->iters, 0, NULL, NULL,
                                 OCI_DESCRIBE_ONLY);
            break;
        case ORATCL_PENDING_EXEC:
            rc = OCI_StmtExecute(log->svchp, stm->stmhp, log->errhp, stm->iters, 0, NULL, NULL,
                                 log->pending_mode);
            break;
        case ORATCL_PENDING_FETCH:
            rc = OCI_StmtFetch(stm->stmhp, log->errhp, stm->fetchmem, OCI_FETCH_NEXT, OCI_DEFAULT);
            break;
        case ORATCL_PENDING_COMMIT:
            rc = OCI_TransCommit(log->svchp, log->errhp, OCI_DEFAULT);
            break;
        case ORATCL_PENDING_ROLLBACK:
            rc = OCI_TransRollback(log->svchp, log->errhp, OCI_DEFAULT);
            break;
        default:
            return OCI_SUCCESS;
        }
        if (rc == OCI_STILL_EXECUTING) {
            Tcl_Sleep(1);
        }
    } while (rc == OCI_STILL_EXECUTING);
    return rc;
}

sb4
Oratcl_AsyncErrorCode(OratclLogs *log, sword rc)
{
    sb4 code = 0;
    text error[ORA_MSG_SIZE];

    if (rc == OCI_ERROR && OCI_ErrorGet(log->errhp, 1, NULL, &code, error, sizeof(error),
                                        OCI_HTYPE_ERROR) != OCI_SUCCESS) {
        return 0;
    }
    return code;
}

sword
Oratcl_AsyncReset(OratclLogs *log, int cancelled, int *pingFailed)
{
    sword rc;

    *pingFailed = 0;
    ORATCL_OCI_WAIT(log, rc, OCI_Reset(log->svchp, log->errhp));
    if (!cancelled || OCI_Ping == NULL || Oratcl_AsyncErrorCode(log, rc) != 1013) {
        return rc;
    }

    /* A failed reset can leave ORA-01013 pending until a round trip. */
    ORATCL_OCI_WAIT(log, rc, OCI_Ping(log->svchp, log->errhp, OCI_DEFAULT));
    if (rc != OCI_SUCCESS && rc != OCI_SUCCESS_WITH_INFO) {
        *pingFailed = 1;
        return rc;
    }
    ORATCL_OCI_WAIT(log, rc, OCI_Reset(log->svchp, log->errhp));
    return rc;
}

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
        int drainFailed = 0;
        int cancelled = 0;
        int pingFailed;
        Tcl_Obj *drainMessage = NULL;

        LogPtr->async_active = 1;
        do {
            rc = LogPtr->reset_required ? OCI_SUCCESS
                                        : OCI_Break((dvoid *) LogPtr->svchp, LogPtr->errhp);
            if (rc == OCI_STILL_EXECUTING) {
                Tcl_Sleep(1);
            }
        } while (rc == OCI_STILL_EXECUTING);
        if (rc != OCI_SUCCESS) {
            LogPtr->async_active = 0;
            return Oratcl_BreakError(interp, LogPtr, StmPtr, rc);
        }

        if (!LogPtr->reset_required) {
            LogPtr->reset_required = 1;
            LogPtr->cancel_drained = 0;
        }
        if (!LogPtr->cancel_drained) {
            sb4 errorCode;

            rc = Oratcl_AsyncDrain(LogPtr);
            if (rc != OCI_SUCCESS && rc != OCI_SUCCESS_WITH_INFO && rc != OCI_NO_DATA &&
                rc != OCI_ERROR) {
                LogPtr->async_active = 0;
                return Oratcl_BreakError(interp, LogPtr, StmPtr, rc);
            }
            LogPtr->cancel_drained = 1;
            errorCode = Oratcl_AsyncErrorCode(LogPtr, rc);
            cancelled = rc == OCI_ERROR && errorCode == 1013;
            if (rc != OCI_SUCCESS && rc != OCI_SUCCESS_WITH_INFO && rc != OCI_NO_DATA &&
                !(rc == OCI_ERROR && errorCode == 1013)) {
                (void) Oratcl_BreakError(interp, LogPtr, StmPtr, rc);
                drainMessage = Tcl_GetObjResult(interp);
                Tcl_IncrRefCount(drainMessage);
                drainFailed = 1;
            }
        }
        rc = Oratcl_AsyncReset(LogPtr, cancelled, &pingFailed);
        LogPtr->async_active = 0;

        if (rc != OCI_SUCCESS) {
            Tcl_DString *message = StmPtr != NULL ? &StmPtr->ora_err : &LogPtr->ora_err;

            if (drainMessage != NULL) {
                Tcl_DStringSetLength(message, 0);
            }
            (void) Oratcl_BreakError(interp, LogPtr, StmPtr, rc);
            if (pingFailed) {
                Tcl_Obj *detail = Tcl_GetObjResult(interp);
                Tcl_IncrRefCount(detail);
                Tcl_SetObjResult(interp, Tcl_ObjPrintf("orabreak: recovery ping failed: %s",
                                                       Tcl_GetString(detail)));
                Tcl_DecrRefCount(detail);
                Tcl_DStringSetLength(message, 0);
                Tcl_DStringAppend(message, Tcl_GetStringResult(interp), -1);
            }
            if (drainMessage != NULL) {
                Tcl_AppendResult(interp, "; interrupted operation: ", Tcl_GetString(drainMessage),
                                 NULL);
                Tcl_DStringSetLength(message, 0);
                Tcl_DStringAppend(message, Tcl_GetStringResult(interp), -1);
                Tcl_DecrRefCount(drainMessage);
            }
            return TCL_ERROR;
        }
        LogPtr->reset_required = 0;
        LogPtr->cancel_drained = 0;
        if (LogPtr->pending_stm != NULL && (!drainFailed || StmPtr != LogPtr->pending_stm)) {
            LogPtr->pending_stm->ora_rc = OCI_SUCCESS;
        }
        if (!drainFailed && LogPtr->pending_stm == NULL) {
            LogPtr->ora_rc = OCI_SUCCESS;
            Tcl_DStringSetLength(&LogPtr->ora_err, 0);
        }
        LogPtr->pending_op = ORATCL_PENDING_NONE;
        LogPtr->pending_stm = NULL;
        if (drainFailed) {
            Tcl_SetObjResult(interp, drainMessage);
            Tcl_DecrRefCount(drainMessage);
            return TCL_ERROR;
        }
    }

    Tcl_SetObjResult(interp, Tcl_NewIntObj(0));

    return TCL_OK;
}
