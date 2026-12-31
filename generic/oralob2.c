/*
 * oralob2.c
 *
 * Oracle LOB operations using OCI C API (OCILobRead2)
 * Parallel implementation to oralob for testing/validation.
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

#include <ctype.h>
#include <string.h>

/*
 * Oratcl_IsSqlName --
 *    Returns 1 if s can be pasted into a SQL statement as a table or column
 *    name without changing the statement: a simple name (a letter followed by
 *    letters, digits, _, $ or #) or a double-quoted name with no embedded
 *    quote, optionally owner-qualified (OWNER.NAME) when maxParts is 2.
 *    Anything else, such as spaces, quotes, parentheses or ';', is refused.
 */

int
Oratcl_IsSqlName(const char *s, int maxParts)
{
    int parts = 0;

    for (;;) {
        size_t len = 0;

        if (*s == '"') {
            s++;
            while (*s != '"' && *s != '\0') {
                s++;
                len++;
            }
            if (*s != '"') {
                return 0;
            }
            s++;
        } else {
            if (!isalpha((unsigned char) *s)) {
                return 0;
            }
            while (isalnum((unsigned char) *s) || *s == '_' || *s == '$' || *s == '#') {
                s++;
                len++;
            }
        }
        if (len == 0 || len > 128) {
            return 0;
        }
        parts++;
        if (*s != '.') {
            break;
        }
        s++;
        if (parts >= maxParts) {
            return 0;
        }
    }
    return *s == '\0';
}

/*
 * Oratcl_Lob2SetVar --
 *    Sets the Tcl variable name to value and reports failure (for example when
 *    name is an array). The value is released if it could not be stored.
 */

static int
Oratcl_Lob2SetVar(Tcl_Interp *interp, const char *name, Tcl_Obj *value)
{
    int stored;

    Tcl_IncrRefCount(value);
    stored = Tcl_SetVar2Ex(interp, name, NULL, value, TCL_LEAVE_ERR_MSG) != NULL;
    Tcl_DecrRefCount(value);
    return stored ? TCL_OK : TCL_ERROR;
}

/*
 *----------------------------------------------------------------------
 * Oratcl_Lob2 --
 *
 *   oralob2 read stm_handle -table T -column C -rowid R -datavariable V
 *
 *   Reads a CLOB or BLOB using OCILobRead2 and returns the content
 *   via the datavariable.
 *
 *----------------------------------------------------------------------
 */

int
Oratcl_Lob2(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *stmHashPtr;
    Tcl_HashEntry *logHashPtr;
    OratclStms *StmPtr;
    OratclLogs *LogPtr;

    const char *subcmd;
    const char *stmName;
    const char *table = NULL;
    const char *column = NULL;
    const char *rowid = NULL;
    const char *datavar = NULL;
    const char *lobtypestr = NULL;
    int isBlob = 0;
    int i;
    int tcl_return = TCL_OK;

    OCIStmt *selStmhp = NULL;
    OCIDefine *defnp = NULL;
    OCIBind *bndp = NULL;
    OCILobLocator *lobp = NULL;
    sword rc;
    oraub8 lobLen = 0;
    oraub8 byte_amt;
    oraub8 char_amt;
    oraub8 offset;
    sb2 ind = 0;
    int stored;

    char *buf = NULL;
    Tcl_DString result;
    char sqlbuf[512];

    if (objc < 4) {
        Tcl_WrongNumArgs(
            interp, 1, objv,
            "read stm_handle -table T -column C -rowid R -lobtype clob|blob -datavariable V");
        return TCL_ERROR;
    }

    subcmd = Tcl_GetStringFromObj(objv[1], NULL);
    if (strcmp(subcmd, "read") != 0) {
        Oratcl_ErrorMsg(interp, objv[0], ": unknown subcommand '", objv[1], "'");
        return TCL_ERROR;
    }

    stmName = Tcl_GetStringFromObj(objv[2], NULL);

    /* parse named arguments; every option takes a value */
    for (i = 3; i < objc; i += 2) {
        const char *opt = Tcl_GetStringFromObj(objv[i], NULL);
        const char *val;

        if (i + 1 >= objc) {
            Oratcl_ErrorMsg(interp, objv[0], ": option ", objv[i], " requires a value");
            return TCL_ERROR;
        }
        val = Tcl_GetStringFromObj(objv[i + 1], NULL);

        if (strcmp(opt, "-table") == 0) {
            table = val;
        } else if (strcmp(opt, "-column") == 0) {
            column = val;
        } else if (strcmp(opt, "-rowid") == 0) {
            rowid = val;
        } else if (strcmp(opt, "-lobtype") == 0) {
            lobtypestr = val;
        } else if (strcmp(opt, "-datavariable") == 0) {
            datavar = val;
        } else {
            Oratcl_ErrorMsg(interp, objv[0], ": unknown option '", objv[i], "'");
            return TCL_ERROR;
        }
    }

    if (table == NULL || column == NULL || rowid == NULL || datavar == NULL || lobtypestr == NULL) {
        Oratcl_ErrorMsg(interp, objv[0],
                        ": -table, -column, -rowid, -lobtype, and -datavariable are required",
                        (Tcl_Obj *) NULL, (char *) NULL);
        return TCL_ERROR;
    }

    if (strcmp(lobtypestr, "blob") == 0) {
        isBlob = 1;
    } else if (strcmp(lobtypestr, "clob") == 0) {
        isBlob = 0;
    } else {
        Oratcl_ErrorMsg(interp, objv[0], ": -lobtype must be 'clob' or 'blob'", (Tcl_Obj *) NULL,
                        (char *) NULL);
        return TCL_ERROR;
    }

    /* the names become part of the SQL text, so they must be plain names */
    if (!Oratcl_IsSqlName(table, 2)) {
        Tcl_SetObjResult(interp, Tcl_ObjPrintf("%s: -table is not a valid table name; use letters, "
                                               "digits, _ $ #, or a double-quoted name, optionally "
                                               "qualified as owner.name",
                                               Tcl_GetString(objv[0])));
        return TCL_ERROR;
    }
    if (!Oratcl_IsSqlName(column, 1)) {
        Tcl_SetObjResult(interp, Tcl_ObjPrintf("%s: -column is not a valid column name; use "
                                               "letters, digits, _ $ #, or a double-quoted name",
                                               Tcl_GetString(objv[0])));
        return TCL_ERROR;
    }

    /* look up the statement handle */
    stmHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash, stmName);
    if (stmHashPtr == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": handle ", objv[2], " not open");
        return TCL_ERROR;
    }
    StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);

    /* look up the login handle */
    logHashPtr = StmPtr->logHashPtr;
    if (logHashPtr == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": login handle not found", (Tcl_Obj *) NULL,
                        (char *) NULL);
        return TCL_ERROR;
    }
    LogPtr = (OratclLogs *) Tcl_GetHashValue(logHashPtr);

    /* build SELECT to get the LOB locator */
    if (snprintf(sqlbuf, sizeof(sqlbuf), "SELECT %s FROM %s WHERE ROWID = :rid", column, table) >=
        (int) sizeof(sqlbuf)) {
        Oratcl_ErrorMsg(interp, objv[0], ": table and column names are too long", (Tcl_Obj *) NULL,
                        (char *) NULL);
        return TCL_ERROR;
    }

    Tcl_DStringInit(&result);

    /* allocate a statement handle for the LOB select */
    rc = OCI_HandleAlloc((dvoid *) LogPtr->envhp, (dvoid **) &selStmhp, (ub4) OCI_HTYPE_STMT,
                         (size_t) 0, (dvoid **) 0);
    if (rc != OCI_SUCCESS) {
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        tcl_return = TCL_ERROR;
        goto cleanup;
    }

    /* prepare the statement */
    ORATCL_OCI_WAIT(LogPtr, rc,
                    OCI_StmtPrepare(selStmhp, LogPtr->errhp, (text *) sqlbuf, (ub4) strlen(sqlbuf),
                                    (ub4) OCI_NTV_SYNTAX, (ub4) OCI_DEFAULT));
    if (rc != OCI_SUCCESS) {
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        tcl_return = TCL_ERROR;
        goto cleanup;
    }

    /* allocate a LOB locator descriptor */
    rc = OCI_DescriptorAlloc((dvoid *) LogPtr->envhp, (dvoid **) &lobp, (ub4) OCI_DTYPE_LOB,
                             (size_t) 0, (dvoid **) 0);
    if (rc != OCI_SUCCESS) {
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        tcl_return = TCL_ERROR;
        goto cleanup;
    }

    /* bind the rowid parameter */
    rc = OCI_BindByName(selStmhp, &bndp, LogPtr->errhp, (text *) ":rid", (sb4) 4, (dvoid *) rowid,
                        (sb4) strlen(rowid) + 1, (ub2) SQLT_STR, (dvoid *) 0, (ub2 *) 0, (ub2 *) 0,
                        (ub4) 0, (ub4 *) 0, (ub4) OCI_DEFAULT);
    if (rc != OCI_SUCCESS) {
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        tcl_return = TCL_ERROR;
        goto cleanup;
    }

    /* define the LOB output */
    rc = OCI_DefineByPos(selStmhp, &defnp, LogPtr->errhp, (ub4) 1, (dvoid *) &lobp,
                         (sb4) sizeof(OCILobLocator *), isBlob ? (ub2) SQLT_BLOB : (ub2) SQLT_CLOB,
                         (sb2 *) &ind, (ub2 *) 0, (ub2 *) 0, (ub4) OCI_DEFAULT);
    if (rc != OCI_SUCCESS) {
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        tcl_return = TCL_ERROR;
        goto cleanup;
    }

    /* execute the SELECT */
    ORATCL_OCI_WAIT(LogPtr, rc,
                    OCI_StmtExecute(LogPtr->svchp, selStmhp, LogPtr->errhp, (ub4) 0, (ub4) 0,
                                    (const OCISnapshot *) NULL, (OCISnapshot *) NULL,
                                    (ub4) OCI_DEFAULT));
    if (rc != OCI_SUCCESS) {
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        tcl_return = TCL_ERROR;
        goto cleanup;
    }

    /* fetch the row */
    ORATCL_OCI_WAIT(
        LogPtr, rc,
        OCI_StmtFetch(selStmhp, LogPtr->errhp, (ub4) 1, (ub2) OCI_FETCH_NEXT, (ub4) OCI_DEFAULT));
    if (rc == OCI_NO_DATA) {
        Oratcl_ErrorMsg(interp, objv[0], ": no row found for that rowid", (Tcl_Obj *) NULL,
                        (char *) NULL);
        tcl_return = TCL_ERROR;
        goto cleanup;
    }
    if (rc != OCI_SUCCESS && rc != OCI_SUCCESS_WITH_INFO) {
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        tcl_return = TCL_ERROR;
        goto cleanup;
    }

    /* check for NULL */
    if (ind == -1) {
        if (Oratcl_Lob2SetVar(interp, datavar, Tcl_NewStringObj("", 0)) != TCL_OK) {
            tcl_return = TCL_ERROR;
            goto cleanup;
        }
        Tcl_SetObjResult(interp, Tcl_NewIntObj(0));
        goto cleanup;
    }

    /* get LOB length */
    ORATCL_OCI_WAIT(LogPtr, rc, OCI_LobGetLength2(LogPtr->svchp, LogPtr->errhp, lobp, &lobLen));
    if (rc != OCI_SUCCESS) {
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        tcl_return = TCL_ERROR;
        goto cleanup;
    }

    if (lobLen > 0) {
        ub4 bufsz = StmPtr->lobpsize;
        oraub8 got;

        if (bufsz < 1) {
            bufsz = 32768;
        }
        /* a character takes at most 4 bytes, so a chunk of bufsz/4 characters always fits */
        if (bufsz < 4) {
            bufsz = 4;
        }

        buf = (char *) Tcl_AttemptAlloc(bufsz);
        if (buf == NULL) {
            Oratcl_ErrorMsg(interp, objv[0], ": allocation failure", (Tcl_Obj *) NULL,
                            (char *) NULL);
            tcl_return = TCL_ERROR;
            goto cleanup;
        }

        /*
         * One OCILobRead2 call returns at most a buffer's worth, even with
         * OCI_ONE_PIECE, so keep reading from where the last call stopped until
         * the whole LOB is read. A BLOB is counted in bytes, a CLOB in characters.
         */
        offset = 1; /* Oracle 1-based */
        while (offset <= lobLen) {
            if (isBlob) {
                byte_amt = bufsz;
                char_amt = 0;
            } else {
                byte_amt = 0;
                char_amt = bufsz / 4;
            }

            ORATCL_OCI_WAIT(
                LogPtr, rc,
                OCI_LobRead2(LogPtr->svchp, LogPtr->errhp, lobp, &byte_amt, &char_amt, offset,
                             (dvoid *) buf, (oraub8) bufsz, (ub1) OCI_ONE_PIECE, (dvoid *) 0,
                             (sb4(*)(dvoid *, const dvoid *, oraub8, ub1, dvoid **, oraub8 *)) 0,
                             (ub2) 0, (ub1) SQLCS_IMPLICIT));

            if (rc != OCI_SUCCESS && rc != OCI_SUCCESS_WITH_INFO && rc != OCI_NEED_DATA) {
                Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
                tcl_return = TCL_ERROR;
                goto cleanup;
            }

            got = isBlob ? byte_amt : char_amt;
            if (got == 0) {
                Oratcl_ErrorMsg(interp, objv[0], ": the LOB ended before its reported length",
                                (Tcl_Obj *) NULL, (char *) NULL);
                tcl_return = TCL_ERROR;
                goto cleanup;
            }

            Tcl_DStringAppend(&result, buf, (Tcl_Size) byte_amt);
            offset += got;
        }
    }

    /* set the datavariable: a byte array for a BLOB, a string for a CLOB */
    if (isBlob) {
        stored =
            Oratcl_Lob2SetVar(interp, datavar,
                              Tcl_NewByteArrayObj((const unsigned char *) Tcl_DStringValue(&result),
                                                  Tcl_DStringLength(&result)));
    } else {
        stored = Oratcl_Lob2SetVar(
            interp, datavar,
            Tcl_NewStringObj(Tcl_DStringValue(&result), Tcl_DStringLength(&result)));
    }
    if (stored != TCL_OK) {
        tcl_return = TCL_ERROR;
        goto cleanup;
    }

    Tcl_SetObjResult(interp, Tcl_NewIntObj(0));

cleanup:
    Tcl_DStringFree(&result);
    if (buf != NULL) {
        Tcl_Free(buf);
    }
    if (lobp != NULL) {
        OCI_DescriptorFree((dvoid *) lobp, (ub4) OCI_DTYPE_LOB);
    }
    if (selStmhp != NULL) {
        OCI_HandleFree((dvoid *) selStmhp, (ub4) OCI_HTYPE_STMT);
    }

    return tcl_return;
}
