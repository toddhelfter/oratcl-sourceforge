/*
 * oracols.c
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

#include <limits.h>
#include <stdint.h>
#include <string.h>

/*
 *----------------------------------------------------------------------
 * Oratcl_ColAlloc
 *   return a new OratclCols with nulled pointers and zeroed fields
 *----------------------------------------------------------------------
 */

OratclCols *
Oratcl_ColAlloc(int fetchrows)
{
    OratclCols *ColPtr;
    size_t rows = fetchrows > 0 ? (size_t) fetchrows : 1;

    ColPtr = (OratclCols *) Tcl_AttemptAlloc(sizeof(OratclCols));
    if (ColPtr == NULL) {
        return NULL;
    }

    ColPtr->indp = (sb2 *) Tcl_AttemptAlloc(rows * sizeof(*ColPtr->indp));
    ColPtr->rlenp = (ub2 *) Tcl_AttemptAlloc(rows * sizeof(*ColPtr->rlenp));
    ColPtr->rcodep = (ub2 *) Tcl_AttemptAlloc(rows * sizeof(*ColPtr->rcodep));
    if (ColPtr->indp == NULL || ColPtr->rlenp == NULL || ColPtr->rcodep == NULL) {
        if (ColPtr->indp != NULL) {
            ckfree((char *) ColPtr->indp);
        }
        if (ColPtr->rlenp != NULL) {
            ckfree((char *) ColPtr->rlenp);
        }
        if (ColPtr->rcodep != NULL) {
            ckfree((char *) ColPtr->rcodep);
        }
        ckfree((char *) ColPtr);
        return NULL;
    }
    memset(ColPtr->indp, 0, rows * sizeof(*ColPtr->indp));
    memset(ColPtr->rlenp, 0, rows * sizeof(*ColPtr->rlenp));
    memset(ColPtr->rcodep, 0, rows * sizeof(*ColPtr->rcodep));

    ColPtr->next = NULL;
    ColPtr->column.typecode = 0;
    Tcl_DStringInit(&ColPtr->column.typename);
    ColPtr->column.size = 0;
    ColPtr->column.name = NULL;
    ColPtr->column.namesz = 0;
    ColPtr->column.prec = 0;
    ColPtr->column.scale = 0;
    ColPtr->column.nullok = 0;
    ColPtr->column.valuep = NULL;
    ColPtr->column.valuesz = 0;
    ColPtr->defnp = NULL;
    ColPtr->bindp = NULL;
    ColPtr->nFetchRows = (int) rows;
    ColPtr->bindPtr = NULL;
    ColPtr->array_values = NULL;
    ColPtr->array_count = 0;
    ColPtr->dty = SQLT_STR;
    return ColPtr;
}

/*
 *----------------------------------------------------------------------
 * Oratcl_ColFree
 *      free elements of OratclCols or list of OratclCols
 *----------------------------------------------------------------------
 */

void
Oratcl_ColFree(OratclCols *ColPtr)
{
    OratclCols *next;

    while (ColPtr != NULL) {
        next = ColPtr->next;

        if (ColPtr->array_values != NULL) {
            Tcl_DecrRefCount(ColPtr->array_values);
        }

        if (ColPtr->column.name != NULL) {
            ckfree((char *) ColPtr->column.name);
        }

        if (ColPtr->column.valuep != NULL) {

            /* if column is a LOB, the LobLocators have been stored in valuep */
            if ((ColPtr->dty == SQLT_CLOB) || (ColPtr->dty == SQLT_BLOB)) {
                OCILobLocator **slots = (OCILobLocator **) ColPtr->column.valuep;
                int nRow;

                for (nRow = 0; nRow < ColPtr->nFetchRows; nRow++) {
                    if (slots[nRow] != NULL) {
                        OCI_DescriptorFree((dvoid *) slots[nRow], (ub4) OCI_DTYPE_LOB);
                    }
                }
            }

            ckfree(ColPtr->column.valuep);
        }

        Tcl_DStringFree(&ColPtr->column.typename);

        if (ColPtr->indp) {
            ckfree((char *) ColPtr->indp);
        }

        if (ColPtr->rlenp) {
            ckfree((char *) ColPtr->rlenp);
        }

        if (ColPtr->rcodep) {
            ckfree((char *) ColPtr->rcodep);
        }

        ckfree((char *) ColPtr);
        ColPtr = next;
    }
}

/*
 * Oratcl_ReadLob --
 *    Read the whole LOB of column col in row rn, one lobpsize piece at a time,
 *    into lobStr. buf is a lobpsize + 1 byte buffer. On failure the interpreter
 *    result is set and TCL_ERROR returned.
 */

static int
Oratcl_ReadLob(Tcl_Interp *interp, OratclStms *StmPtr, OratclLogs *LogPtr, const OratclCols *col,
               int rn, char *buf, Tcl_DString *lobStr)
{
    OCILobLocator *locator = ((OCILobLocator **) col->column.valuep)[rn];
    ub4 nLength = 0;
    ub4 nAMTP;
    sword rc;

    ORATCL_OCI_WAIT(LogPtr, rc, OCI_LobGetLength(LogPtr->svchp, LogPtr->errhp, locator, &nLength));
    if (rc != OCI_SUCCESS) {
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        return TCL_ERROR;
    }
    if (nLength == 0) {
        return TCL_OK;
    }

    nAMTP = nLength;
    do {
        ORATCL_OCI_WAIT(LogPtr, rc,
                        OCI_LobRead(LogPtr->svchp, LogPtr->errhp, locator, &nAMTP, (ub4) 1,
                                    (dvoid *) buf, (ub4) StmPtr->lobpsize, (dvoid *) 0,
                                    (sb4(*)(dvoid *, const dvoid *, ub4, ub1)) 0, (ub2) 0,
                                    (ub1) SQLCS_IMPLICIT));
        if (rc != OCI_SUCCESS && rc != OCI_NEED_DATA) {
            Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
            return TCL_ERROR;
        }
        if (nAMTP == 0) {
            Tcl_SetObjResult(interp, Tcl_ObjPrintf("reading the LOB of column %s returned no data",
                                                   (char *) col->column.name));
            return TCL_ERROR;
        }
        Tcl_DStringAppend(lobStr, buf, (Tcl_Size) nAMTP);
    } while (rc == OCI_NEED_DATA);

    return TCL_OK;
}

/*
 * Oratcl_ColValue --
 *    The Tcl object for the value of column col in row rn, or NULL (with the
 *    interpreter result set) if a LOB could not be read. buf is the LOB read
 *    buffer, used only for LOB columns.
 */

static Tcl_Obj *
Oratcl_ColValue(Tcl_Interp *interp, OratclStms *StmPtr, OratclLogs *LogPtr, const OratclCols *col,
                int rn, const char *null_str, char *buf)
{
    const char *data;
    size_t stride;

    if (col->indp[rn] == -1) {
        /* NULL: for a cursor "", by default "0" for a number and "", else the user's nullvalue */
        if (col->column.typecode == SQLT_CUR) {
            data = "";
        } else if (strcmp(null_str, "default") == 0) {
            data = (col->column.typecode == SQLT_NUM) ? "0" : "";
        } else {
            data = null_str;
        }
        return Tcl_NewStringObj(data, -1);
    }

    if (col->column.valuesz == 0) {
        return Tcl_NewStringObj("", 0);
    }

    stride = (size_t) col->column.valuesz + (col->dty == SQLT_BOL ? 0 : 1);
    data = col->column.valuep + stride * (size_t) rn;

    if (col->dty == SQLT_BOL) {
        int value;

        memcpy(&value, data, sizeof(value));
        return Tcl_NewBooleanObj(value != 0);
    }

    /*
     * Oracle cuts a LONG or LONG RAW value that does not fit the buffer and sets the column's
     * return code to ORA-01406, so a cut-off value is an error and not a short value.
     */
    if ((col->column.typecode == SQLT_LNG || col->column.typecode == SQLT_LBI) &&
        col->rcodep[rn] == 1406) {
        Tcl_SetObjResult(
            interp,
            Tcl_ObjPrintf("column %s: the %s value is longer than %u characters; raise longsize "
                          "with oraconfig",
                          (char *) col->column.name,
                          col->column.typecode == SQLT_LNG ? "LONG" : "LONG RAW",
                          (unsigned) col->column.valuesz));
        return NULL;
    }

    /*
     * Oracle cuts a JSON or VECTOR value that does not fit the buffer without any indicator, and
     * a cut-off document or vector is not valid, so a value that fills the buffer is an error.
     */
    if ((col->column.typecode == SQLT_VEC || col->column.typecode == SQLT_JSON) &&
        strlen(data) >= (size_t) col->column.valuesz) {
        Tcl_SetObjResult(
            interp,
            Tcl_ObjPrintf(
                "column %s: the %s is not shorter than %u bytes%s", (char *) col->column.name,
                col->column.typecode == SQLT_VEC ? "vector" : "JSON document",
                (unsigned) col->column.valuesz,
                col->column.typecode == SQLT_JSON ? "; raise longsize with oraconfig" : ""));
        return NULL;
    }

    if (col->dty == SQLT_BLOB || col->dty == SQLT_CLOB) {
        Tcl_DString lobStr;
        Tcl_Obj *obj;

        Tcl_DStringInit(&lobStr);
        if (Oratcl_ReadLob(interp, StmPtr, LogPtr, col, rn, buf, &lobStr) != TCL_OK) {
            Tcl_DStringFree(&lobStr);
            return NULL;
        }
        if (col->dty == SQLT_BLOB) {
            /* binary data: it may hold NUL bytes, and no encoding applies */
            obj = Tcl_NewByteArrayObj((const unsigned char *) Tcl_DStringValue(&lobStr),
                                      Tcl_DStringLength(&lobStr));
        } else {
            obj = Tcl_NewStringObj(Tcl_DStringValue(&lobStr), Tcl_DStringLength(&lobStr));
        }
        Tcl_DStringFree(&lobStr);
        return obj;
    }

    return Tcl_NewStringObj(data, -1);
}

/*
 *----------------------------------------------------------------------
 * Oratcl_ColAppend
 *      appends column results to tcl result
 *      returns 0, or -1 (with the interpreter result set) on error
 *----------------------------------------------------------------------
 */

int
Oratcl_ColAppend(Tcl_Interp *interp, OratclStms *StmPtr, Tcl_Obj *listvar, Tcl_Obj *arrayvar,
                 int hashType)
{
    int rn = StmPtr->fetchidx;
    const OratclCols *ColPtr;
    const OratclCols *col;
    OratclLogs *LogPtr;
    const char *null_str;
    char *lobBuf = NULL;
    Tcl_Obj *lst_obj = NULL;
    int idx;
    int tcl_return = -1;

    /* quick sanity check */
    if (rn < 0 || rn >= StmPtr->fetchmem) {
        return 0;
    }

    /* If PL/SQL, use bind_list else use col_list. */
    if (StmPtr->sqltype == OCI_STMT_BEGIN || StmPtr->sqltype == OCI_STMT_DECLARE) {
        ColPtr = StmPtr->bind_list;
    } else {
        ColPtr = StmPtr->col_list;
    }

    null_str = Tcl_GetString(StmPtr->nullvalue);
    LogPtr = (OratclLogs *) Tcl_GetHashValue(StmPtr->logHashPtr);

    /* One LOB buffer is allocated for all the LOB columns. */
    for (col = ColPtr; col != NULL; col = col->next) {
        if (col->dty == SQLT_BLOB || col->dty == SQLT_CLOB) {
            lobBuf = Tcl_AttemptAlloc((size_t) StmPtr->lobpsize + 1);
            if (lobBuf == NULL) {
                Tcl_SetObjResult(interp, Tcl_NewStringObj("cannot allocate lobpsize bytes", -1));
                return -1;
            }
            lobBuf[0] = '\0';
            break;
        }
    }

    if (arrayvar) {
        (void) Tcl_UnsetVar2(interp, Tcl_GetString(arrayvar), (char *) NULL, 0);
    }
    if (listvar) {
        lst_obj = Tcl_NewListObj(0, NULL);
        Tcl_IncrRefCount(lst_obj);
    }

    for (col = ColPtr, idx = 1; col != NULL; col = col->next, idx++) {
        Tcl_Obj *val_obj = Oratcl_ColValue(interp, StmPtr, LogPtr, col, rn, null_str, lobBuf);

        if (val_obj == NULL) {
            goto common_exit;
        }
        Tcl_IncrRefCount(val_obj);

        if (arrayvar) {
            Tcl_Obj *key_obj;
            Tcl_Obj *stored;

            if (hashType) {
                key_obj =
                    Tcl_NewStringObj((char *) col->column.name, (Tcl_Size) col->column.namesz);
            } else {
                key_obj = Tcl_NewIntObj(idx);
            }
            Tcl_IncrRefCount(key_obj);
            stored = Tcl_ObjSetVar2(interp, arrayvar, key_obj, val_obj, TCL_LEAVE_ERR_MSG);
            Tcl_DecrRefCount(key_obj);
            if (stored == NULL) {
                Tcl_DecrRefCount(val_obj);
                goto common_exit;
            }
        }

        if (lst_obj) {
            Tcl_ListObjAppendElement(interp, lst_obj, val_obj);
        }
        Tcl_DecrRefCount(val_obj);
    }

    if (listvar && Tcl_ObjSetVar2(interp, listvar, NULL, lst_obj, TCL_LEAVE_ERR_MSG) == NULL) {
        goto common_exit;
    }

    StmPtr->fetchidx += 1;
    StmPtr->append_cnt += 1;
    StmPtr->ora_rc = 0;
    StmPtr->ora_row = StmPtr->append_cnt;
    Tcl_SetObjResult(interp, Tcl_NewIntObj(0));
    tcl_return = 0;

common_exit:

    if (lst_obj) {
        Tcl_DecrRefCount(lst_obj);
    }
    if (lobBuf) {
        ckfree(lobBuf);
    }
    return tcl_return;
}

/*
 * Oratcl_ColSizes --
 *    Choose the OCI type that column col is fetched as and the size of its
 *    buffer (in characters) from its Oracle type.
 */

static void
Oratcl_ColSizes(const OratclStms *StmPtr, OratclCols *col)
{
    col->dty = SQLT_STR;
    col->column.valuesz = col->column.size;

    switch (col->column.typecode) {
    case SQLT_BOL:
        if (StmPtr->nativeboolean) {
            col->dty = SQLT_BOL;
            col->column.valuesz = sizeof(int);
        }
        break;
    case SQLT_CHR: /* 1 */
    case SQLT_CUR: /* 102 */
        break;
    case SQLT_LNG: /* 8 */
    case SQLT_LBI: /* 24 */
        col->column.valuesz = (ub4) StmPtr->longsize;
        break;
    case SQLT_BIN: /* 23 */
        col->column.valuesz = (ub4) col->column.size * 2;
        break;
    case SQLT_NUM:      /* 2 */
    case SQLT_IBFLOAT:  /* 100: the text of a float is longer than its 4 bytes */
    case SQLT_IBDOUBLE: /* 101: and that of a double longer than its 8 */
        col->column.valuesz = (ub4) StmPtr->numbsize;
        break;
    case SQLT_DAT: /* 12 */
        col->column.valuesz = (ub4) StmPtr->datesize;
        break;
    case SQLT_RID: /* 11 */
    case SQLT_RDD: /* 104 */
        col->column.valuesz = 140;
        break;
    case SQLT_TIMESTAMP:     /* 187 */
    case SQLT_TIMESTAMP_TZ:  /* 188  */
    case SQLT_INTERVAL_YM:   /* 189  */
    case SQLT_INTERVAL_DS:   /* 190  */
    case SQLT_TIMESTAMP_LTZ: /* 232  */
        col->column.valuesz = 75;
        break;
    case SQLT_CLOB: /* 112  */
    case SQLT_BLOB: /* 113  */
        col->column.valuesz = sizeof(OCILobLocator *);
        col->dty = col->column.typecode;
        break;
    case SQLT_VEC: /* 127: the text of a vector; longsize if its length is not known */
    {
        ub4 want = col->column.textsize != 0 ? col->column.textsize : (ub4) StmPtr->longsize;

        if (want > col->column.valuesz) {
            col->column.valuesz = want;
        }
        break;
    }
    case SQLT_JSON: /* 119: the text of a document; no size is known, so longsize is the limit */
        if ((ub4) StmPtr->longsize > col->column.valuesz) {
            col->column.valuesz = (ub4) StmPtr->longsize;
        }
        break;
    default:
        /* the size Oracle reports */
        break;
    }
}

/*
 * Oratcl_ColDefine --
 *    Allocate the fetch buffer of column col (one slot per fetched row) and
 *    define it as output position pos of the statement. A failure sets the
 *    interpreter result; what was allocated is released with the column.
 */

static int
Oratcl_ColDefine(Tcl_Interp *interp, OratclStms *StmPtr, OratclLogs *LogPtr, OratclCols *col,
                 ub4 pos)
{
    size_t rows = (size_t) StmPtr->fetchrows;
    sword rc;

    if (col->dty == SQLT_BLOB || col->dty == SQLT_CLOB) {
        OCILobLocator **slots;
        size_t i;

        slots = (OCILobLocator **) Tcl_AttemptAlloc(rows * (size_t) col->column.valuesz);
        if (slots == NULL) {
            Tcl_SetObjResult(interp, Tcl_NewStringObj("cannot allocate the LOB locators", -1));
            return TCL_ERROR;
        }
        memset(slots, 0, rows * (size_t) col->column.valuesz);

        /* the column owns the slots from here on, so a failure below frees the locators made */
        col->column.valuep = (char *) slots;
        for (i = 0; i < rows; i++) {
            rc = OCI_DescriptorAlloc((dvoid *) LogPtr->envhp, (dvoid **) &slots[i],
                                     (ub4) OCI_DTYPE_LOB, (size_t) 0, (dvoid **) 0);
            if (rc != OCI_SUCCESS) {
                Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
                return TCL_ERROR;
            }
        }

        rc = OCI_DefineByPos(StmPtr->stmhp, &col->defnp, LogPtr->errhp, pos,
                             (dvoid *) col->column.valuep, (sb4) col->column.valuesz, col->dty,
                             (sb2 *) col->indp, (ub2 *) col->rlenp, (ub2 *) col->rcodep,
                             (ub4) OCI_DEFAULT);
    } else {
        size_t stride = (size_t) col->column.valuesz + (col->dty == SQLT_BOL ? 0 : 1);

        if (stride > INT_MAX || (rows != 0 && stride > SIZE_MAX / rows)) {
            Tcl_SetObjResult(interp,
                             Tcl_ObjPrintf("column %s needs too much memory for fetchrows %d: "
                                           "reduce longsize or fetchrows",
                                           (char *) col->column.name, StmPtr->fetchrows));
            return TCL_ERROR;
        }
        col->column.valuep = Tcl_AttemptAlloc(stride * rows);
        if (col->column.valuep == NULL) {
            Tcl_SetObjResult(interp, Tcl_ObjPrintf("cannot allocate %lu bytes for column %s",
                                                   (unsigned long) (stride * rows),
                                                   (char *) col->column.name));
            return TCL_ERROR;
        }

        rc =
            OCI_DefineByPos(StmPtr->stmhp, &col->defnp, LogPtr->errhp, pos,
                            (dvoid *) col->column.valuep, (sb4) stride, col->dty, (sb2 *) col->indp,
                            (ub2 *) col->rlenp, (ub2 *) col->rcodep, (ub4) OCI_DEFAULT);
    }

    if (rc != OCI_SUCCESS) {
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        return TCL_ERROR;
    }
    return TCL_OK;
}

/*
 *----------------------------------------------------------------------
 * Oratcl_ColDescribe
 *   parse result columns, allocate memory for fetches
 *   return -1 on error, else the number of columns
 *----------------------------------------------------------------------
 */

int
Oratcl_ColDescribe(Tcl_Interp *interp, OratclStms *StmPtr)
{
    OratclLogs *LogPtr = (OratclLogs *) Tcl_GetHashValue(StmPtr->logHashPtr);
    OratclCols *head = NULL;
    OratclCols *tail = NULL;
    ub4 parmcnt = 0;
    ub4 parmix;
    sword rc;

    /* get the parameter count info */
    rc = OCI_AttrGet((dvoid *) StmPtr->stmhp, (ub4) OCI_HTYPE_STMT, (ub4 *) &parmcnt, NULL,
                     OCI_ATTR_PARAM_COUNT, LogPtr->errhp);
    Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
    if (rc != OCI_SUCCESS) {
        return -1;
    }

    StmPtr->fetchmem = StmPtr->fetchrows;

    for (parmix = 1; parmix <= parmcnt; parmix++) {
        OCIParam *parmdp;
        OratclCols *col = Oratcl_ColAlloc(StmPtr->fetchrows);

        if (col == NULL) {
            Tcl_SetObjResult(interp, Tcl_NewStringObj("cannot allocate a column", -1));
            Oratcl_ColFree(head);
            return -1;
        }
        /* in the list from here on, so that any failure frees it with the others */
        if (tail == NULL) {
            head = col;
        } else {
            tail->next = col;
        }
        tail = col;

        rc = OCI_ParamGet((dvoid *) StmPtr->stmhp, (ub4) OCI_HTYPE_STMT, (OCIError *) LogPtr->errhp,
                          (dvoid *) &parmdp, parmix);
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        if (rc != OCI_SUCCESS) {
            Oratcl_ColFree(head);
            return -1;
        }

        rc = Oratcl_Attributes(interp, LogPtr->errhp, parmdp, &col->column, 0);
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        if (rc != OCI_SUCCESS) {
            Oratcl_ColFree(head);
            return -1;
        }

        Oratcl_ColSizes(StmPtr, col);
        if (Oratcl_ColDefine(interp, StmPtr, LogPtr, col, parmix) != TCL_OK) {
            Oratcl_ColFree(head);
            return -1;
        }
    }

    Oratcl_ColFree(StmPtr->col_list);
    StmPtr->col_list = head;

    return (int) parmcnt;
}

/* the options of oracols: the fields of a column, in the order "all" returns them */
enum {
    OPT_COLS_ALL,
    OPT_COLS_NAME,
    OPT_COLS_SIZE,
    OPT_COLS_TYPE,
    OPT_COLS_PREC,
    OPT_COLS_SCALE,
    OPT_COLS_NULLOK
};

/* The value of one field of the oracols result for column col. */
static Tcl_Obj *
Oratcl_ColField(const OratclCols *col, int field)
{
    switch (field) {
    case OPT_COLS_NAME:
        return Tcl_NewStringObj((char *) col->column.name, -1);
    case OPT_COLS_SIZE:
        return Tcl_NewIntObj(col->column.size);
    case OPT_COLS_TYPE:
        return Tcl_NewStringObj(Tcl_DStringValue(&col->column.typename),
                                Tcl_DStringLength(&col->column.typename));
    case OPT_COLS_PREC:
        return col->column.typecode == SQLT_NUM || col->column.typecode == SQLT_VEC
                   ? Tcl_NewIntObj(col->column.prec)
                   : Tcl_NewStringObj("", 0);
    case OPT_COLS_SCALE:
        return col->column.typecode == SQLT_NUM ? Tcl_NewIntObj(col->column.scale)
                                                : Tcl_NewStringObj("", 0);
    default:
        return Tcl_NewIntObj(col->column.nullok);
    }
}

/*
 *----------------------------------------------------------------------
 * Oratcl_Cols --
 *    Implements the oracols command:
 *    usage: oracols stm_handle ?option?
 *
 *    results:
 *    latest column names as tcl list
 *      TCL_OK - handle is opened
 *      TCL_ERROR - wrong # args, or handle not opened,
 *----------------------------------------------------------------------
 */

int
Oratcl_Cols(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *stmHashPtr;
    const OratclStms *StmPtr;
    const OratclCols *ColPtr;
    const OratclCols *col;
    Tcl_Obj *result;
    int mode = OPT_COLS_NAME; /* oracols without an option returns the names */

    static const char *const options[] = {"all",       "name",  "size",   "type",
                                          "precision", "scale", "nullok", NULL};

    if (objc < 2 || objc > 3) {
        Tcl_WrongNumArgs(interp, 1, objv, "stm_handle ?-option?");
        return TCL_ERROR;
    }

    if (objc == 3 && Tcl_GetIndexFromObj(interp, objv[2], options, "option", 0, &mode) != TCL_OK) {
        return TCL_ERROR;
    }

    stmHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash, Tcl_GetString(objv[1]));
    if (stmHashPtr == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": handle ", objv[1], " not open");
        return TCL_ERROR;
    }
    StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);

    /* If PL/SQL, use bind_list else use col_list. */
    if (StmPtr->sqltype == OCI_STMT_BEGIN || StmPtr->sqltype == OCI_STMT_DECLARE) {
        ColPtr = StmPtr->bind_list;
    } else {
        ColPtr = StmPtr->col_list;
    }

    result = Tcl_NewListObj(0, NULL);
    for (col = ColPtr; col != NULL; col = col->next) {
        if (mode == OPT_COLS_ALL) {
            Tcl_Obj *row = Tcl_NewListObj(0, NULL);
            int field;

            for (field = OPT_COLS_NAME; field <= OPT_COLS_NULLOK; field++) {
                Tcl_ListObjAppendElement(interp, row, Oratcl_ColField(col, field));
            }
            Tcl_ListObjAppendElement(interp, result, row);
        } else {
            Tcl_ListObjAppendElement(interp, result, Oratcl_ColField(col, mode));
        }
    }

    Tcl_SetObjResult(interp, result);
    return TCL_OK;
}

sword
Oratcl_Attributes(Tcl_Interp *interp, OCIError *errhp, OCIParam *parmh, OratclDesc *column,
                  int explicit)
{
    text *namep;
    ub4 namesz;
    sword rc;
    ub1 prec_ub1;
    sb2 prec_sb2;

    (void) interp;

    /* column name */
    rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &namep,
                     (ub4 *) &column->namesz, (ub4) OCI_ATTR_NAME, (OCIError *) errhp);

    if (rc != OCI_SUCCESS) {
        return rc;
    }

    if (column->name != NULL) {
        ckfree((char *) column->name);
    }
    column->name = (text *) ckalloc((size_t) column->namesz + 1);
    memcpy(column->name, namep, (size_t) column->namesz);
    column->name[column->namesz] = '\0';

    /* column length */
    rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &column->size, (ub4 *) 0,
                     (ub4) OCI_ATTR_DATA_SIZE, (OCIError *) errhp);

    if (rc != OCI_SUCCESS) {
        return rc;
    }

    /* data type code */
    rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &column->typecode, (ub4 *) 0,
                     (ub4) OCI_ATTR_DATA_TYPE, (OCIError *) errhp);

    if (rc != OCI_SUCCESS) {
        return rc;
    }

    /* precision */
    if (explicit) {
        rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &prec_ub1, (ub4 *) 0,
                         (ub4) OCI_ATTR_PRECISION, (OCIError *) errhp);

        if (rc != OCI_SUCCESS) {
            return rc;
        }
        column->prec = prec_ub1;
    } else {
        rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &prec_sb2, (ub4 *) 0,
                         (ub4) OCI_ATTR_PRECISION, (OCIError *) errhp);

        if (rc != OCI_SUCCESS) {
            return rc;
        }

        column->prec = prec_sb2;
    }

    /* scale */
    rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &column->scale, (ub4 *) 0,
                     (ub4) OCI_ATTR_SCALE, (OCIError *) errhp);

    if (rc != OCI_SUCCESS) {
        return rc;
    }

    /* null allowed */
    rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (ub1 *) &column->nullok, (ub4 *) 0,
                     (ub4) OCI_ATTR_IS_NULL, (OCIError *) errhp);

    if (rc != OCI_SUCCESS) {
        return rc;
    }

    /* these types have no precision or scale; what Oracle answers for them means nothing */
    column->textsize = 0;
    if (column->typecode == SQLT_BOL || column->typecode == SQLT_VEC ||
        column->typecode == SQLT_JSON) {
        column->prec = 0;
        column->scale = 0;
    }
    if (column->typecode == SQLT_VEC) {
        /* the number of dimensions becomes the precision; the text form can be much longer
         * than the 8200 bytes Oracle reports as the size, so ask for its real maximum */
        ub4 dimension = 0;
        ub4 maxstr = 0;
        ub1 format = 0;

        if (OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &dimension, (ub4 *) 0,
                        (ub4) OCI_ATTR_VECTOR_DIMENSION, (OCIError *) errhp) == OCI_SUCCESS) {
            column->prec = (int) dimension;
        }
        if (OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &maxstr, (ub4 *) 0,
                        (ub4) OCI_ATTR_VECTOR_MAX_STRING_SIZE, (OCIError *) errhp) == OCI_SUCCESS) {
            column->textsize = maxstr;
        }
        if (column->textsize == 0 &&
            OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &format, (ub4 *) 0,
                        (ub4) OCI_ATTR_VECTOR_DATA_FORMAT, (OCIError *) errhp) == OCI_SUCCESS) {
            /* the client does not say: the longest text of one element and its comma, times the
             * number of elements, and the brackets (a binary vector holds 8 dimensions a byte) */
            switch (format) {
            case OCI_ATTR_VECTOR_FORMAT_FLOAT16:
            case OCI_ATTR_VECTOR_FORMAT_FLOAT32:
                column->textsize = dimension * 17 + 3;
                break;
            case OCI_ATTR_VECTOR_FORMAT_FLOAT64:
                column->textsize = dimension * 25 + 3;
                break;
            case OCI_ATTR_VECTOR_FORMAT_INT8:
                column->textsize = dimension * 5 + 3;
                break;
            case OCI_ATTR_VECTOR_FORMAT_BINARY:
                column->textsize = (dimension / 8 + 1) * 4 + 3;
                break;
            default: /* a flexible vector: the number of dimensions can differ from row to row */
                break;
            }
        }
    }

    /* data type name */
    Tcl_DStringSetLength(&column->typename, 0);
    switch (column->typecode) {
    case SQLT_CHR: /* 1 */
        Tcl_DStringAppend(&column->typename, "VARCHAR2", -1);
        break;
    case SQLT_AFC: /* 96 */
        Tcl_DStringAppend(&column->typename, "CHAR", -1);
        break;
    case SQLT_LNG: /* 8 */
        Tcl_DStringAppend(&column->typename, "LONG", -1);
        break;
    case SQLT_BIN: /* 23 */
        Tcl_DStringAppend(&column->typename, "RAW", -1);
        break;
    case SQLT_LBI: /* 24 */
        Tcl_DStringAppend(&column->typename, "LONG RAW", -1);
        break;
    case SQLT_NUM: /* 2 */
        Tcl_DStringAppend(&column->typename, "NUMBER", -1);
        break;
    case SQLT_IBFLOAT: /* 100 */
        Tcl_DStringAppend(&column->typename, "BINARY_FLOAT", -1);
        break;
    case SQLT_IBDOUBLE: /* 101 */
        Tcl_DStringAppend(&column->typename, "BINARY_DOUBLE", -1);
        break;
    case SQLT_DAT: /* 12 */
        Tcl_DStringAppend(&column->typename, "DATE", -1);
        break;
    case SQLT_RID: /* 11 */
    case SQLT_RDD: /* 104 */
        Tcl_DStringAppend(&column->typename, "ROWID", -1);
        break;
    case SQLT_CUR: /* 102 */
        Tcl_DStringAppend(&column->typename, "CURSOR", -1);
        break;
    case SQLT_CLOB:
        Tcl_DStringAppend(&column->typename, "CLOB", -1);
        break;
    case SQLT_BLOB:
        Tcl_DStringAppend(&column->typename, "BLOB", -1);
        break;
    case 105:
        Tcl_DStringAppend(&column->typename, "MSLABEL", -1);
        break;
    case 106:
        Tcl_DStringAppend(&column->typename, "RAW MSLABEL", -1);
        break;
    case SQLT_TIMESTAMP:
        Tcl_DStringAppend(&column->typename, "TIMESTAMP", -1);
        break;
    case SQLT_TIMESTAMP_TZ:
        Tcl_DStringAppend(&column->typename, "TIMESTAMP WITH TIME ZONE", -1);
        break;
    case SQLT_INTERVAL_YM:
        Tcl_DStringAppend(&column->typename, "INTERVAL YEAR TO MONTH", -1);
        break;
    case SQLT_INTERVAL_DS:
        Tcl_DStringAppend(&column->typename, "INTERVAL DAY TO SECOND", -1);
        break;
    case SQLT_TIMESTAMP_LTZ:
        Tcl_DStringAppend(&column->typename, "TIMESTAMP WITH LOCAL TIME ZONE", -1);
        break;
    case SQLT_BOL: /* 252 */
        Tcl_DStringAppend(&column->typename, "BOOLEAN", -1);
        break;
    case SQLT_VEC: /* 127 */
        Tcl_DStringAppend(&column->typename, "VECTOR", -1);
        break;
    case SQLT_JSON: /* 119 */
        Tcl_DStringAppend(&column->typename, "JSON", -1);
        break;
    case SQLT_NTY:
        /* named type - get the name */
        rc = OCI_AttrGet((dvoid *) parmh, (ub4) OCI_DTYPE_PARAM, (dvoid *) &namep, (ub4 *) &namesz,
                         (ub4) OCI_ATTR_TYPE_NAME, (OCIError *) errhp);
        if (rc != OCI_SUCCESS) {
            return rc;
        }
        Tcl_DStringAppend(&column->typename, (char *) namep, namesz);
        break;
    default:
        Tcl_DStringAppend(&column->typename, "UNKNOWN", -1);
    }

    return rc;
}
