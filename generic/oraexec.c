/*
 * oraexec.c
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

#include "oratclInt.h"
#include "oratclTypes.h"
#include "oratclExtern.h"

static int
Oratcl_BindInfoError(Tcl_Interp *interp, OratclStms *StmPtr, const char *message)
{
    StmPtr->ora_rc = OCI_ERROR;
    Tcl_DStringAppend(&StmPtr->ora_err, message, -1);
    Tcl_SetObjResult(interp, Tcl_NewStringObj(message, -1));
    Tcl_SetErrorCode(interp, "ORATCL", "BIND_INFO", NULL);
    return TCL_ERROR;
}

/*
 * OCI may report success on the first execution of a described SELECT even
 * when a placeholder is unbound. Duplicate positions share the first bind.
 */
static int
Oratcl_CheckBinds(Tcl_Interp *interp, Tcl_Obj *cmdObj, OratclStms *StmPtr, OratclLogs *LogPtr)
{
    enum { BIND_BATCH = 16 };
    ub4 start = 1;
    ub4 total;

    do {
        text *names[BIND_BATCH] = {0};
        text *indicators[BIND_BATCH] = {0};
        ub1 nameLengths[BIND_BATCH] = {0};
        ub1 indicatorLengths[BIND_BATCH] = {0};
        ub1 duplicates[BIND_BATCH] = {0};
        OCIBind *handles[BIND_BATCH] = {0};
        sb4 found = 0;
        ub4 count;
        ub4 i;
        sword rc =
            OCI_StmtGetBindInfo(StmPtr->stmhp, LogPtr->errhp, BIND_BATCH, start, &found, names,
                                nameLengths, indicators, indicatorLengths, duplicates, handles);

        if (rc == OCI_NO_DATA && start == 1) {
            return TCL_OK;
        }
        if (rc != OCI_SUCCESS && rc != OCI_SUCCESS_WITH_INFO) {
            Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
            return TCL_ERROR;
        }
        if (found == SB4MINVAL || found == 0) {
            return Oratcl_BindInfoError(interp, StmPtr, "Oratcl: invalid bind count from OCI");
        }
        total = (ub4) (found < 0 ? -found : found);
        if (total < start) {
            return Oratcl_BindInfoError(interp, StmPtr, "Oratcl: inconsistent bind count from OCI");
        }
        count = total - start + 1;
        if (count > BIND_BATCH) {
            count = BIND_BATCH;
        }
        for (i = 0; i < count; i++) {
            OratclCols *col;

            if (duplicates[i]) {
                continue;
            }
            for (col = StmPtr->bind_list; col != NULL && col->bindp != handles[i];
                 col = col->next) {
            }
            if (handles[i] == NULL || col == NULL) {
                if (names[i] == NULL) {
                    return Oratcl_BindInfoError(interp, StmPtr,
                                                "Oratcl: missing bind name from OCI");
                }
                Tcl_Obj *message =
                    Tcl_ObjPrintf("%s: Oratcl detected missing bind :%.*s", Tcl_GetString(cmdObj),
                                  (int) nameLengths[i], (const char *) names[i]);

                StmPtr->ora_rc = 1008;
                Tcl_DStringAppend(&StmPtr->ora_err, Tcl_GetString(message), -1);
                Tcl_SetObjResult(interp, message);
                Tcl_SetErrorCode(interp, "ORATCL", "MISSING_BIND", NULL);
                return TCL_ERROR;
            }
        }
        start += count;
    } while (start <= total);
    return TCL_OK;
}

/*
 *----------------------------------------------------------------------
 * Oratcl_Exec --
 *    Implements the oraexec command:
 *    usage: oraexec stm_handle
 *    usage: ::oratcl::oraexec stm_handle
 *
 *    results:
 *    return code from OCI_StmtExecute
 *      TCL_OK - execution successful
 *      TCL_ERROR - wrong # args, handle not opened, or OCI error
 *----------------------------------------------------------------------
 */

int
Oratcl_Exec(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *stmHashPtr;
    OratclStms *StmPtr;
    OratclLogs *LogPtr;
    OratclStms *RefPtr;
    OratclCols *tmp_col;

    char *p;
    ub4 oci_mode = OCI_DEFAULT;
    ub4 rowcnt;
    sword rc;
    int resuming;

    if (objc < 2) {
        Tcl_WrongNumArgs(interp, 1, objv, "stm_handle ?-commit?");
        return TCL_ERROR;
    }

    stmHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash, Tcl_GetStringFromObj(objv[1], NULL));

    if (stmHashPtr == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": handle ", objv[1], " not open");
        return TCL_ERROR;
    }

    StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);
    LogPtr = (OratclLogs *) Tcl_GetHashValue(StmPtr->logHashPtr);

    if (Oratcl_AsyncReady(interp, objv[0], LogPtr, StmPtr, ORATCL_PENDING_EXEC) != TCL_OK) {
        return TCL_ERROR;
    }

    resuming = LogPtr->pending_op == ORATCL_PENDING_EXEC && LogPtr->pending_stm == StmPtr;
    StmPtr->ora_rc = 0;
    Tcl_DStringSetLength(&StmPtr->ora_err, 0);

    if (!resuming) {
        /* errors reported by an earlier array DML execute no longer apply */
        if (StmPtr->array_dml_errors != NULL) {
            Tcl_DecrRefCount(StmPtr->array_dml_errors);
            StmPtr->array_dml_errors = NULL;
        }
        StmPtr->fetchidx = StmPtr->fetchmem;
        StmPtr->fetch_end = 0;  /* try to fetch */
        StmPtr->fetch_cnt = 0;  /* start fetch cnt at zero */
        StmPtr->append_cnt = 0; /* start append cnt at zero */
    }

    if (StmPtr->sqltype == OCI_STMT_SELECT) {
        StmPtr->iters = 0;
    } else if (!StmPtr->array_dml) {
        StmPtr->iters = 1;
    }

    /* check for option and deprecated keywords */
    if (objc >= 3) {
        p = Tcl_GetStringFromObj(objv[2], NULL);
        if (*p == '-') {
            p++;
        }
        if (strcmp(p, "commit") == 0) {
            oci_mode = oci_mode | OCI_COMMIT_ON_SUCCESS;
        }
    }

    if (LogPtr->autocom) {
        oci_mode = oci_mode | OCI_COMMIT_ON_SUCCESS;
    }

    if (StmPtr->array_dml) {
        oci_mode = oci_mode | OCI_BATCH_ERRORS;
    }

    /*
     * oraclose clears the entry of a REF CURSOR handle that was bound to this
     * statement. The bind itself still points into the freed handle, so the
     * block must not be executed (or the entry dereferenced below).
     */
    for (tmp_col = StmPtr->bind_list; tmp_col != NULL; tmp_col = tmp_col->next) {
        if (tmp_col->column.typecode == SQLT_CUR && tmp_col->bindPtr == NULL) {
            Tcl_SetObjResult(interp,
                             Tcl_ObjPrintf("%s: the REF CURSOR handle bound to %s was "
                                           "closed; parse and bind the statement again",
                                           Tcl_GetString(objv[0]), (char *) tmp_col->column.name));
            return TCL_ERROR;
        }
    }

    if (!resuming &&
        (StmPtr->sqltype == OCI_STMT_SELECT || StmPtr->sqltype == OCI_STMT_INSERT ||
         StmPtr->sqltype == OCI_STMT_UPDATE || StmPtr->sqltype == OCI_STMT_DELETE ||
         StmPtr->sqltype == OCI_STMT_MERGE || StmPtr->sqltype == OCI_STMT_BEGIN ||
         StmPtr->sqltype == OCI_STMT_DECLARE) &&
        Oratcl_CheckBinds(interp, objv[0], StmPtr, LogPtr) != TCL_OK) {
        return TCL_ERROR;
    }

    if (LogPtr->async == 1) {
        LogPtr->pending_op = ORATCL_PENDING_EXEC;
        LogPtr->pending_stm = StmPtr;
        LogPtr->pending_mode = oci_mode;
        LogPtr->async_active = 1;
    }
    rc = OCI_StmtExecute(LogPtr->svchp, StmPtr->stmhp, LogPtr->errhp, (ub4) StmPtr->iters, (ub4) 0,
                         (OCISnapshot *) NULL, (OCISnapshot *) NULL, oci_mode);
    LogPtr->async_active = 0;

    StmPtr->ora_rc = rc;

    if (rc == OCI_STILL_EXECUTING) {
        Tcl_SetObjResult(interp, Tcl_NewIntObj(rc));
        /* only an async logon expects the statement to still be running */
        return LogPtr->async == 1 ? TCL_OK : TCL_ERROR;
    }

    if (LogPtr->pending_op == ORATCL_PENDING_EXEC && LogPtr->pending_stm == StmPtr) {
        LogPtr->pending_op = ORATCL_PENDING_NONE;
        LogPtr->pending_stm = NULL;
    }

    if (rc != OCI_SUCCESS && StmPtr->array_dml) {
        ub4 num_errs = 0;

        OCI_AttrGet(StmPtr->stmhp, OCI_HTYPE_STMT, &num_errs, 0, OCI_ATTR_NUM_DML_ERRORS,
                    LogPtr->errhp);

        if (num_errs) {
            OCIError *tmp_errhp;
            ub4 row_offset = 0;
            char errbuf[ORA_MSG_SIZE];
            ub4 i;
            sb4 errcode = 0;
            Tcl_Obj *err_list;

            /* OCI_ParamGet fills in this handle with the i-th batch error */
            (void) OCI_HandleAlloc((dvoid *) LogPtr->envhp, (dvoid **) (dvoid *) &tmp_errhp,
                                   OCI_HTYPE_ERROR, (size_t) 0, (dvoid **) 0);

            err_list = Tcl_NewListObj(0, NULL);
            Tcl_IncrRefCount(err_list);

            for (i = 0; i < num_errs; i++) {
                Tcl_Obj *err;
                err = Tcl_NewListObj(0, NULL);

                OCI_ParamGet(LogPtr->errhp, OCI_HTYPE_ERROR, LogPtr->errhp, (dvoid *) &tmp_errhp,
                             i);

                OCI_AttrGet(tmp_errhp, OCI_HTYPE_ERROR, &row_offset, 0, OCI_ATTR_DML_ROW_OFFSET,
                            LogPtr->errhp);

                errbuf[0] = '\0';
                OCI_ErrorGet((dvoid *) tmp_errhp, (ub4) 1, (text *) NULL, &errcode, (text *) errbuf,
                             (ub4) sizeof(errbuf), (ub4) OCI_HTYPE_ERROR);

                Tcl_ListObjAppendElement(interp, err, Tcl_NewIntObj((int) row_offset));
                Tcl_ListObjAppendElement(interp, err, Tcl_NewIntObj(errcode));
                Tcl_ListObjAppendElement(interp, err, Tcl_NewStringObj(errbuf, -1));
                Tcl_ListObjAppendElement(interp, err_list, err);
            }

            Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
            Oratcl_ColFree(StmPtr->col_list);
            StmPtr->col_list = NULL;
            Oratcl_ColFree(StmPtr->bind_list);
            StmPtr->bind_list = NULL;
            StmPtr->array_dml_errors = err_list;
            (void) OCI_HandleFree((dvoid *) tmp_errhp, OCI_HTYPE_ERROR);

            return TCL_ERROR;
        }
    }

    /* also reached by an array DML execute that failed without any batch errors */
    if (rc != OCI_SUCCESS && rc != OCI_SUCCESS_WITH_INFO) {
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        Oratcl_ColFree(StmPtr->col_list);
        StmPtr->col_list = NULL;
        Oratcl_ColFree(StmPtr->bind_list);
        StmPtr->bind_list = NULL;
        return TCL_ERROR;
    }
    Tcl_SetObjResult(interp, Tcl_NewIntObj(0));

    OCI_AttrGet((dvoid *) StmPtr->stmhp, (ub4) OCI_HTYPE_STMT, (ub2 *) &StmPtr->ora_fcd, NULL,
                OCI_ATTR_SQLFNCODE, LogPtr->errhp);

    if (StmPtr->sqltype == OCI_STMT_UPDATE || StmPtr->sqltype == OCI_STMT_DELETE ||
        StmPtr->sqltype == OCI_STMT_INSERT || StmPtr->sqltype == OCI_STMT_MERGE) {

        rowcnt = 0;
        rc = (OCI_AttrGet((dvoid *) StmPtr->stmhp, (ub4) OCI_HTYPE_STMT, (ub4 *) &rowcnt, NULL,
                          OCI_ATTR_ROW_COUNT, LogPtr->errhp));

        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 0, &StmPtr->ora_rc, &StmPtr->ora_err);

        if (rc == OCI_ERROR || rc == OCI_INVALID_HANDLE) {
            Oratcl_ErrorMsg(interp, objv[0], ": OCIAttrGet failed", (Tcl_Obj *) NULL,
                            (char *) NULL);
            return TCL_ERROR;
        }

        /* set "rows" to rpc (rows processed count) */
        StmPtr->ora_row = rowcnt;
    }

    if (StmPtr->sqltype == OCI_STMT_BEGIN || StmPtr->sqltype == OCI_STMT_DECLARE) {

        if (StmPtr->bind_list) {

            /* for all ref_cursor columns, parse results */
            tmp_col = StmPtr->bind_list;
            while (tmp_col != NULL) {

                if (tmp_col->column.typecode == SQLT_CUR) {
                    if (tmp_col->bindPtr != NULL) {
                        RefPtr = (OratclStms *) Tcl_GetHashValue(tmp_col->bindPtr);
                        Tcl_DStringSetLength(&RefPtr->ora_err, 0);

                        ORATCL_OCI_WAIT(LogPtr, rc,
                                        OCI_StmtExecute(LogPtr->svchp, RefPtr->stmhp, LogPtr->errhp,
                                                        (ub4) 0, (ub4) 0, (OCISnapshot *) NULL,
                                                        (OCISnapshot *) NULL, OCI_DESCRIBE_ONLY));

                        if (rc != OCI_SUCCESS) {
#ifdef OCI_ATTR_PARSE_ERROR_OFFSET
                            OCI_AttrGet((dvoid *) RefPtr->stmhp, (ub4) OCI_HTYPE_STMT,
                                        (ub2 *) &RefPtr->ora_peo, NULL, OCI_ATTR_PARSE_ERROR_OFFSET,
                                        LogPtr->errhp);
#endif
                            Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &RefPtr->ora_rc,
                                            &RefPtr->ora_err);
                            return TCL_ERROR;
                        }

                        OCI_AttrGet((dvoid *) RefPtr->stmhp, (ub4) OCI_HTYPE_STMT,
                                    (ub2 *) &RefPtr->ora_fcd, NULL, OCI_ATTR_SQLFNCODE,
                                    LogPtr->errhp);

                        if (Oratcl_ColDescribe(interp, RefPtr) == -1) {
                            Oratcl_ErrorMsg(interp, objv[0], ": Oratcl_ColDescribe failed for ",
                                            (Tcl_Obj *) NULL, (char *) tmp_col->column.name);
                            return TCL_ERROR;
                        }
                        RefPtr->append_cnt = 0;
                        RefPtr->fetchidx = RefPtr->fetchmem;
                        RefPtr->fetch_end = 0;
                        RefPtr->fetch_cnt = 0;
                    }
                }

                tmp_col = tmp_col->next;
            }

            StmPtr->fetch_end = 0; /* let Oratcl_ColAppend work */
            StmPtr->fetch_cnt = 0;
            StmPtr->append_cnt = 0;
            StmPtr->fetchidx = 0;

            /* set results, same as orafetch */
            if (Oratcl_ColAppend(interp, StmPtr, NULL, NULL, 0) < 0) {
                return TCL_ERROR;
            }

            StmPtr->fetch_end = 1;
            StmPtr->fetch_cnt = 1;
            StmPtr->append_cnt = 0;
            StmPtr->fetchidx = 0;
        }
    }

    return TCL_OK;
}
