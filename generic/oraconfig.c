/*
 * oraconfig.c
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
 * Option names, in the order oraconfig lists them. The enum values index
 * this table, so the two must stay in the same order.
 */
static const char *options[] = {"longsize",
				"bindsize",
				"nullvalue",
				"fetchrows",
				"lobpsize",
				"longpsize",
				"utfmode",
				"numbsize",
				"datesize",
				"unicode",
				"suppresserrorurl",
				NULL};

enum optindex {OPT_LONG,
	       OPT_BIND,
	       OPT_NULL,
	       OPT_CACHE,
	       OPT_LOBP,
	       OPT_LONGP,
	       OPT_UTFMODE,
	       OPT_NUMB,
	       OPT_DATE,
	       OPT_UNICODE,
	       OPT_SUPPRESSURL,
	       OPT_COUNT};

/*
 * Oratcl_GetSuppressUrl --
 *    Reads OCI_ATTR_SUPPRESS_ERROR_URL from the logon's environment handle.
 *    Returns 0 when the client does not know the attribute.
 */

static int
Oratcl_GetSuppressUrl(OratclLogs *LogPtr)
{
	ub4	flag = 0;
	sword	rc;

	rc = OCI_AttrGet((dvoid *) LogPtr->envhp,
			 (ub4) OCI_HTYPE_ENV,
			 (dvoid *) &flag,
			 (ub4 *) NULL,
			 (ub4) OCI_ATTR_SUPPRESS_ERROR_URL,
			 (OCIError *) LogPtr->errhp);

	return (rc == OCI_SUCCESS && flag) ? 1 : 0;
}

/*
 * Oratcl_ConfigGetValue --
 *    Returns a new Tcl_Obj holding the current value of one option. Used by
 *    both the list-everything and the single-option forms of oraconfig.
 */

static Tcl_Obj *
Oratcl_ConfigGetValue(OratclStms *StmPtr, OratclLogs *LogPtr, int option)
{
	switch (option) {
	case OPT_LONG:
		return Tcl_NewIntObj(StmPtr->longsize);
	case OPT_BIND:
		return Tcl_NewIntObj(StmPtr->bindsize);
	case OPT_NULL:
		return Tcl_DuplicateObj(StmPtr->nullvalue);
	case OPT_CACHE:
		return Tcl_NewIntObj(StmPtr->fetchrows);
	case OPT_LOBP:
		return Tcl_NewIntObj(StmPtr->lobpsize);
	case OPT_LONGP:
		return Tcl_NewIntObj(StmPtr->longpsize);
	case OPT_UTFMODE:
		return Tcl_NewBooleanObj(StmPtr->utfmode);
	case OPT_NUMB:
		return Tcl_NewIntObj(StmPtr->numbsize);
	case OPT_DATE:
		return Tcl_NewIntObj(StmPtr->datesize);
	case OPT_UNICODE:
		return Tcl_NewBooleanObj(StmPtr->unicode);
	case OPT_SUPPRESSURL:
		return Tcl_NewBooleanObj(Oratcl_GetSuppressUrl(LogPtr));
	}
	return Tcl_NewObj();
}

/*
 *----------------------------------------------------------------------
 *
 * Oratcl_Config --
 *    Implements the oraconfig command:
 *    usage: oraconfig stm_handle field value
 *
 *    results:
 *	table information
 *      TCL_OK -
 *      TCL_ERROR -
 *----------------------------------------------------------------------
 */

int
Oratcl_Config(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
	OratclState	*OratclStatePtr = (OratclState *) clientData;
	Tcl_HashEntry	*stmHashPtr;
	OratclStms	*StmPtr;

	int		option;
	int		value;
	OratclLogs	*LogPtr;
	ub4		urlflag;
	int		i;
	int		tcl_rc;
	sword		rc;
	Tcl_Obj		**infoObjv;
	int		infoObjc;

	int		tcl_return = TCL_OK;

	if ((objc < 2) || (((objc % 2) == 1) && (objc != 3))) {
		Tcl_WrongNumArgs(interp,
				 1,
				 objv,
				 "stm_handle optionName value ?optionName value? ...");
		tcl_return = TCL_ERROR;
		goto common_exit;
	}

	stmHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash,
				       Tcl_GetStringFromObj(objv[1], NULL));

	if (stmHashPtr == NULL) {
		Oratcl_ErrorMsg(interp,
				objv[0],
				": handle ",
				objv[1],
				" not open");
		tcl_return = TCL_ERROR;
		goto common_exit;
	}

	StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);
	LogPtr = (OratclLogs *) Tcl_GetHashValue(StmPtr->logHashPtr);

	if (objc == 2) {
		/* return list of alternating option names and values */
		infoObjv = (Tcl_Obj **) ckalloc (2 * OPT_COUNT * sizeof(*infoObjv));
		infoObjc = 0;
		for (i = 0; i < OPT_COUNT; i++) {
			infoObjv[infoObjc++] = Tcl_NewStringObj(options[i], -1);
			infoObjv[infoObjc++] = Oratcl_ConfigGetValue(StmPtr, LogPtr, i);
		}
		Tcl_SetObjResult(interp, Tcl_NewListObj(infoObjc, infoObjv));
		ckfree((char *) infoObjv);
		tcl_return = TCL_OK;
		goto common_exit;
	}

	if (objc == 3) {
		/* return current value of given option */
		if (Tcl_GetIndexFromObj(interp,
					objv[2],
					(const char **)options,
					"optionName",
					0,
					&option)) {
			tcl_return = TCL_ERROR;
			goto common_exit;
		}

		Tcl_SetObjResult(interp,
				 Oratcl_ConfigGetValue(StmPtr, LogPtr, option));
		tcl_return = TCL_OK;
		goto common_exit;
	}

	for (i = 3; i < objc; i += 2) {
		if (Tcl_GetIndexFromObj(interp,
					objv[i-1],
					(const char **)options,
					"optionName",
					0,
					&option)) {
			tcl_return = TCL_ERROR;
			goto common_exit;
		}

		if (option == OPT_LONG) {
			tcl_rc = Tcl_GetIntFromObj(interp, objv[i], &value);
			/* test for valid integer */
			if (tcl_rc != TCL_OK || value < 0 || value > MAX_LONG_SIZE) {
				Oratcl_ErrorMsg(interp,
						objv[0],
						": invalid value",
						(Tcl_Obj *) NULL,
						(char *) NULL);
				tcl_return = TCL_ERROR;
				goto common_exit;
			}
			StmPtr->longsize = value;
		}
		if (option == OPT_BIND) {
			tcl_rc = Tcl_GetIntFromObj(interp, objv[i], &value);
			/* test for valid integer */
			if (tcl_rc != TCL_OK || value < 0) {
#if 0
			if (tcl_rc != TCL_OK || value < 0 || value > MAX_BIND_SIZE)
#endif
				Oratcl_ErrorMsg(interp,
						objv[0],
						": invalid value",
						(Tcl_Obj *) NULL,
						(char *) NULL);
				tcl_return = TCL_ERROR;
				goto common_exit;
			}
			StmPtr->bindsize = value;
		}
		if (option == OPT_NULL) {
			StmPtr->nullvalue = Tcl_DuplicateObj(objv[i]);
		}
		if (option == OPT_CACHE) {
			tcl_rc = Tcl_GetIntFromObj(interp, objv[i], &value);
			/* test for valid integer */
			if (tcl_rc != TCL_OK || value < 1 || value > MAX_FETCH_ROWS) {
				Oratcl_ErrorMsg(interp,
						objv[0],
						": invalid value",
						(Tcl_Obj *) NULL,
						(char *) NULL);
				tcl_return = TCL_ERROR;
				goto common_exit;
			}
			StmPtr->fetchrows = value;
		}
		if (option == OPT_LOBP) {
			tcl_rc = Tcl_GetIntFromObj(interp, objv[i], &value);
			/* test for valid integer */
			if (tcl_rc != TCL_OK || value < 0 || value > MAX_LOBP_SIZE) {
				Oratcl_ErrorMsg(interp,
						objv[0],
						": invalid value",
						(Tcl_Obj *) NULL,
						(char *) NULL);
				tcl_return = TCL_ERROR;
				goto common_exit;
			}
			StmPtr->lobpsize = value;
		}
		if (option == OPT_LONGP) {
			tcl_rc = Tcl_GetIntFromObj(interp, objv[i], &value);
			/* test for valid integer */
			if (tcl_rc != TCL_OK || value < 0 || value > MAX_LONGP_SIZE) {
				Oratcl_ErrorMsg(interp,
						objv[0],
						": invalid value",
						(Tcl_Obj *) NULL,
						(char *) NULL);
				tcl_return = TCL_ERROR;
				goto common_exit;
			}
			StmPtr->longpsize = value;
		}
		if (option == OPT_UTFMODE) {
			tcl_rc = Tcl_GetBooleanFromObj(interp, objv[i], &value);
			/* test for valid integer */
			if (tcl_rc != TCL_OK) {
				Oratcl_ErrorMsg(interp,
						objv[0],
						": invalid value",
						(Tcl_Obj *) NULL,
						(char *) NULL);
				tcl_return = TCL_ERROR;
				goto common_exit;
			}
			StmPtr->utfmode = value;
		}
		if (option == OPT_NUMB) {
			tcl_rc = Tcl_GetIntFromObj(interp, objv[i], &value);
			/* test for valid integer */
			if (tcl_rc != TCL_OK || value < 1 || value > MAX_NUMB_SIZE) {
				Oratcl_ErrorMsg(interp,
						objv[0],
						": invalid value",
						(Tcl_Obj *) NULL,
						(char *) NULL);
				tcl_return = TCL_ERROR;
				goto common_exit;
			}
			StmPtr->numbsize = value;
		}
		if (option == OPT_DATE) {
			tcl_rc = Tcl_GetIntFromObj(interp, objv[i], &value);
			/* test for valid integer */
			if (tcl_rc != TCL_OK || value < 1 || value > MAX_DATE_SIZE) {
				Oratcl_ErrorMsg(interp,
						objv[0],
						": invalid value",
						(Tcl_Obj *) NULL,
						(char *) NULL);
				tcl_return = TCL_ERROR;
				goto common_exit;
			}
			StmPtr->datesize = value;
		}
		if (option == OPT_UNICODE) {
			tcl_rc = Tcl_GetBooleanFromObj(interp, objv[i], &value);
			/* test for valid integer */
			if (tcl_rc != TCL_OK) {
				Oratcl_ErrorMsg(interp,
						objv[0],
						": invalid value",
						(Tcl_Obj *) NULL,
						(char *) NULL);
				tcl_return = TCL_ERROR;
				goto common_exit;
			}
			if (value) {
				fprintf(stderr, "oraconfig: unicode option is deprecated in Oratcl 5.0+. "
					"Use NLS_LANG=AL32UTF8 for UTF-8 support.\n");
			}
			StmPtr->unicode = value;
		}
		if (option == OPT_SUPPRESSURL) {
			tcl_rc = Tcl_GetBooleanFromObj(interp, objv[i], &value);
			if (tcl_rc != TCL_OK) {
				Oratcl_ErrorMsg(interp,
						objv[0],
						": invalid value",
						(Tcl_Obj *) NULL,
						(char *) NULL);
				tcl_return = TCL_ERROR;
				goto common_exit;
			}
			/* the OCI client applies this attribute process-wide, not per environment handle */
			urlflag = (ub4) (value ? 1 : 0);
			rc = OCI_AttrSet((dvoid *) LogPtr->envhp,
					 (ub4) OCI_HTYPE_ENV,
					 (dvoid *) &urlflag,
					 (ub4) 0,
					 (ub4) OCI_ATTR_SUPPRESS_ERROR_URL,
					 (OCIError *) LogPtr->errhp);
			/* clients without the attribute never add the URL, so turning it off is a no-op */
			if (rc != OCI_SUCCESS && value) {
				Oratcl_ErrorMsg(interp,
						objv[0],
						": suppresserrorurl is not supported by this Oracle client",
						(Tcl_Obj *) NULL,
						(char *) NULL);
				tcl_return = TCL_ERROR;
				goto common_exit;
			}
		}
	}

common_exit:

	return tcl_return;
}
