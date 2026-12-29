/*
 * orabind.c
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
#include "oratcl.h"

/*
 * Oratcl_ArrayPutElement --
 *    OCI callback for an array DML bind: hands OCI the iter-th element of the
 *    Tcl list the column was bound with. The list is owned by the column and
 *    released with it, so the string stays valid until the statement is run.
 */

static sb4
Oratcl_ArrayPutElement(dvoid *ictxp, OCIBind *bindp, ub4 iter, ub4 index, dvoid **bufpp, ub4 *alenp,
                       ub1 *piecep, dvoid **indpp)
{
    const OratclCols *col = ictxp;
    Tcl_Obj *element = NULL;
    Tcl_Size len;

    (void) bindp;
    (void) index;

    if (Tcl_ListObjIndex(NULL, col->array_values, (Tcl_Size) iter, &element) != TCL_OK ||
        element == NULL) {
        return OCI_ERROR;
    }

    *bufpp = Tcl_GetStringFromObj(element, &len);
    *alenp = (ub4) len;
    *piecep = OCI_ONE_PIECE;
    *indpp = NULL;

    return OCI_CONTINUE;
}

/* the statement types that accept an array of values */
static int
Oratcl_IsDmlType(ub2 sqltype)
{
    return sqltype == OCI_STMT_UPDATE || sqltype == OCI_STMT_INSERT || sqltype == OCI_STMT_DELETE ||
           sqltype == OCI_STMT_MERGE;
}

static int
Oratcl_SameName(const OratclCols *col, const char *name, Tcl_Size nameLen)
{
    return (Tcl_Size) col->column.namesz == nameLen && memcmp(col->column.name, name, nameLen) == 0;
}

/*
 * Oratcl_BindStoreValue --
 *    Copy a bind value into the buffer of a column as the UTF-8 bytes Tcl
 *    holds (the client character set is UTF-8 unless NLS_LANG names another).
 *    Returns 0, and stores nothing, if the value does not fit in the buffer.
 */

static int
Oratcl_BindStoreValue(OratclCols *col, Tcl_Obj *valueObj)
{
    Tcl_Size srcLen;
    const char *src = Tcl_GetStringFromObj(valueObj, &srcLen);
    int fits = (size_t) srcLen <= (size_t) col->column.valuesz;

    /* the buffer holds valuesz bytes plus a terminator */
    if (fits) {
        memcpy(col->column.valuep, src, (size_t) srcLen);
        col->column.valuep[srcLen] = '\0';
    }
    return fits;
}

static int
Oratcl_BindStoreBoolean(Tcl_Interp *interp, OratclCols *col, Tcl_Obj *valueObj)
{
    Tcl_Size len;
    int value = 0;

    (void) Tcl_GetStringFromObj(valueObj, &len);
    if (len != 0 && Tcl_GetBooleanFromObj(interp, valueObj, &value) != TCL_OK) {
        return TCL_ERROR;
    }
    memcpy(col->column.valuep, &value, sizeof(value));
    col->indp[0] = len == 0 ? -1 : 0;
    return TCL_OK;
}

/*
 * Oratcl_BindOne --
 *    Create the column for one :name value pair, bind it to the statement and
 *    return it in *colPtr. On error the interpreter result is set and the
 *    column is freed.
 */

static int
Oratcl_BindOne(Tcl_Interp *interp, OratclState *OratclStatePtr, Tcl_Obj *cmdObj,
               Tcl_HashEntry *stmHashPtr, OratclStms *StmPtr, OratclLogs *LogPtr, Tcl_Obj *nameObj,
               Tcl_Obj *valueObj, int first, int booleanBind, OratclCols **colPtr)
{
    OratclCols *col;
    Tcl_HashEntry *refHashPtr = NULL;
    OratclStms *RefPtr = NULL;
    const char *name;
    Tcl_Size nameLen;
    Tcl_Size arrayCount = 0;
    ub4 arrayMax = 0;
    sword rc;

    name = Tcl_GetStringFromObj(nameObj, &nameLen);
    if (*name != ':') {
        Oratcl_ErrorMsg(interp, cmdObj, ": bind variable '", nameObj, "' does not begin with ':'");
        return TCL_ERROR;
    }

    if (StmPtr->array_dml) {
        Tcl_Obj **elements;
        Tcl_Size j;

        if (Tcl_ListObjGetElements(NULL, valueObj, &arrayCount, &elements) != TCL_OK) {
            Oratcl_ErrorMsg(interp, cmdObj, ": invalid list", (Tcl_Obj *) NULL, (char *) NULL);
            return TCL_ERROR;
        }
        if (first) {
            StmPtr->iters = (ub4) arrayCount;
        } else if ((Tcl_Size) StmPtr->iters != arrayCount) {
            Oratcl_ErrorMsg(interp, cmdObj, ": array dml columns not equal lengths",
                            (Tcl_Obj *) NULL, (char *) NULL);
            return TCL_ERROR;
        }
        for (j = 0; j < arrayCount; j++) {
            Tcl_Size len;

            (void) Tcl_GetStringFromObj(elements[j], &len);
            if ((ub4) len > arrayMax) {
                arrayMax = (ub4) len;
            }
        }
    } else if (!booleanBind) {
        refHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash, Tcl_GetString(valueObj));
    }

    if (refHashPtr != NULL) {
        RefPtr = (OratclStms *) Tcl_GetHashValue(refHashPtr);

        if (refHashPtr == stmHashPtr) {
            Oratcl_ErrorMsg(interp, cmdObj, ": bind cursor for ", nameObj,
                            " same as cursor_handle");
            return TCL_ERROR;
        }

        if (RefPtr->logid != StmPtr->logid) {
            Oratcl_ErrorMsg(interp, cmdObj, ": bind cursor for ", nameObj,
                            " not from same login handle as statement handle");
            return TCL_ERROR;
        }
    }

    col = Oratcl_ColAlloc(StmPtr->fetchmem);
    if (col == NULL) {
        Oratcl_ErrorMsg(interp, cmdObj, ": cannot malloc new col", (Tcl_Obj *) NULL, (char *) NULL);
        return TCL_ERROR;
    }
    col->bindPtr = refHashPtr;

    col->column.name = (text *) ckalloc((size_t) nameLen + 1);
    memcpy(col->column.name, name, (size_t) nameLen);
    col->column.name[nameLen] = '\0';
    col->column.namesz = (ub4) nameLen;
    col->column.typecode = SQLT_STR;
    col->rlenp[0] = 0;
    col->rcodep[0] = 0;
    col->bindp = (OCIBind *) 0;

    if (StmPtr->array_dml) {
        Tcl_IncrRefCount(valueObj);
        col->array_values = valueObj;
        col->array_count = arrayCount;
    } else {
        /* allocate adequate space for reuse */
        col->column.valuesz = booleanBind ? (ub4) sizeof(int) : (ub4) StmPtr->bindsize;
        col->column.valuep = Tcl_AttemptAlloc((size_t) col->column.valuesz + (booleanBind ? 0 : 1));
        if (col->column.valuep == NULL) {
            Oratcl_ColFree(col);
            Oratcl_ErrorMsg(interp, cmdObj, ": allocation failure", nameObj, (char *) NULL);
            return TCL_ERROR;
        }
        if (booleanBind) {
            col->column.typecode = SQLT_BOL;
            col->dty = SQLT_BOL;
            if (Oratcl_BindStoreBoolean(interp, col, valueObj) != TCL_OK) {
                Oratcl_ColFree(col);
                return TCL_ERROR;
            }
        } else if (!Oratcl_BindStoreValue(col, valueObj)) {
            Oratcl_ColFree(col);
            Oratcl_ErrorMsg(interp, cmdObj, ": bind value for ", nameObj,
                            " is too large for bindsize");
            return TCL_ERROR;
        }
    }

    if (StmPtr->array_dml) {
        rc = OCI_BindByName(StmPtr->stmhp, (OCIBind **) &col->bindp, LogPtr->errhp,
                            (text *) col->column.name, (sb4) col->column.namesz, (dvoid *) NULL,
                            (sb4) (arrayMax + 1), (ub2) SQLT_CHR, (dvoid *) NULL, (ub2 *) 0,
                            (ub2 *) 0, (ub4) 0, (ub4 *) 0, (ub4) OCI_DATA_AT_EXEC);
        if (rc == OCI_SUCCESS) {
            rc = OCI_BindDynamic(col->bindp, LogPtr->errhp, (dvoid *) col, Oratcl_ArrayPutElement,
                                 (dvoid *) NULL, NULL);
        }
    } else if (refHashPtr != NULL) {
        col->column.typecode = SQLT_CUR;
        rc = OCI_BindByName(StmPtr->stmhp, (OCIBind **) &col->bindp, LogPtr->errhp,
                            (text *) col->column.name, (sb4) col->column.namesz,
                            (dvoid *) &RefPtr->stmhp, (sb4) 0, (ub2) SQLT_RSET, (dvoid *) 0,
                            (ub2 *) 0, (ub2 *) 0, (ub4) 0, (ub4 *) 0, (ub4) OCI_DEFAULT);
    } else {
        rc = OCI_BindByName(
            StmPtr->stmhp, (OCIBind **) &col->bindp, LogPtr->errhp, (text *) col->column.name,
            (sb4) col->column.namesz, (dvoid *) col->column.valuep,
            (sb4) (col->column.valuesz + (booleanBind ? 0 : 1)), col->dty, (dvoid *) &col->indp[0],
            (ub2 *) 0, (ub2 *) 0, (ub4) 0, (ub4 *) 0, (ub4) OCI_DEFAULT);
    }

    if (rc != OCI_SUCCESS) {
        Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
        Oratcl_ColFree(col);
        return TCL_ERROR;
    }

    if (RefPtr != NULL) {
        Oratcl_ColFree(RefPtr->col_list);
        RefPtr->col_list = NULL;
        Oratcl_ColFree(RefPtr->bind_list);
        RefPtr->bind_list = NULL;
        RefPtr->fetchidx = RefPtr->fetchmem;
        RefPtr->fetch_end = 0;  /* try to fetch */
        RefPtr->fetch_cnt = 0;  /* start fetch cnt at zero */
        RefPtr->append_cnt = 0; /* start append cnt at zero */
    }

    *colPtr = col;
    return TCL_OK;
}

/*
 * Oratcl_BindMerge --
 *    A new set of columns has been bound over an earlier set. Free every
 *    earlier column that a new one replaces; keep the others, which OCI may
 *    still use, by appending them to the new list (tail is its last column).
 */

static void
Oratcl_BindMerge(OratclCols *old, const OratclCols *newList, OratclCols *tail)
{
    while (old != NULL) {
        OratclCols *next = old->next;
        const OratclCols *c = newList;

        old->next = NULL;
        while (c != NULL && !Oratcl_SameName(c, (const char *) old->column.name,
                                             (Tcl_Size) old->column.namesz)) {
            c = c->next;
        }
        if (c != NULL) {
            Oratcl_ColFree(old);
        } else {
            tail->next = old;
            tail = old;
        }
        old = next;
    }
}

/*
 * Oratcl_BindValues --
 *    Reuse existing buffers and append new binds to the statement.
 */

static int
Oratcl_BindValues(Tcl_Interp *interp, OratclState *OratclStatePtr, Tcl_Obj *cmdObj,
                  Tcl_HashEntry *stmHashPtr, OratclStms *StmPtr, OratclLogs *LogPtr, int objc,
                  Tcl_Obj *const objv[], int parm_cnt, int booleanBind)
{
    for (; parm_cnt + 1 < objc; parm_cnt += 2) {
        const char *name;
        Tcl_Size nameLen;
        OratclCols *col;

        name = Tcl_GetStringFromObj(objv[parm_cnt], &nameLen);
        for (col = StmPtr->bind_list; col != NULL; col = col->next) {
            if (Oratcl_SameName(col, name, nameLen)) {
                break;
            }
        }
        if (col == NULL || (col->column.typecode == SQLT_BOL) != booleanBind) {
            OratclCols **slot;

            if (Oratcl_BindOne(interp, OratclStatePtr, cmdObj, stmHashPtr, StmPtr, LogPtr,
                               objv[parm_cnt], objv[parm_cnt + 1], 0, booleanBind,
                               &col) != TCL_OK) {
                return TCL_ERROR;
            }
            /*
             * OCI can return the same bind handle for different spellings of
             * one name. Keep the newly bound buffer and its original position.
             */
            for (slot = &StmPtr->bind_list; *slot != NULL && (*slot)->bindp != col->bindp;
                 slot = &(*slot)->next) {
            }
            if (*slot != NULL) {
                OratclCols *old = *slot;

                col->next = old->next;
                old->next = NULL;
                Oratcl_ColFree(old);
            }
            *slot = col;
        } else if (booleanBind) {
            if (Oratcl_BindStoreBoolean(interp, col, objv[parm_cnt + 1]) != TCL_OK) {
                return TCL_ERROR;
            }
        } else if (!Oratcl_BindStoreValue(col, objv[parm_cnt + 1])) {
            Oratcl_ErrorMsg(interp, cmdObj, ": bind value for ", objv[parm_cnt],
                            " is too large for bindsize");
            return TCL_ERROR;
        }
    }

    Tcl_SetObjResult(interp, Tcl_NewIntObj(0));
    return TCL_OK;
}

/*
 *----------------------------------------------------------------------
 * Oratcl_Bind --
 *    Implements the orabind command:
 *    usage: orabind stm_handle :bindname value ...
 *    usage: ::oratcl::orabind stm_handle :bindname value ...
 *
 *    results:
 *    return code from OCIBindByName
 *      TCL_OK - binding successful
 *      TCL_ERROR - wrong # args, handle not opened, or OCI error
 *----------------------------------------------------------------------
 */
int
Oratcl_Bind(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *stmHashPtr;
    OratclStms *StmPtr;
    OratclLogs *LogPtr;
    OratclCols *newList = NULL;
    OratclCols *tail = NULL;
    int parm_cnt = 2;
    int arrayDml;
    int booleanBind = 0;
    int first;

    if (objc < 2) {
        Tcl_WrongNumArgs(interp, 1, objv, "stm_handle [ :varname value ] ...");
        return TCL_ERROR;
    }

    stmHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash, Tcl_GetString(objv[1]));
    if (stmHashPtr == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": handle ", objv[1], " not open");
        return TCL_ERROR;
    }

    StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);
    LogPtr = (OratclLogs *) Tcl_GetHashValue(StmPtr->logHashPtr);

    /* check for arraydml parameter */
    arrayDml = StmPtr->array_dml;
    if (objc >= 3) {
        const char *p = Tcl_GetString(objv[2]);

        if (*p == '-') {
            p++;
        }
        if (strcmp(p, "arraydml") == 0) {
            arrayDml = 1;
            parm_cnt = 3;
        } else if (strcmp(p, "boolean") == 0 && Tcl_GetString(objv[2])[0] == '-') {
            booleanBind = 1;
            parm_cnt = 3;
        }
    }
    if (booleanBind && arrayDml) {
        Oratcl_ErrorMsg(interp, objv[0], ": -boolean cannot be used with array DML",
                        (Tcl_Obj *) NULL, (char *) NULL);
        return TCL_ERROR;
    }
    if (arrayDml) {
        OratclCols *col;

        for (col = StmPtr->bind_list; col != NULL; col = col->next) {
            if (col->column.typecode == SQLT_BOL) {
                Oratcl_ErrorMsg(interp, objv[0],
                                ": reparse before using array DML with Boolean binds",
                                (Tcl_Obj *) NULL, (char *) NULL);
                return TCL_ERROR;
            }
        }
    }
    if (booleanBind && objc == parm_cnt) {
        Tcl_WrongNumArgs(interp, 1, objv, "stm_handle -boolean :varname value ?...?");
        return TCL_ERROR;
    }
    if (arrayDml && !Oratcl_IsDmlType(StmPtr->sqltype)) {
        Oratcl_ErrorMsg(interp, objv[0], ": cannot use -arraydml option on non-dml statement",
                        (Tcl_Obj *) NULL, (char *) NULL);
        return TCL_ERROR;
    }
    if ((objc - parm_cnt) % 2 != 0) {
        Tcl_WrongNumArgs(interp, 1, objv, "stm_handle [ :varname value ] ...");
        return TCL_ERROR;
    }

    StmPtr->array_dml = arrayDml;
    StmPtr->ora_rc = 0;
    Tcl_DStringSetLength(&StmPtr->ora_err, 0);
    StmPtr->ora_row = 0;

    if (!arrayDml) {
        return Oratcl_BindValues(interp, OratclStatePtr, objv[0], stmHashPtr, StmPtr, LogPtr, objc,
                                 objv, parm_cnt, booleanBind);
    }

    for (first = 1; parm_cnt + 1 < objc; parm_cnt += 2, first = 0) {
        OratclCols *col = NULL;

        if (Oratcl_BindOne(interp, OratclStatePtr, objv[0], stmHashPtr, StmPtr, LogPtr,
                           objv[parm_cnt], objv[parm_cnt + 1], first, 0, &col) != TCL_OK) {
            /* OCI still points at the columns that were bound, so keep them */
            if (tail != NULL) {
                tail->next = StmPtr->bind_list;
                StmPtr->bind_list = newList;
            }
            return TCL_ERROR;
        }
        if (tail == NULL) {
            newList = col;
        } else {
            tail->next = col;
        }
        tail = col;
    }

    if (newList != NULL) {
        Oratcl_BindMerge(StmPtr->bind_list, newList, tail);
        StmPtr->bind_list = newList;
    }

    Tcl_SetObjResult(interp, Tcl_NewIntObj(0));
    return TCL_OK;
}
