/*
 * orainfo.c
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

/* an NLS item that orainfo nlsgetinfo can return */
typedef struct {
    const char *name;
    ub2 code;
    int numeric; /* fetched with OCINlsNumericInfoGet instead of OCINlsGetInfo */
} OratclNlsItem;

#define NLS_TEXT(x)                                                                                \
    {                                                                                              \
        "NLS_" #x, OCI_NLS_##x, 0                                                                  \
    }
#define NLS_NUMERIC(x)                                                                             \
    {                                                                                              \
        "NLS_" #x, OCI_NLS_##x, 1                                                                  \
    }

static const OratclNlsItem nlsItems[] = {NLS_TEXT(DAYNAME1),
                                         NLS_TEXT(DAYNAME2),
                                         NLS_TEXT(DAYNAME3),
                                         NLS_TEXT(DAYNAME4),
                                         NLS_TEXT(DAYNAME5),
                                         NLS_TEXT(DAYNAME6),
                                         NLS_TEXT(DAYNAME7),
                                         NLS_TEXT(ABDAYNAME1),
                                         NLS_TEXT(ABDAYNAME2),
                                         NLS_TEXT(ABDAYNAME3),
                                         NLS_TEXT(ABDAYNAME4),
                                         NLS_TEXT(ABDAYNAME5),
                                         NLS_TEXT(ABDAYNAME6),
                                         NLS_TEXT(ABDAYNAME7),
                                         NLS_TEXT(MONTHNAME1),
                                         NLS_TEXT(MONTHNAME2),
                                         NLS_TEXT(MONTHNAME3),
                                         NLS_TEXT(MONTHNAME4),
                                         NLS_TEXT(MONTHNAME5),
                                         NLS_TEXT(MONTHNAME6),
                                         NLS_TEXT(MONTHNAME7),
                                         NLS_TEXT(MONTHNAME8),
                                         NLS_TEXT(MONTHNAME9),
                                         NLS_TEXT(MONTHNAME10),
                                         NLS_TEXT(MONTHNAME11),
                                         NLS_TEXT(MONTHNAME12),
                                         NLS_TEXT(ABMONTHNAME1),
                                         NLS_TEXT(ABMONTHNAME2),
                                         NLS_TEXT(ABMONTHNAME3),
                                         NLS_TEXT(ABMONTHNAME4),
                                         NLS_TEXT(ABMONTHNAME5),
                                         NLS_TEXT(ABMONTHNAME6),
                                         NLS_TEXT(ABMONTHNAME7),
                                         NLS_TEXT(ABMONTHNAME8),
                                         NLS_TEXT(ABMONTHNAME9),
                                         NLS_TEXT(ABMONTHNAME10),
                                         NLS_TEXT(ABMONTHNAME11),
                                         NLS_TEXT(ABMONTHNAME12),
                                         NLS_TEXT(YES),
                                         NLS_TEXT(NO),
                                         NLS_TEXT(AM),
                                         NLS_TEXT(PM),
                                         NLS_TEXT(AD),
                                         NLS_TEXT(BC),
                                         NLS_TEXT(DECIMAL),
                                         NLS_TEXT(GROUP),
                                         NLS_TEXT(DEBIT),
                                         NLS_TEXT(CREDIT),
                                         NLS_TEXT(DATEFORMAT),
                                         NLS_TEXT(INT_CURRENCY),
                                         NLS_TEXT(DUAL_CURRENCY),
                                         NLS_TEXT(LOC_CURRENCY),
                                         NLS_TEXT(LANGUAGE),
                                         NLS_TEXT(ABLANGUAGE),
                                         NLS_TEXT(TERRITORY),
                                         NLS_TEXT(CHARACTER_SET),
                                         NLS_TEXT(LINGUISTIC_NAME),
                                         NLS_TEXT(CALENDAR),
                                         NLS_TEXT(ABTERRITORY),
                                         NLS_TEXT(DDATEFORMAT),
                                         NLS_TEXT(DTIMEFORMAT),
                                         NLS_TEXT(SFDATEFORMAT),
                                         NLS_TEXT(SFTIMEFORMAT),
                                         NLS_TEXT(NUMGROUPING),
                                         NLS_TEXT(LISTSEP),
                                         NLS_TEXT(MONDECIMAL),
                                         NLS_TEXT(MONGROUP),
                                         NLS_TEXT(MONGROUPING),
                                         NLS_TEXT(INT_CURRENCYSEP),
                                         NLS_NUMERIC(CHARSET_MAXBYTESZ),
                                         NLS_NUMERIC(CHARSET_FIXEDWIDTH),
                                         {NULL, 0, 0}};

/* Look up an lda_handle argument; sets the interpreter result if it is not valid. */
static OratclLogs *
Oratcl_InfoLogon(Tcl_Interp *interp, const OratclState *OratclStatePtr, Tcl_Obj *cmdObj,
                 Tcl_Obj *handleObj)
{
    Tcl_HashEntry *logHashPtr =
        Tcl_FindHashEntry(OratclStatePtr->logHash, Tcl_GetString(handleObj));

    if (logHashPtr == NULL) {
        Oratcl_ErrorMsg(interp, cmdObj, ": lda_handle ", handleObj, " not valid");
        return NULL;
    }
    return (OratclLogs *) Tcl_GetHashValue(logHashPtr);
}

/* Record a failed OCI call in the logon handle and leave its message as the result. */
static int
Oratcl_InfoFail(Tcl_Interp *interp, OratclLogs *LogPtr, sword rc)
{
    Tcl_DStringSetLength(&LogPtr->ora_err, 0);
    Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &LogPtr->ora_rc, &LogPtr->ora_err);
    return TCL_ERROR;
}

static int
Oratcl_InfoStatus(Tcl_Interp *interp, Tcl_Obj *cmdObj, OratclLogs *LogPtr)
{
    ub4 serverStatus = 0;
    sword rc;

    ORATCL_OCI_WAIT(LogPtr, rc,
                    OCI_AttrGet(LogPtr->srvhp, OCI_HTYPE_SERVER, (dvoid *) &serverStatus, (ub4 *) 0,
                                OCI_ATTR_SERVER_STATUS, LogPtr->errhp));
    if (rc != OCI_SUCCESS) {
        return Oratcl_InfoFail(interp, LogPtr, rc);
    }

    if (serverStatus != OCI_SERVER_NORMAL && serverStatus != OCI_SERVER_NOT_CONNECTED) {
        Oratcl_ErrorMsg(interp, cmdObj, ": server status request failed", (Tcl_Obj *) NULL,
                        (char *) NULL);
        return TCL_ERROR;
    }

    Tcl_SetObjResult(interp, Tcl_NewIntObj((int) serverStatus));
    return TCL_OK;
}

static int
Oratcl_InfoServer(Tcl_Interp *interp, OratclLogs *LogPtr)
{
    text svr[ORA_MSG_SIZE];
    sword rc;

    ORATCL_OCI_WAIT(
        LogPtr, rc,
        OCI_ServerVersion(LogPtr->svchp, LogPtr->errhp, svr, ORA_MSG_SIZE, OCI_HTYPE_SVCCTX));
    if (rc != OCI_SUCCESS) {
        return Oratcl_InfoFail(interp, LogPtr, rc);
    }

    Tcl_SetObjResult(interp, Tcl_NewStringObj((char *) svr, -1));
    return TCL_OK;
}

static int
Oratcl_InfoRelease(Tcl_Interp *interp, OratclLogs *LogPtr)
{
    OraText rlsbuff[512];
    text error[ORA_MSG_SIZE];
    ub4 rlsnumb = 0;
    sb4 errorCode;
    sword rc;
    int pending;

    /* OCIServerRelease2 (client 18c and later) reports 23.26.3.0.0 where OCIServerRelease
     * says 23.0.0.0.0 */
    if (LogPtr->async) {
        LogPtr->pending_op = ORATCL_PENDING_INTERNAL;
        LogPtr->async_active = 1;
    }
    do {
        if (OCI_ServerRelease2 != NULL) {
            rc = OCI_ServerRelease2(LogPtr->svchp, LogPtr->errhp, rlsbuff, (ub4) sizeof(rlsbuff),
                                    OCI_HTYPE_SVCCTX, &rlsnumb, OCI_DEFAULT);
        } else {
            rc = OCI_ServerRelease(LogPtr->svchp, LogPtr->errhp, rlsbuff, (ub4) sizeof(rlsbuff),
                                   OCI_HTYPE_SVCCTX, &rlsnumb);
        }
        pending = LogPtr->async && rc == OCI_STILL_EXECUTING;
        if (LogPtr->async && rc == OCI_ERROR) {
            /* Some clients report the pending release as OCI_ERROR/ORA-03123. */
            errorCode = 0;
            if (OCI_ErrorGet(LogPtr->errhp, 1, NULL, &errorCode, error, sizeof(error),
                             OCI_HTYPE_ERROR) == OCI_SUCCESS &&
                errorCode == 3123) {
                pending = 1;
            }
        }
        if (pending) {
            Tcl_Sleep(1);
        }
    } while (pending);
    if (LogPtr->async) {
        LogPtr->async_active = 0;
        LogPtr->pending_op = ORATCL_PENDING_NONE;
    }

    if (rc != OCI_SUCCESS) {
        return Oratcl_InfoFail(interp, LogPtr, rc);
    }

    Tcl_SetObjResult(interp, Tcl_ObjPrintf("%d.%d.%d.%d.%d", (int) OCI_SERVER_RELEASE_REL(rlsnumb),
                                           (int) OCI_SERVER_RELEASE_REL_UPD(rlsnumb),
                                           (int) OCI_SERVER_RELEASE_REL_UPD_REV(rlsnumb),
                                           (int) OCI_SERVER_RELEASE_REL_UPD_INC(rlsnumb),
                                           (int) OCI_SERVER_RELEASE_EXT(rlsnumb)));
    return TCL_OK;
}

static int
Oratcl_InfoClient(Tcl_Interp *interp, Tcl_Obj *cmdObj)
{
    sword major_version = 0;
    sword minor_version = 0;
    sword update_num = 0;
    sword patch_num = 0;
    sword port_update_num = 0;

    if (OCI_ClientVersion == NULL) {
        Oratcl_ErrorMsg(interp, cmdObj, ": the Oracle client does not provide OCIClientVersion",
                        (Tcl_Obj *) NULL, (char *) NULL);
        return TCL_ERROR;
    }

    OCI_ClientVersion(&major_version, &minor_version, &update_num, &patch_num, &port_update_num);
    Tcl_SetObjResult(interp,
                     Tcl_ObjPrintf("%d.%d.%d.%d.%d", (int) major_version, (int) minor_version,
                                   (int) update_num, (int) patch_num, (int) port_update_num));
    return TCL_OK;
}

static int
Oratcl_InfoNls(Tcl_Interp *interp, Tcl_Obj *cmdObj, OratclLogs *LogPtr, Tcl_Obj *itemObj)
{
    const OratclNlsItem *item;
    int nlsIndex = 0;
    sword rc;

    if (Tcl_GetIndexFromObjStruct(interp, itemObj, nlsItems, sizeof(nlsItems[0]), "nlsdata", 0,
                                  &nlsIndex) != TCL_OK) {
        return TCL_ERROR;
    }
    item = &nlsItems[nlsIndex];

    if (item->numeric) {
        sb4 nlsnumb = 0;

        if (OCI_NlsNumericInfoGet == NULL) {
            Oratcl_ErrorMsg(interp, cmdObj,
                            ": the Oracle client does not provide OCINlsNumericInfoGet",
                            (Tcl_Obj *) NULL, (char *) NULL);
            return TCL_ERROR;
        }
        ORATCL_OCI_WAIT(LogPtr, rc,
                        OCI_NlsNumericInfoGet((dvoid *) LogPtr->envhp, (OCIError *) LogPtr->errhp,
                                              &nlsnumb, item->code));
        if (rc != OCI_SUCCESS) {
            return Oratcl_InfoFail(interp, LogPtr, rc);
        }
        Tcl_SetObjResult(interp, Tcl_NewWideIntObj((Tcl_WideInt) nlsnumb));
    } else {
        OraText nlsbuff[OCI_NLS_MAXBUFSZ] = "";

        if (OCI_NlsGetInfo == NULL) {
            Oratcl_ErrorMsg(interp, cmdObj, ": the Oracle client does not provide OCINlsGetInfo",
                            (Tcl_Obj *) NULL, (char *) NULL);
            return TCL_ERROR;
        }
        ORATCL_OCI_WAIT(LogPtr, rc,
                        OCI_NlsGetInfo((dvoid *) LogPtr->envhp, (OCIError *) LogPtr->errhp, nlsbuff,
                                       (size_t) OCI_NLS_MAXBUFSZ, item->code));
        if (rc != OCI_SUCCESS) {
            return Oratcl_InfoFail(interp, LogPtr, rc);
        }
        Tcl_SetObjResult(interp, Tcl_NewStringObj((char *) nlsbuff, -1));
    }

    return TCL_OK;
}

/*
 *----------------------------------------------------------------------
 *
 * Oratcl_Info --
 *    Implements the orainfo command:
 *    usage: orainfo option ?args?
 *
 *    results:
 *    server information
 *      TCL_OK -
 *      TCL_ERROR -
 *----------------------------------------------------------------------
 */

int
Oratcl_Info(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    OratclLogs *LogPtr;

    /* note that 'loginhandle' is a typo.  This will be deprecated in the next version */

    static const char *const options[] = {"server",      "client",     "status",
                                          "version",     "release",    "logonhandle",
                                          "loginhandle", "nlsgetinfo", NULL};

    enum optindex {
        OPT_SERVER,
        OPT_CLIENT,
        OPT_STATUS,
        OPT_VERSION,
        OPT_RELEASE,
        OPT_LOGONHANDLE,
        OPT_LOGINHANDLE,
        OPT_NLSGETINFO
    };

    int index = 0;

    if (objc < 2) {
        Tcl_WrongNumArgs(interp, 1, objv, "option ?args?");
        return TCL_ERROR;
    }

    if (Tcl_GetIndexFromObj(interp, objv[1], options, "option", 0, &index) != TCL_OK) {
        return TCL_ERROR;
    }

    switch (index) {
    case OPT_VERSION:
    case OPT_CLIENT:
        if (objc != 2) {
            Tcl_WrongNumArgs(interp, 2, objv, NULL);
            return TCL_ERROR;
        }
        if (index == OPT_VERSION) {
            Tcl_SetObjResult(interp, Tcl_NewStringObj(PACKAGE_VERSION, -1));
            return TCL_OK;
        }
        return Oratcl_InfoClient(interp, objv[0]);

    case OPT_LOGONHANDLE:
    case OPT_LOGINHANDLE: {
        Tcl_HashEntry *stmHashPtr;
        const OratclStms *StmPtr;

        if (objc != 3) {
            Tcl_WrongNumArgs(interp, 2, objv, "stm_handle");
            return TCL_ERROR;
        }
        stmHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash, Tcl_GetString(objv[2]));
        if (stmHashPtr == NULL) {
            Oratcl_ErrorMsg(interp, objv[0], ": stm_handle ", objv[2], " not open");
            return TCL_ERROR;
        }
        StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);
        Tcl_SetObjResult(
            interp,
            Tcl_NewStringObj(Tcl_GetHashKey(OratclStatePtr->logHash, StmPtr->logHashPtr), -1));
        return TCL_OK;
    }

    case OPT_NLSGETINFO:
        if (objc != 4) {
            Tcl_WrongNumArgs(interp, 2, objv, "lda_handle nls_parameter");
            return TCL_ERROR;
        }
        break;

    default:
        if (objc != 3) {
            Tcl_WrongNumArgs(interp, 2, objv, "lda_handle");
            return TCL_ERROR;
        }
        break;
    }

    LogPtr = Oratcl_InfoLogon(interp, OratclStatePtr, objv[0], objv[2]);
    if (LogPtr == NULL) {
        return TCL_ERROR;
    }

    switch (index) {
    case OPT_STATUS:
        return Oratcl_InfoStatus(interp, objv[0], LogPtr);
    case OPT_SERVER:
        return Oratcl_InfoServer(interp, LogPtr);
    case OPT_RELEASE:
        return Oratcl_InfoRelease(interp, LogPtr);
    default:
        return Oratcl_InfoNls(interp, objv[0], LogPtr, objv[3]);
    }
}

/*
 *----------------------------------------------------------------------
 * Oratcl_Lda_List --
 *    Implements the oraldalist command:
 *    usage: oraldalist
 *
 *    results:
 *    list of the open lda handles
 *      TCL_OK - list is built
 *      TCL_ERROR - wrong # args
 *----------------------------------------------------------------------
 */

int
Oratcl_Lda_List(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *logHashPtr;
    Tcl_HashSearch search;
    Tcl_Obj *list;

    if (objc != 1) {
        Tcl_WrongNumArgs(interp, 1, objv, NULL);
        return TCL_ERROR;
    }

    list = Tcl_NewListObj(0, NULL);
    for (logHashPtr = Tcl_FirstHashEntry(OratclStatePtr->logHash, &search); logHashPtr != NULL;
         logHashPtr = Tcl_NextHashEntry(&search)) {
        Tcl_ListObjAppendElement(
            NULL, list, Tcl_NewStringObj(Tcl_GetHashKey(OratclStatePtr->logHash, logHashPtr), -1));
    }

    Tcl_SetObjResult(interp, list);
    return TCL_OK;
}

/*
 *----------------------------------------------------------------------
 * Oratcl_Stm_List --
 *    Implements the orastmlist command:
 *    usage: orastmlist lda_handle
 *
 *    results:
 *    list of the open statement handles of the lda handle
 *      TCL_OK - list is built
 *      TCL_ERROR - wrong # args, or lda_handle not valid
 *----------------------------------------------------------------------
 */

int
Oratcl_Stm_List(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    const OratclLogs *LogPtr;
    Tcl_HashEntry *stmHashPtr;
    Tcl_HashSearch search;
    Tcl_Obj *list;

    if (objc != 2) {
        Tcl_WrongNumArgs(interp, 1, objv, "lda_handle");
        return TCL_ERROR;
    }

    LogPtr = Oratcl_InfoLogon(interp, OratclStatePtr, objv[0], objv[1]);
    if (LogPtr == NULL) {
        return TCL_ERROR;
    }

    list = Tcl_NewListObj(0, NULL);
    for (stmHashPtr = Tcl_FirstHashEntry(OratclStatePtr->stmHash, &search); stmHashPtr != NULL;
         stmHashPtr = Tcl_NextHashEntry(&search)) {
        const OratclStms *StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);

        if (StmPtr->logid == LogPtr->logid) {
            Tcl_ListObjAppendElement(
                NULL, list,
                Tcl_NewStringObj(Tcl_GetHashKey(OratclStatePtr->stmHash, stmHashPtr), -1));
        }
    }

    Tcl_SetObjResult(interp, list);
    return TCL_OK;
}
