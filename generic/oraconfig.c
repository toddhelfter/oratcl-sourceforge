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
    CFG_INT,        /* integer in [min, max], stored in an int field of OratclStms */
    CFG_BOOL,       /* boolean, stored in an int field of OratclStms */
    CFG_NULLVALUE,  /* Tcl_Obj owned by the statement */
    CFG_SUPPRESSURL /* OCI client attribute, applied process-wide */
};

typedef struct {
    const char *name; /* must stay first: Tcl_GetIndexFromObjStruct reads it */
    int kind;
    int min;
    int max;
    size_t offset;          /* of the int field in OratclStms (CFG_INT, CFG_BOOL) */
    const char *deprecated; /* written to stderr when the option is set true */
} ConfigOpt;

/* the options in the order oraconfig lists them; the NULL name ends the table */
static const ConfigOpt configOpts[] = {
    {"longsize", CFG_INT, 0, MAX_LONG_SIZE, offsetof(OratclStms, longsize), NULL},
    {"bindsize", CFG_INT, 0, INT_MAX, offsetof(OratclStms, bindsize), NULL},
    {"nullvalue", CFG_NULLVALUE, 0, 0, 0, NULL},
    {"fetchrows", CFG_INT, 1, MAX_FETCH_ROWS, offsetof(OratclStms, fetchrows), NULL},
    {"lobpsize", CFG_INT, 0, MAX_LOBP_SIZE, offsetof(OratclStms, lobpsize), NULL},
    {"longpsize", CFG_INT, 0, MAX_LONGP_SIZE, offsetof(OratclStms, longpsize), NULL},
    {"utfmode", CFG_BOOL, 0, 0, offsetof(OratclStms, utfmode), NULL},
    {"numbsize", CFG_INT, 1, MAX_NUMB_SIZE, offsetof(OratclStms, numbsize), NULL},
    {"datesize", CFG_INT, 1, MAX_DATE_SIZE, offsetof(OratclStms, datesize), NULL},
    {"unicode", CFG_BOOL, 0, 0, offsetof(OratclStms, unicode),
     "oraconfig: unicode option is deprecated in Oratcl 5.0+. "
     "Use NLS_LANG=AL32UTF8 for UTF-8 support.\n"},
    {"suppresserrorurl", CFG_SUPPRESSURL, 0, 0, 0, NULL},
    {NULL, 0, 0, 0, 0, NULL}};

#define CONFIG_OPT_COUNT ((int) (sizeof(configOpts) / sizeof(configOpts[0])) - 1)

static int *
Oratcl_ConfigField(OratclStms *StmPtr, const ConfigOpt *opt)
{
    return (int *) ((char *) StmPtr + opt->offset);
}

/*
 * Oratcl_GetSuppressUrl --
 *    Reads OCI_ATTR_SUPPRESS_ERROR_URL from the logon's environment handle
 *    into *value. Returns 0 when the client does not know the attribute.
 */

static int
Oratcl_GetSuppressUrl(OratclLogs *LogPtr, int *value)
{
    ub4 flag = 0;
    sword rc;

    rc = OCI_AttrGet((dvoid *) LogPtr->envhp, (ub4) OCI_HTYPE_ENV, (dvoid *) &flag, (ub4 *) NULL,
                     (ub4) OCI_ATTR_SUPPRESS_ERROR_URL, (OCIError *) LogPtr->errhp);

    *value = (rc == OCI_SUCCESS && flag) ? 1 : 0;
    return rc == OCI_SUCCESS;
}

/*
 * Oratcl_ConfigGetValue --
 *    Returns a new Tcl_Obj holding the current value of one option.
 */

static Tcl_Obj *
Oratcl_ConfigGetValue(OratclStms *StmPtr, OratclLogs *LogPtr, const ConfigOpt *opt)
{
    int flag;

    switch (opt->kind) {
    case CFG_INT:
        return Tcl_NewIntObj(*Oratcl_ConfigField(StmPtr, opt));
    case CFG_BOOL:
        return Tcl_NewBooleanObj(*Oratcl_ConfigField(StmPtr, opt));
    case CFG_NULLVALUE:
        return Tcl_DuplicateObj(StmPtr->nullvalue);
    case CFG_SUPPRESSURL:
        (void) Oratcl_GetSuppressUrl(LogPtr, &flag);
        return Tcl_NewBooleanObj(flag);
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
Oratcl_ConfigParse(Tcl_Interp *interp, Tcl_Obj *cmdObj, OratclLogs *LogPtr, const ConfigOpt *opt,
                   Tcl_Obj *valueObj, int *valuePtr)
{
    int current;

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
    } else if (opt->kind == CFG_BOOL || opt->kind == CFG_SUPPRESSURL) {
        if (Tcl_GetBooleanFromObj(NULL, valueObj, valuePtr) != TCL_OK) {
            Tcl_SetObjResult(
                interp, Tcl_ObjPrintf("%s: option %s: expected boolean value but got \"%s\"",
                                      Tcl_GetString(cmdObj), opt->name, Tcl_GetString(valueObj)));
            return TCL_ERROR;
        }
        /* clients without the attribute never add the URL, so turning it off is a no-op */
        if (opt->kind == CFG_SUPPRESSURL && *valuePtr && !Oratcl_GetSuppressUrl(LogPtr, &current)) {
            Tcl_SetObjResult(interp,
                             Tcl_ObjPrintf("%s: option %s is not supported by this Oracle client",
                                           Tcl_GetString(cmdObj), opt->name));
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
Oratcl_ConfigApply(OratclStms *StmPtr, OratclLogs *LogPtr, const ConfigOpt *opt, Tcl_Obj *valueObj,
                   int value)
{
    Tcl_Obj *newObj;
    ub4 urlflag;

    switch (opt->kind) {
    case CFG_INT:
    case CFG_BOOL:
        if (opt->deprecated && value) {
            fprintf(stderr, "%s", opt->deprecated);
        }
        *Oratcl_ConfigField(StmPtr, opt) = value;
        break;
    case CFG_NULLVALUE:
        newObj = Tcl_DuplicateObj(valueObj);
        Tcl_IncrRefCount(newObj);
        Tcl_DecrRefCount(StmPtr->nullvalue);
        StmPtr->nullvalue = newObj;
        break;
    case CFG_SUPPRESSURL:
        /* the OCI client applies this attribute process-wide, not per environment handle */
        urlflag = (ub4) (value ? 1 : 0);
        (void) OCI_AttrSet((dvoid *) LogPtr->envhp, (ub4) OCI_HTYPE_ENV, (dvoid *) &urlflag,
                           (ub4) 0, (ub4) OCI_ATTR_SUPPRESS_ERROR_URL, (OCIError *) LogPtr->errhp);
        break;
    }
}

/*
 *----------------------------------------------------------------------
 *
 * Oratcl_Config --
 *    Implements the oraconfig command:
 *    usage: oraconfig stm_handle ?optionName? ?value ?optionName value? ...?
 *
 *    results:
 *    no options:    list of alternating option names and values
 *    one option:    the current value of that option
 *    option/value:  sets the options; every value is validated before any
 *                   is applied, so a bad value leaves the statement unchanged
 *      TCL_OK -
 *      TCL_ERROR -
 *----------------------------------------------------------------------
 */

int
Oratcl_Config(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *stmHashPtr;
    OratclStms *StmPtr;
    OratclLogs *LogPtr;
    int index;
    int value;
    int i;

    if ((objc < 2) || (((objc % 2) == 1) && (objc != 3))) {
        Tcl_WrongNumArgs(interp, 1, objv, "stm_handle optionName value ?optionName value? ...");
        return TCL_ERROR;
    }

    stmHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash, Tcl_GetStringFromObj(objv[1], NULL));

    if (stmHashPtr == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": handle ", objv[1], " not open");
        return TCL_ERROR;
    }

    StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);
    LogPtr = (OratclLogs *) Tcl_GetHashValue(StmPtr->logHashPtr);

    if (objc == 2) {
        Tcl_Obj *infoObjv[2 * CONFIG_OPT_COUNT];
        int infoObjc = 0;

        for (i = 0; i < CONFIG_OPT_COUNT; i++) {
            infoObjv[infoObjc++] = Tcl_NewStringObj(configOpts[i].name, -1);
            infoObjv[infoObjc++] = Oratcl_ConfigGetValue(StmPtr, LogPtr, &configOpts[i]);
        }
        Tcl_SetObjResult(interp, Tcl_NewListObj(infoObjc, infoObjv));
        return TCL_OK;
    }

    if (objc == 3) {
        if (Tcl_GetIndexFromObjStruct(interp, objv[2], configOpts, sizeof(ConfigOpt), "optionName",
                                      TCL_EXACT, &index) != TCL_OK) {
            return TCL_ERROR;
        }
        Tcl_SetObjResult(interp, Oratcl_ConfigGetValue(StmPtr, LogPtr, &configOpts[index]));
        return TCL_OK;
    }

    /* validate every option first so a bad value leaves the statement untouched */
    for (i = 3; i < objc; i += 2) {
        if (Tcl_GetIndexFromObjStruct(interp, objv[i - 1], configOpts, sizeof(ConfigOpt),
                                      "optionName", TCL_EXACT, &index) != TCL_OK ||
            Oratcl_ConfigParse(interp, objv[0], LogPtr, &configOpts[index], objv[i], &value) !=
                TCL_OK) {
            return TCL_ERROR;
        }
    }

    for (i = 3; i < objc; i += 2) {
        (void) Tcl_GetIndexFromObjStruct(interp, objv[i - 1], configOpts, sizeof(ConfigOpt),
                                         "optionName", TCL_EXACT, &index);
        (void) Oratcl_ConfigParse(interp, objv[0], LogPtr, &configOpts[index], objv[i], &value);
        Oratcl_ConfigApply(StmPtr, LogPtr, &configOpts[index], objv[i], value);
    }

    return TCL_OK;
}
