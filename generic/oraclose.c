/*
 * oraclose.c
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

/*
 * Oratcl_ForgetRefCursor --
 *    A statement that has the handle stmHashPtr bound as a REF CURSOR keeps a
 *    pointer to that handle's hash entry. Clear it before the handle is freed
 *    so oraexec can refuse to run such a statement instead of using freed memory.
 */

static void
Oratcl_ForgetRefCursor(OratclState *OratclStatePtr, const Tcl_HashEntry *stmHashPtr)
{
    Tcl_HashSearch search;
    Tcl_HashEntry *entryPtr;
    OratclStms *otherPtr;
    OratclCols *col;

    for (entryPtr = Tcl_FirstHashEntry(OratclStatePtr->stmHash, &search); entryPtr != NULL;
         entryPtr = Tcl_NextHashEntry(&search)) {
        otherPtr = (OratclStms *) Tcl_GetHashValue(entryPtr);
        for (col = otherPtr->bind_list; col != NULL; col = col->next) {
            if (col->bindPtr == stmHashPtr) {
                col->bindPtr = NULL;
            }
        }
    }
}

/*
 *----------------------------------------------------------------------
 * Oratcl_Close --
 *    Implements the oraclose command:
 *    usage: oraclose stm_handle
 *
 *    results:
 *    null string
 *      TCL_OK - statement handle closed successfully
 *      TCL_ERROR - wrong # args, or stm_handle not opened
 *----------------------------------------------------------------------
 */

int
Oratcl_Close(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *const objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    Tcl_HashEntry *stmHashPtr;
    OratclStms *StmPtr;
    int tcl_return = TCL_OK;

    if (objc < 2) {
        Tcl_WrongNumArgs(interp, 1, objv, "stm_handle");
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    stmHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash, Tcl_GetStringFromObj(objv[1], NULL));

    if (stmHashPtr == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": handle ", objv[1], " not open");
        tcl_return = TCL_ERROR;
        goto common_exit;
    }

    StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);

    Oratcl_ForgetRefCursor(OratclStatePtr, stmHashPtr);
    Oratcl_StmFree(StmPtr);
    StmPtr = NULL;
    Tcl_DeleteHashEntry(stmHashPtr);

    Tcl_SetObjResult(interp, Tcl_NewIntObj(0));

common_exit:

    return tcl_return;
}
