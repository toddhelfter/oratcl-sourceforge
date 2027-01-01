/*
 * oraconfig.c
 *
 * Oracle interface to Tcl
 *
 * Copyright 2017-2026 Todd M. Helfter
 *
 * See the file "license.terms" for information on usage and redistribution
 * of this file, and for a DISCLAIMER OF ALL WARRANTIES.
 *
 */

#include <limits.h>
#include <stddef.h>

#include "oratclInt.h"
#include "oratclTypes.h"
#include "oratclExtern.h"

/* how an option's value is validated and stored */
enum {
    CFG_INT,      /* integer in [min, max], stored in an int field of OratclStms */
    CFG_BOOL,     /* boolean, stored in an int field of OratclStms */
    CFG_NULLVALUE /* Tcl_Obj owned by the statement */
};

typedef struct {
    const char *name; /* must stay first: Tcl_GetIndexFromObjStruct reads it */
    int kind;
    int min;
    int max;
    size_t offset; /* of the int field in OratclStms (CFG_INT, CFG_BOOL) */
} ConfigOpt;

/* the options in the order oraconfig lists them; the NULL name ends the table */
static const ConfigOpt configOpts[] = {
    {"longsize", CFG_INT, 0, MAX_LONG_SIZE, offsetof(OratclStms, longsize)},
    {"bindsize", CFG_INT, 0, INT_MAX, offsetof(OratclStms, bindsize)},
    {"nullvalue", CFG_NULLVALUE, 0, 0, 0},
    {"fetchrows", CFG_INT, 1, MAX_FETCH_ROWS, offsetof(OratclStms, fetchrows)},
    {"lobpsize", CFG_INT, 0, MAX_LOBP_SIZE, offsetof(OratclStms, lobpsize)},
    {"longpsize", CFG_INT, 0, MAX_LONGP_SIZE, offsetof(OratclStms, longpsize)},
    {"numbsize", CFG_INT, 1, MAX_NUMB_SIZE, offsetof(OratclStms, numbsize)},
    {"datesize", CFG_INT, 1, MAX_DATE_SIZE, offsetof(OratclStms, datesize)},
    {"nativeboolean", CFG_BOOL, 0, 0, offsetof(OratclStms, nativeboolean)},
    {NULL, 0, 0, 0, 0}};

#define CONFIG_OPT_COUNT ((int) (sizeof(configOpts) / sizeof(configOpts[0])) - 1)

typedef struct {
    const char *name;
    ub4 attribute;
    Tcl_Size maxBytes;
} TraceOpt;

static const TraceOpt traceOpts[] = {{"module", OCI_ATTR_MODULE, 48},
                                     {"action", OCI_ATTR_ACTION, 32},
                                     {"clientidentifier", OCI_ATTR_CLIENT_IDENTIFIER, 64},
                                     {"autocommit", 0, 0},
                                     {NULL, 0, 0}};

#define TRACE_OPT_COUNT ((int) (sizeof(traceOpts) / sizeof(traceOpts[0])) - 1)

static int
Oratcl_ConfigTrace(Tcl_Interp *interp, OratclLogs *log, int objc, Tcl_Obj *const objv[])
{
    int index;
    int i;

    if (objc == 2) {
        Tcl_Obj *items[2 * TRACE_OPT_COUNT];
        int count = 0;

        for (i = 0; i < TRACE_OPT_COUNT; i++) {
            items[count++] = Tcl_NewStringObj(traceOpts[i].name, -1);
            if (traceOpts[i].attribute == 0) {
                items[count++] = Tcl_NewBooleanObj(log->autocom);
            } else {
                items[count++] = log->trace_labels[i] != NULL ? log->trace_labels[i] : Tcl_NewObj();
            }
        }
        Tcl_SetObjResult(interp, Tcl_NewListObj(count, items));
        return TCL_OK;
    }
    if (objc == 3) {
        if (Tcl_GetIndexFromObjStruct(interp, objv[2], traceOpts, sizeof(TraceOpt), "optionName",
                                      TCL_EXACT, &index) != TCL_OK) {
            return TCL_ERROR;
        }
        if (traceOpts[index].attribute == 0) {
            Tcl_SetObjResult(interp, Tcl_NewBooleanObj(log->autocom));
        } else {
            Tcl_SetObjResult(interp, log->trace_labels[index] != NULL ? log->trace_labels[index]
                                                                      : Tcl_NewObj());
        }
        return TCL_OK;
    }

    for (i = 3; i < objc; i += 2) {
        Tcl_Size length, chars, j;
        const char *value;
        const Tcl_UniChar *unicode;

        if (Tcl_GetIndexFromObjStruct(interp, objv[i - 1], traceOpts, sizeof(TraceOpt),
                                      "optionName", TCL_EXACT, &index) != TCL_OK) {
            return TCL_ERROR;
        }
        if (traceOpts[index].attribute == 0) {
            int boolValue;

            if (Tcl_GetBooleanFromObj(NULL, objv[i], &boolValue) != TCL_OK) {
                Tcl_SetObjResult(interp,
                                 Tcl_ObjPrintf("%s: option autocommit: expected boolean value "
                                               "but got \"%s\"",
                                               Tcl_GetString(objv[0]), Tcl_GetString(objv[i])));
                return TCL_ERROR;
            }
            continue;
        }
        unicode = Tcl_GetUnicodeFromObj(objv[i], &chars);
        for (j = 0; j < chars; j++) {
            if (unicode[j] == 0) {
                Tcl_SetObjResult(interp,
                                 Tcl_ObjPrintf("%s: option %s: value contains a NUL character",
                                               Tcl_GetString(objv[0]), traceOpts[index].name));
                return TCL_ERROR;
            }
        }
        value = Tcl_GetStringFromObj(objv[i], &length);
        if (length > traceOpts[index].maxBytes) {
            Tcl_SetObjResult(interp, Tcl_ObjPrintf("%s: option %s: value exceeds %d UTF-8 bytes",
                                                   Tcl_GetString(objv[0]), traceOpts[index].name,
                                                   (int) traceOpts[index].maxBytes));
            return TCL_ERROR;
        }
        if (traceOpts[index].attribute == OCI_ATTR_CLIENT_IDENTIFIER && length > 0 &&
            value[0] == ':') {
            Tcl_SetObjResult(interp, Tcl_ObjPrintf("%s: option %s: value must not begin with ':'",
                                                   Tcl_GetString(objv[0]), traceOpts[index].name));
            return TCL_ERROR;
        }
    }

    log->ora_rc = 0;
    Tcl_DStringSetLength(&log->ora_err, 0);
    for (i = 3; i < objc; i += 2) {
        Tcl_Size length;
        const char *value;
        sword rc;

        (void) Tcl_GetIndexFromObjStruct(interp, objv[i - 1], traceOpts, sizeof(TraceOpt),
                                         "optionName", TCL_EXACT, &index);
        if (traceOpts[index].attribute == 0) {
            int boolValue;

            if (Tcl_GetBooleanFromObj(interp, objv[i], &boolValue) != TCL_OK) {
                return TCL_ERROR;
            }
            log->autocom = boolValue;
            continue;
        }
        value = Tcl_GetStringFromObj(objv[i], &length);
        ORATCL_OCI_WAIT(log, rc,
                        OCI_AttrSet(log->usrhp, OCI_HTYPE_SESSION,
                                    length == 0 ? NULL : (dvoid *) value, (ub4) length,
                                    traceOpts[index].attribute, log->errhp));
        if (rc != OCI_SUCCESS && rc != OCI_SUCCESS_WITH_INFO) {
            Tcl_DStringSetLength(&log->ora_err, 0);
            if (rc == OCI_ERROR) {
                Oratcl_Checkerr(interp, log->errhp, rc, 1, &log->ora_rc, &log->ora_err);
            }
            if (rc != OCI_ERROR || Tcl_DStringLength(&log->ora_err) == 0) {
                if (rc != OCI_ERROR || log->ora_rc == 0) {
                    log->ora_rc = (int) rc;
                }
                Tcl_SetObjResult(interp, Tcl_ObjPrintf("%s: option %s: OCI status %d",
                                                       Tcl_GetString(objv[0]),
                                                       traceOpts[index].name, (int) rc));
                Tcl_DStringAppend(&log->ora_err, Tcl_GetStringResult(interp), -1);
            }
            return TCL_ERROR;
        }
        if (rc == OCI_SUCCESS_WITH_INFO) {
            Oratcl_Checkerr(interp, log->errhp, rc, 0, &log->ora_rc, &log->ora_err);
        }
        Tcl_IncrRefCount(objv[i]);
        if (log->trace_labels[index] != NULL) {
            Tcl_DecrRefCount(log->trace_labels[index]);
        }
        log->trace_labels[index] = objv[i];
    }
    return TCL_OK;
}

static int *
Oratcl_ConfigField(OratclStms *StmPtr, const ConfigOpt *opt)
{
    return (int *) ((char *) StmPtr + opt->offset);
}

/*
 * Oratcl_ConfigGetValue --
 *    Returns a new Tcl_Obj holding the current value of one option.
 */

static Tcl_Obj *
Oratcl_ConfigGetValue(OratclStms *StmPtr, const ConfigOpt *opt)
{
    switch (opt->kind) {
    case CFG_INT:
        return Tcl_NewIntObj(*Oratcl_ConfigField(StmPtr, opt));
    case CFG_BOOL:
        return Tcl_NewBooleanObj(*Oratcl_ConfigField(StmPtr, opt));
    case CFG_NULLVALUE:
        return Tcl_DuplicateObj(StmPtr->nullvalue);
    }
    return Tcl_NewObj();
}

/*
 * Oratcl_ConfigParse --
 *    Checks that valueObj is acceptable for opt and, for integer and boolean
 *    kinds, leaves the parsed number in *valuePtr. Nothing is modified, so a
 *    caller can validate every option of a command before applying any.
 */

static int
Oratcl_ConfigParse(Tcl_Interp *interp, Tcl_Obj *cmdObj, const ConfigOpt *opt, Tcl_Obj *valueObj,
                   int *valuePtr)
{
    *valuePtr = 0;

    if (opt->kind == CFG_INT) {
        if (Tcl_GetIntFromObj(NULL, valueObj, valuePtr) != TCL_OK || *valuePtr < opt->min ||
            *valuePtr > opt->max) {
            Tcl_SetObjResult(
                interp,
                Tcl_ObjPrintf("%s: option %s: expected integer between %d and %d but got \"%s\"",
                              Tcl_GetString(cmdObj), opt->name, opt->min, opt->max,
                              Tcl_GetString(valueObj)));
            return TCL_ERROR;
        }
    } else if (opt->kind == CFG_BOOL) {
        if (Tcl_GetBooleanFromObj(NULL, valueObj, valuePtr) != TCL_OK) {
            Tcl_SetObjResult(
                interp, Tcl_ObjPrintf("%s: option %s: expected boolean value but got \"%s\"",
                                      Tcl_GetString(cmdObj), opt->name, Tcl_GetString(valueObj)));
            return TCL_ERROR;
        }
    }
    return TCL_OK;
}

/*
 * Oratcl_ConfigApply --
 *    Stores a value that Oratcl_ConfigParse already accepted.
 */

static void
Oratcl_ConfigApply(OratclStms *StmPtr, const ConfigOpt *opt, Tcl_Obj *valueObj, int value)
{
    Tcl_Obj *newObj;

    switch (opt->kind) {
    case CFG_INT:
    case CFG_BOOL:
        *Oratcl_ConfigField(StmPtr, opt) = value;
        break;
    case CFG_NULLVALUE:
        newObj = Tcl_DuplicateObj(valueObj);
        Tcl_IncrRefCount(newObj);
        Tcl_DecrRefCount(StmPtr->nullvalue);
        StmPtr->nullvalue = newObj;
        break;
    }
}

/*
 *----------------------------------------------------------------------
 *
 * Oratcl_Config --
 *    Implements the oraconfig command:
 *    usage: oraconfig stm_handle|logon_handle ?optionName? ?value ?optionName value? ...?
 *
 *    results:
 *    no options:    list of alternating option names and values
 *    one option:    the current value of that option
 *    option/value:  sets the options; every value is validated before any
 *                   is applied, so a bad value leaves the handle unchanged
 *      TCL_OK -
 *      TCL_ERROR -
 *----------------------------------------------------------------------
 */

int
Oratcl_Config(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *stmHashPtr;
    Tcl_HashEntry *logHashPtr;
    OratclStms *StmPtr;
    int index;
    int value;
    int i;

    if ((objc < 2) || (((objc % 2) == 1) && (objc != 3))) {
        Tcl_WrongNumArgs(interp, 1, objv, "stm_handle optionName value ?optionName value? ...");
        return TCL_ERROR;
    }

    logHashPtr = Tcl_FindHashEntry(OratclStatePtr->logHash, Tcl_GetString(objv[1]));
    if (logHashPtr != NULL) {
        return Oratcl_ConfigTrace(interp, (OratclLogs *) Tcl_GetHashValue(logHashPtr), objc, objv);
    }

    stmHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash, Tcl_GetStringFromObj(objv[1], NULL));

    if (stmHashPtr == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": handle ", objv[1], " not open");
        return TCL_ERROR;
    }

    StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);

    if (objc == 2) {
        Tcl_Obj *infoObjv[2 * CONFIG_OPT_COUNT];
        int infoObjc = 0;

        for (i = 0; i < CONFIG_OPT_COUNT; i++) {
            infoObjv[infoObjc++] = Tcl_NewStringObj(configOpts[i].name, -1);
            infoObjv[infoObjc++] = Oratcl_ConfigGetValue(StmPtr, &configOpts[i]);
        }
        Tcl_SetObjResult(interp, Tcl_NewListObj(infoObjc, infoObjv));
        return TCL_OK;
    }

    if (objc == 3) {
        if (Tcl_GetIndexFromObjStruct(interp, objv[2], configOpts, sizeof(ConfigOpt), "optionName",
                                      TCL_EXACT, &index) != TCL_OK) {
            return TCL_ERROR;
        }
        Tcl_SetObjResult(interp, Oratcl_ConfigGetValue(StmPtr, &configOpts[index]));
        return TCL_OK;
    }

    /* validate every option first so a bad value leaves the statement untouched */
    for (i = 3; i < objc; i += 2) {
        if (Tcl_GetIndexFromObjStruct(interp, objv[i - 1], configOpts, sizeof(ConfigOpt),
                                      "optionName", TCL_EXACT, &index) != TCL_OK ||
            Oratcl_ConfigParse(interp, objv[0], &configOpts[index], objv[i], &value) != TCL_OK) {
            return TCL_ERROR;
        }
    }

    for (i = 3; i < objc; i += 2) {
        (void) Tcl_GetIndexFromObjStruct(interp, objv[i - 1], configOpts, sizeof(ConfigOpt),
                                         "optionName", TCL_EXACT, &index);
        (void) Oratcl_ConfigParse(interp, objv[0], &configOpts[index], objv[i], &value);
        Oratcl_ConfigApply(StmPtr, &configOpts[index], objv[i], value);
    }

    return TCL_OK;
}
