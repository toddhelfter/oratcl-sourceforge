/*
 * oradesc.c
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

/* ORA-04043: the object does not exist as the type that was asked for */
#define ORA_NOT_FOUND 4043
/* ORA-01775: looping chain of synonyms */
#define ORA_SYNONYM_LOOP 1775
/* a synonym chain longer than this is treated as a loop */
#define MAX_SYNONYM_HOPS 32

/*
 * Oratcl_DescCheck --
 *    Record the outcome of an OCI call in the logon handle. The previous
 *    message is discarded so oramsg reports only the latest call, not the
 *    failed attempts that came before a successful one.
 */

static void
Oratcl_DescCheck(Tcl_Interp *interp, OratclLogs *LogPtr, sword rc, int flag)
{
    Tcl_DStringSetLength(&LogPtr->ora_err, 0);
    Oratcl_Checkerr(interp, LogPtr->errhp, rc, flag, &LogPtr->ora_rc, &LogPtr->ora_err);
}

/*
 * Oratcl_DescribeAs --
 *    Describe name as one kind of object (OCI_PTYPE_TABLE, _VIEW or _SYN).
 */

static sword
Oratcl_DescribeAs(Tcl_Interp *interp, OratclLogs *LogPtr, OCIDescribe *dschp,
                  const Tcl_DString *name, ub1 ptype)
{
    sword rc;

    ORATCL_OCI_WAIT(LogPtr, rc,
                    OCI_DescribeAny(LogPtr->svchp, LogPtr->errhp, (dvoid *) Tcl_DStringValue(name),
                                    (ub4) Tcl_DStringLength(name), OCI_OTYPE_NAME, (ub1) 0, ptype,
                                    dschp));
    Oratcl_DescCheck(interp, LogPtr, rc, 1);
    return rc;
}

/*
 * Oratcl_AppendQuoted --
 *    Append an identifier as returned by Oracle in double quotes, so a name
 *    that is mixed case or has special characters is not folded to upper case
 *    or split when it is used in a later describe.
 */

static void
Oratcl_AppendQuoted(Tcl_DString *ds, const text *s, ub4 len)
{
    ub4 i;

    Tcl_DStringAppend(ds, "\"", 1);
    for (i = 0; i < len; i++) {
        if (s[i] == '"') {
            Tcl_DStringAppend(ds, "\"", 1);
        }
        Tcl_DStringAppend(ds, (const char *) &s[i], 1);
    }
    Tcl_DStringAppend(ds, "\"", 1);
}

/*
 * Oratcl_SynonymTarget --
 *    Replace name with the object the synonym described by dschp points to.
 */

static sword
Oratcl_SynonymTarget(Tcl_Interp *interp, OratclLogs *LogPtr, OCIDescribe *dschp, Tcl_DString *name)
{
    OCIParam *parmp;
    text *schema = NULL, *obj = NULL, *link = NULL;
    ub4 schemaLen = 0, objLen = 0, linkLen = 0;
    sword rc;

    rc = OCI_AttrGet((dvoid *) dschp, (ub4) OCI_HTYPE_DESCRIBE, (dvoid *) &parmp, (ub4 *) 0,
                     (ub4) OCI_ATTR_PARAM, (OCIError *) LogPtr->errhp);
    Oratcl_DescCheck(interp, LogPtr, rc, 1);
    if (rc != OCI_SUCCESS) {
        return rc;
    }

    rc = OCI_AttrGet((dvoid *) parmp, (ub4) OCI_DTYPE_PARAM, (dvoid *) &schema, &schemaLen,
                     (ub4) OCI_ATTR_SCHEMA_NAME, (OCIError *) LogPtr->errhp);
    Oratcl_DescCheck(interp, LogPtr, rc, 1);
    if (rc != OCI_SUCCESS) {
        return rc;
    }

    rc = OCI_AttrGet((dvoid *) parmp, (ub4) OCI_DTYPE_PARAM, (dvoid *) &obj, &objLen,
                     (ub4) OCI_ATTR_NAME, (OCIError *) LogPtr->errhp);
    Oratcl_DescCheck(interp, LogPtr, rc, 1);
    if (rc != OCI_SUCCESS) {
        return rc;
    }

    rc = OCI_AttrGet((dvoid *) parmp, (ub4) OCI_DTYPE_PARAM, (dvoid *) &link, &linkLen,
                     (ub4) OCI_ATTR_LINK, (OCIError *) LogPtr->errhp);
    Oratcl_DescCheck(interp, LogPtr, rc, 1);
    if (rc != OCI_SUCCESS) {
        return rc;
    }

    Tcl_DStringSetLength(name, 0);
    if (schema != NULL && schemaLen > 0) {
        Oratcl_AppendQuoted(name, schema, schemaLen);
        Tcl_DStringAppend(name, ".", 1);
    }
    if (obj != NULL) {
        Oratcl_AppendQuoted(name, obj, objLen);
    }
    if (link != NULL && linkLen > 0) {
        Tcl_DStringAppend(name, "@", 1);
        Tcl_DStringAppend(name, (const char *) link, (Tcl_Size) linkLen);
    }

    return OCI_SUCCESS;
}

/*
 * Oratcl_DescribeObject --
 *    Describe a table, a view, or a synonym of either, following a chain of
 *    synonyms to the object at the end of it. name is replaced by the name of
 *    the object that was found. On success dschp holds the description.
 */

static sword
Oratcl_DescribeObject(Tcl_Interp *interp, OratclLogs *LogPtr, OCIDescribe *dschp, Tcl_DString *name)
{
    int hop;

    for (hop = 0; hop <= MAX_SYNONYM_HOPS; hop++) {
        sword rc;

        rc = Oratcl_DescribeAs(interp, LogPtr, dschp, name, OCI_PTYPE_TABLE);
        if (LogPtr->ora_rc == ORA_NOT_FOUND) {
            rc = Oratcl_DescribeAs(interp, LogPtr, dschp, name, OCI_PTYPE_VIEW);
        }
        if (LogPtr->ora_rc != ORA_NOT_FOUND) {
            return rc;
        }

        /* neither a table nor a view, so it may be a synonym */
        rc = OCI_AttrSet((dvoid *) dschp, (ub4) OCI_HTYPE_DESCRIBE, (dvoid *) NULL, (ub4) 0,
                         (ub4) OCI_ATTR_DESC_PUBLIC, (OCIError *) LogPtr->errhp);
        Oratcl_DescCheck(interp, LogPtr, rc, 1);
        if (rc != OCI_SUCCESS) {
            return rc;
        }

        rc = Oratcl_DescribeAs(interp, LogPtr, dschp, name, OCI_PTYPE_SYN);
        if (rc != OCI_SUCCESS) {
            return rc;
        }

        rc = Oratcl_SynonymTarget(interp, LogPtr, dschp, name);
        if (rc != OCI_SUCCESS) {
            return rc;
        }
    }

    LogPtr->ora_rc = ORA_SYNONYM_LOOP;
    Tcl_DStringSetLength(&LogPtr->ora_err, 0);
    Tcl_DStringAppend(&LogPtr->ora_err, "ORA-01775: looping chain of synonyms", -1);
    Tcl_SetObjResult(interp, Tcl_NewStringObj("ORA-01775: looping chain of synonyms", -1));
    return OCI_ERROR;
}

static void
Oratcl_DescField(Tcl_DString *result, const char *value, int width)
{
    Tcl_Size length = Tcl_NumUtfChars(value, -1);

    Tcl_DStringAppend(result, value, -1);
    while (length++ < width) {
        Tcl_DStringAppend(result, " ", 1);
    }
}

static void
Oratcl_DescTableColumn(Tcl_DString *result, const OratclDesc *column)
{
    const char *type = Tcl_DStringValue(&column->typename);
    char numbers[2 * TCL_INTEGER_SPACE + 4];

    Tcl_DStringAppend(result, "\n ", -1);
    Oratcl_DescField(result, (const char *) column->name, 41);
    Tcl_DStringAppend(result, " ", 1);
    Oratcl_DescField(result, column->nullok ? "" : "NOT NULL", 8);
    Tcl_DStringAppend(result, " ", 1);
    Tcl_DStringAppend(result, type, -1);
    if (strcmp(type, "CHAR") == 0 || strcmp(type, "NCHAR") == 0 || strcmp(type, "VARCHAR2") == 0 ||
        strcmp(type, "NVARCHAR2") == 0) {
        snprintf(numbers, sizeof(numbers), "(%d)", (int) column->size);
        Tcl_DStringAppend(result, numbers, -1);
    } else if (strcmp(type, "NUMBER") == 0 && column->prec != 0) {
        if (column->scale != 0) {
            snprintf(numbers, sizeof(numbers), "(%d,%d)", column->prec, (int) column->scale);
        } else {
            snprintf(numbers, sizeof(numbers), "(%d)", column->prec);
        }
        Tcl_DStringAppend(result, numbers, -1);
    }
}

/*
 *----------------------------------------------------------------------
 *
 * Oratcl_Describe --
 *    Implements the oradesc command:
 *    usage: oradesc lda_handle table_name ?--format table?
 *
 *    results:
 *    table information
 *      TCL_OK -
 *      TCL_ERROR -
 *----------------------------------------------------------------------
 */

int
Oratcl_Describe(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *logHashPtr;
    OratclLogs *LogPtr;

    sword rc;

    OCIDescribe *dschp = (OCIDescribe *) 0;

    const char *tmp_str;
    Tcl_Size tmp_len;

    Tcl_DString tblStr, resStr;
    char numbuf[TCL_INTEGER_SPACE];

    OCIParam *parmp, *collst, *parmh;
    ub2 numcols;
    int pos;

    OratclDesc column;

    int tcl_return = TCL_OK;
    int table_format = 0;
    int option_index;
    static const char *const options[] = {"--format", "-format", NULL};
    static const char *const formats[] = {"table", NULL};

    Tcl_DStringInit(&tblStr);
    Tcl_DStringInit(&resStr);

    /* Initialize the column structure */
    column.typecode = 0;
    Tcl_DStringInit(&column.typename);
    column.size = 0;
    column.name = NULL;
    column.namesz = 0;
    column.prec = 0;
    column.scale = 0;
    column.nullok = 0;
    column.valuep = NULL;
    column.valuesz = 0;

    if (objc != 3 && objc != 5) {
        Tcl_WrongNumArgs(interp, 1, objv, "lda_handle table_name ?--format table?");
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    if (objc == 5) {
        if (Tcl_GetIndexFromObj(interp, objv[3], options, "option", TCL_EXACT, &option_index) !=
                TCL_OK ||
            Tcl_GetIndexFromObj(interp, objv[4], formats, "format", TCL_EXACT, &option_index) !=
                TCL_OK) {
            tcl_return = TCL_ERROR;
            goto common_exit;
        }
        table_format = 1;
    }

    logHashPtr = Tcl_FindHashEntry(OratclStatePtr->logHash, Tcl_GetString(objv[1]));

    if (logHashPtr == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": lda_handle ", objv[1], " not valid");
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    LogPtr = (OratclLogs *) Tcl_GetHashValue(logHashPtr);
    Tcl_DStringSetLength(&LogPtr->ora_err, 0);

    rc = OCI_HandleAlloc((dvoid *) LogPtr->envhp, (dvoid *) &dschp, (ub4) OCI_HTYPE_DESCRIBE,
                         (size_t) 0, (dvoid **) 0);

    Oratcl_DescCheck(interp, LogPtr, rc, 1);

    if (rc != OCI_SUCCESS) {
        dschp = NULL;
        Oratcl_ErrorMsg(interp, objv[0], ": handle allocation failed", (Tcl_Obj *) NULL,
                        (char *) NULL);
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    tmp_str = Tcl_GetStringFromObj(objv[2], &tmp_len);
    Tcl_DStringAppend(&tblStr, tmp_str, tmp_len);

    rc = Oratcl_DescribeObject(interp, LogPtr, dschp, &tblStr);
    if (rc != OCI_SUCCESS) {
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    /* get the parameter descriptor */
    rc = OCI_AttrGet((dvoid *) dschp, (ub4) OCI_HTYPE_DESCRIBE, (dvoid *) &parmp, (ub4 *) 0,
                     (ub4) OCI_ATTR_PARAM, (OCIError *) LogPtr->errhp);

    Oratcl_DescCheck(interp, LogPtr, rc, 0);
    if (rc != OCI_SUCCESS) {
        Oratcl_ErrorMsg(interp, objv[0], " error ", objv[1], (char *) NULL);
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    /* number of columns */
    rc = OCI_AttrGet((dvoid *) parmp, (ub4) OCI_DTYPE_PARAM, (dvoid *) &numcols, (ub4 *) 0,
                     (ub4) OCI_ATTR_NUM_COLS, (OCIError *) LogPtr->errhp);

    Oratcl_DescCheck(interp, LogPtr, rc, 0);
    if (rc != OCI_SUCCESS) {
        Oratcl_ErrorMsg(interp, objv[0], " error ", objv[1], (char *) NULL);
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    /* column list of the table */
    rc = OCI_AttrGet((dvoid *) parmp, (ub4) OCI_DTYPE_PARAM, (dvoid *) &collst, (ub4 *) 0,
                     (ub4) OCI_ATTR_LIST_COLUMNS, (OCIError *) LogPtr->errhp);

    Oratcl_DescCheck(interp, LogPtr, rc, 0);
    if (rc != OCI_SUCCESS) {
        Oratcl_ErrorMsg(interp, objv[0], " error ", objv[1], (char *) NULL);
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    if (table_format) {
        Tcl_DStringAppend(&resStr, " ", 1);
        Oratcl_DescField(&resStr, "Name", 41);
        Tcl_DStringAppend(&resStr, " ", 1);
        Oratcl_DescField(&resStr, "Null?", 8);
        Tcl_DStringAppend(&resStr, " Type\n ", -1);
        Oratcl_DescField(&resStr, "_________________________________________", 41);
        Tcl_DStringAppend(&resStr, " ________ ____________________________", -1);
    }

    /* now describe each column */
    for (pos = 1; pos <= numcols; pos++) {

        /* get the parameter descriptor for each column */
        rc = OCI_ParamGet((dvoid *) collst, (ub4) OCI_DTYPE_PARAM, LogPtr->errhp, (dvoid *) &parmh,
                          (ub4) pos);

        Oratcl_DescCheck(interp, LogPtr, rc, 0);
        if (rc != OCI_SUCCESS) {
            Oratcl_ErrorMsg(interp, objv[0], " error ", objv[1], (char *) NULL);
            tcl_return = TCL_ERROR;
            goto common_exit;
        }

        Tcl_DStringSetLength(&column.typename, 0);

        rc = Oratcl_Attributes(interp, LogPtr->errhp, parmh, &column, 1);
        Oratcl_DescCheck(interp, LogPtr, rc, 1);
        if (rc != OCI_SUCCESS) {
            Oratcl_ErrorMsg(interp, objv[0], " error ", objv[1], (char *) NULL);
            tcl_return = TCL_ERROR;
            goto common_exit;
        }

        if (table_format) {
            Oratcl_DescTableColumn(&resStr, &column);
        } else {
            Tcl_DStringStartSublist(&resStr);
            Tcl_DStringAppendElement(&resStr, (char *) column.name);

            snprintf(numbuf, sizeof(numbuf), "%d", (int) column.size);
            Tcl_DStringAppendElement(&resStr, numbuf);

            Tcl_DStringAppendElement(&resStr, Tcl_DStringValue(&column.typename));

            snprintf(numbuf, sizeof(numbuf), "%d", (int) column.prec);
            Tcl_DStringAppendElement(&resStr, numbuf);

            snprintf(numbuf, sizeof(numbuf), "%d", (int) column.scale);
            Tcl_DStringAppendElement(&resStr, numbuf);

            snprintf(numbuf, sizeof(numbuf), "%d", (int) column.nullok);
            Tcl_DStringAppendElement(&resStr, numbuf);

            Tcl_DStringEndSublist(&resStr);
        }

        ckfree((char *) column.name);
        column.name = NULL;
    }

    Tcl_SetObjResult(interp,
                     Tcl_NewStringObj(Tcl_DStringValue(&resStr), Tcl_DStringLength(&resStr)));

common_exit:

    if (column.name != NULL) {
        ckfree((char *) column.name);
    }
    Tcl_DStringFree(&column.typename);

    if (dschp != NULL) {
        (void) OCI_HandleFree((dvoid *) dschp, (ub4) OCI_HTYPE_DESCRIBE);
    }

    Tcl_DStringFree(&tblStr);
    Tcl_DStringFree(&resStr);

    return tcl_return;
}
