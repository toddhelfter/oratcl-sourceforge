/*
 * oralong.c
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

int
Oralong_Init(Tcl_Interp *interp)
{
    size_t x;
    const char *rx;
    Tcl_Obj *tmp1_obj;

    struct tvars {
        const char *ns;
        const char *name;
        const char *value;
    };

    /* The Tcl source below is data and keeps its layout. */
    /* clang-format off */
	struct tvars tvars_list [] = {
		{
			"::oratcl::longidx",
			NULL,
			"0"
		},
		{
			"::oratcl::sql",
			"longraw_write",
			"update %s set %s = :lng where rowid = '%s'"
		},
		{
			"::oratcl::sql",
			"longraw_read",
			"select %s from %s where rowid = '%s'"
		},
		{
			"::oratcl::sql",
			"long_write",
			"update %s set %s = :lng where rowid = '%s'"
		},
		{
			"::oratcl::sql",
			"long_read",
			"select %s from %s where rowid = '%s'"
		},
		{
			"::oratcl::oralong",
			"oratcl_ok",
			"0"
		},
		{
			"::oratcl::oralong",
			"oratcl_error",
			"1"
		}
	};
    /* clang-format on */

    /* The Tcl source below is data and keeps its layout. */
    /* clang-format off */
	const char *script[] = {
	        "proc oralong {command handle args} { "
		"	global errorInfo; "
		"	foreach idx [list rowid table column datavariable] { "
		"		set ::oratcl::oralong($idx) {}; "
		"	}; "
		"	set tcl_res {}; "
		"	set cm(alloc)	[list ::oratcl::long_alloc $handle $args]; "
		"	set cm(free)	[list ::oratcl::long_free $handle]; "
		"	set cm(read)	[list ::oratcl::long_read $handle $args]; "
		"	set cm(write)   [list ::oratcl::long_write $handle $args]; "
		"	if {! [info exists cm($command)]} { "
		"		 set err_txt \"oralong: unknown command option '$command'\"; "
		"		 return -code error $err_txt ; "
		"	}; "
		"	set tcl_rc [catch {eval $cm($command)} tcl_res]; "
		"	if {$tcl_rc} { "
		"		return -code error \"$tcl_res\"; "
		"	}; "
		"	return $tcl_res; "
		"} ",

	        "proc ::oratcl::parse_long_args {args} { "
		"	set argv [lindex $args 0]; "
		"	set argc [llength $argv]; "
		"	for {set argx 0} {$argx < $argc} {incr argx} { "
		"		set option [lindex $argv $argx]; "
		"		if {[incr argx] >= $argc} { "
		"			set err_txt \"oralong: value parameter to $option is missing.\"; "
		"			return -code error $err_txt ; "
		"		}; "
		"		set value [lindex $argv $argx]; "
		"		set index [string range $option 1 end]; "
		"		if {[string index $option 0] ne \"-\" || $index ni [list rowid table column datavariable]} { "
		"			return -code error \"oralong: unknown option '$option'.\"; "
		"		}; "
		"		set ::oratcl::oralong($index) $value; "
		"	}; "
		"} ",

		"proc ::oratcl::long_alloc {handle args} { "
		"	global errorInfo; "
		"	variable longidx ; "
		"	variable longlst; "
		"	variable oralong; "
		"	set fn alloc; "
		"	set tcl_rc [catch {eval ::oratcl::parse_long_args $args} tcl_res]; "
		"	if {$tcl_rc} { "
		"		set info $errorInfo; "
		"		set err_txt \"oralong $fn: $info\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	if {[string is space $oralong(rowid)]} { "
		"		set err_txt \"oralong $fn: invalid rowid value.\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	if {[string is space $oralong(table)]} { "
		"		set err_txt \"oralong $fn: invalid table value.\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	if {[string is space $oralong(column)]} { "
		"		set err_txt \"oralong $fn: invalid column value.\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	if {![regexp {^[A-Za-z0-9+/]+$} $oralong(rowid)]} { "
		"		set err_txt \"oralong $fn: invalid rowid value.\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	if {![regexp {^(?:[A-Za-z][A-Za-z0-9_$#]*|\"[^\"]+\")(?:\\.(?:[A-Za-z][A-Za-z0-9_$#]*|\"[^\"]+\"))?$} $oralong(table)]} { "
		"		set err_txt \"oralong $fn: invalid table value, use a table name or an owner.table name.\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	set tcl_rc [catch {orainfo logonhandle $handle} tcl_res]; "
		"	if {$tcl_rc} { "
		"		set info $errorInfo; "
		"		set err_txt \"oralong $fn: [oramsg $handle error] $info\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	set loghandle $tcl_res; "
		"	set tcl_rc [catch {oradesc $loghandle $oralong(table)} tcl_res]; "
		"	if {$tcl_rc} { "
		"		set info $errorInfo; "
		"		set err_txt \"oralong $fn: [oramsg $handle error] $info\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	set autotype {}; "
		"	foreach row $tcl_res { "
		"		if {[string equal [lindex $row 0] [string toupper $oralong(column)]]} { "
		"			set autotype [lindex $row 2]; "
		"			::break; "
		"		}; "
		"	}; "
		"	if {[string is space $autotype]} { "
		"		set err_txt \"oralong $fn: error column '$oralong(column)' not found.\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	if {[string equal $autotype LONG]} { "
		"		set longtype long; "
		"	} elseif {[string equal $autotype {LONG RAW}]} { "
		"		set longtype longraw; "
		"	} else { "
		"		set err_txt \"oralong $fn: error unsuported long type '$autotype'.\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	set lng oralong.$longidx; "
		"	incr longidx; "
		"	set longlst($lng) [list $handle $oralong(table) $oralong(column) $oralong(rowid) $longtype]; "
		"	return $lng; "
		"} ",

	        "proc ::oratcl::long_free {handle} { "
		"	variable oralong; "
		"	variable longlst; "
		"	set fn free; "
		"	if {![info exists longlst($handle)]} { "
		"		set err_txt \"oralong $fn: handle $handle not open.\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	set tcl_rc [catch {unset longlst($handle)} tcl_res]; "
		"	if {$tcl_rc} { "
		"		set err_txt \"oralong $fn: $tcl_res\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	return -code ok $oralong(oratcl_ok); "
		"} ",

	       "proc ::oratcl::long_read {handle args} { "
		"	global errorInfo; "
		"	variable longlst; "
		"	variable oralong; "
		"	set fn read; "
		"	set tcl_rc [catch {eval ::oratcl::parse_long_args $args} tcl_res]; "
		"	if {$tcl_rc} { "
		"		set info $errorInfo; "
		"		set err_txt \"oralong $fn: $info\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	if {![info exists longlst($handle)]} { "
		"		set err_txt \"oralong $fn: handle $handle not open.\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	set stm [lindex $longlst($handle) 0]; "
		"	set table [lindex $longlst($handle) 1]; "
		"	set column [lindex $longlst($handle) 2]; "
		"	set rowid [lindex $longlst($handle) 3]; "
		"	set longtype [lindex $longlst($handle) 4]; "
		"	if {[string is space $oralong(datavariable)]} { "
		"		set err_txt \"oralong $fn: -datavariable is required.\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	upvar 2 $oralong(datavariable) read_res; "
		"	set read_res {}; "
		"	set sql [format $::oratcl::sql(${longtype}_read) $column $table $rowid]; "
		"	set tcl_rc [catch {::oratcl::longread $stm  $sql  read_res  $longtype}  tcl_res]; "
		"	if {$tcl_rc} { "
		"		set info $errorInfo; "
		"		set err_txt \"oralong $fn: [oramsg $stm error] $info\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	return -code ok $oralong(oratcl_ok); "
		"} ",

	        "proc ::oratcl::long_write {handle args} { "
		"	global errorInfo; "
		"	variable longlst; "
		"	variable oralong; "
		"	set fn write; "
		"	set tcl_rc [catch {eval ::oratcl::parse_long_args $args} tcl_res]; "
		"	if {$tcl_rc} { "
		"		set info $errorInfo; "
		"		set err_txt \"oralong $fn: $info\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	if {![info exists longlst($handle)]} { "
		"		set err_txt \"oralong $fn: handle $handle not open.\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	set stm [lindex $longlst($handle) 0]; "
		"	set table [lindex $longlst($handle) 1]; "
		"	set column [lindex $longlst($handle) 2]; "
		"	set rowid [lindex $longlst($handle) 3]; "
		"	set longtype [lindex $longlst($handle) 4]; "
		"	if {[string is space $oralong(datavariable)]} { "
		"		set err_txt \"oralong $fn: -datavariable is required.\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	upvar 2 $oralong(datavariable) datavariable; "
		"	set writevar $datavariable; "
		"	set sql [format $::oratcl::sql(${longtype}_write) $table $column $rowid]; "
		"	set tcl_rc [catch {::oratcl::longwrite $stm  $sql  writevar  $longtype}  tcl_res]; "
		"	if {$tcl_rc} { "
		"		set info $errorInfo; "
		"		set err_txt \"oralong $fn: [oramsg $stm error] $info\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	if {[oramsg $stm rows] < 1} { "
		"		set err_txt \"oralong $fn: no row found for that rowid.\"; "
		"		return -code error $err_txt; "
		"	}; "
		"	return -code ok $oralong(oratcl_ok); "
		"} "

	};
    /* clang-format on */

    for (x = 0; x < (sizeof(tvars_list) / sizeof(struct tvars)); x++) {

#ifdef ORATCL_DEBUG
        fprintf(stderr, "ns = %s\n", tvars_list[x].ns);
        fprintf(stderr, "name = %s\n", tvars_list[x].name);
        fprintf(stderr, "value = %s\n", tvars_list[x].value);
#endif

        rx = Tcl_SetVar2((Tcl_Interp *) interp, (CONST char *) tvars_list[x].ns,
                         (CONST char *) tvars_list[x].name, (CONST char *) tvars_list[x].value, 0);

        if (rx == NULL) {
            return TCL_ERROR;
        }
    }

    for (x = 0; x < (sizeof(script) / sizeof(char const *)); x++) {
        tmp1_obj = Tcl_NewStringObj(script[x], -1);
        Tcl_IncrRefCount(tmp1_obj);
        if (Tcl_EvalObjEx(interp, tmp1_obj, 0) != TCL_OK) {
            Tcl_DecrRefCount(tmp1_obj);
            return TCL_ERROR;
        }
        Tcl_DecrRefCount(tmp1_obj);
    }

    return TCL_OK;
}

/*
 * Oratcl_LongSetVar --
 *    Store value in the Tcl variable named by nameObj, and report failure (for
 *    example when the name is an array) instead of ignoring it.
 */

static int
Oratcl_LongSetVar(Tcl_Interp *interp, Tcl_Obj *nameObj, Tcl_Obj *value)
{
    Tcl_Obj *stored;

    Tcl_IncrRefCount(value);
    stored = Tcl_ObjSetVar2(interp, nameObj, NULL, value, TCL_LEAVE_ERR_MSG);
    Tcl_DecrRefCount(value);
    return stored != NULL ? TCL_OK : TCL_ERROR;
}

/* an OCI call that completed, with or without a warning */
static int
Oratcl_LongOk(sword rc)
{
    return rc == OCI_SUCCESS || rc == OCI_SUCCESS_WITH_INFO;
}

/*
 * ORA-01405: the column is NULL, which is how an empty LONG is stored. If the
 * failure Oratcl_LongFail just recorded was that, it is not an error: clear it.
 */
static int
Oratcl_LongIsNull(Tcl_Interp *interp, OratclStms *StmPtr)
{
    if (StmPtr->ora_rc != 1405) {
        return 0;
    }
    Tcl_ResetResult(interp);
    StmPtr->ora_rc = 0;
    Tcl_DStringSetLength(&StmPtr->ora_err, 0);
    return 1;
}

/* Record a failed OCI call in the statement handle and leave its message as the result. */
static int
Oratcl_LongFail(Tcl_Interp *interp, OratclStms *StmPtr, const OratclLogs *LogPtr, sword rc)
{
    Oratcl_Checkerr(interp, LogPtr->errhp, rc, 1, &StmPtr->ora_rc, &StmPtr->ora_err);
    return TCL_ERROR;
}

/*
 * Oratcl_LongArgs --
 *    The checks that oralong read and write have in common: the statement
 *    handle, the piece size and the data type (SQLT_LNG or SQLT_LBI).
 */

static int
Oratcl_LongArgs(Tcl_Interp *interp, const OratclState *OratclStatePtr, Tcl_Obj *const objv[],
                OratclStms **StmPtrPtr, OratclLogs **LogPtrPtr, ub2 *bindTypePtr)
{
    Tcl_HashEntry *stmHashPtr;
    OratclStms *StmPtr;
    const char *type;

    stmHashPtr = Tcl_FindHashEntry(OratclStatePtr->stmHash, Tcl_GetString(objv[1]));
    if (stmHashPtr == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": handle ", objv[1], " not open");
        return TCL_ERROR;
    }
    StmPtr = (OratclStms *) Tcl_GetHashValue(stmHashPtr);

    if (StmPtr->longpsize < 1) {
        Oratcl_ErrorMsg(interp, objv[0], ": longpsize must be at least 1", (Tcl_Obj *) NULL,
                        (char *) NULL);
        return TCL_ERROR;
    }

    type = Tcl_GetString(objv[4]);
    if (strcmp(type, "longraw") == 0) {
        *bindTypePtr = SQLT_LBI;
    } else if (strcmp(type, "long") == 0) {
        *bindTypePtr = SQLT_LNG;
    } else {
        Oratcl_ErrorMsg(interp, objv[0], ": data_type '", objv[4], "' must be long or longraw");
        return TCL_ERROR;
    }

    *StmPtrPtr = StmPtr;
    *LogPtrPtr = (OratclLogs *) Tcl_GetHashValue(StmPtr->logHashPtr);
    return TCL_OK;
}

/* Set the statement's row count (rows processed) from OCI after an execute. */
static int
Oratcl_LongRowCount(Tcl_Interp *interp, Tcl_Obj *cmdObj, OratclStms *StmPtr,
                    const OratclLogs *LogPtr)
{
    ub4 rowcnt = 0;
    sword rc;

    rc = OCI_AttrGet((dvoid *) StmPtr->stmhp, (ub4) OCI_HTYPE_STMT, (ub4 *) &rowcnt, NULL,
                     OCI_ATTR_ROW_COUNT, LogPtr->errhp);
    Oratcl_Checkerr(interp, LogPtr->errhp, rc, 0, &StmPtr->ora_rc, &StmPtr->ora_err);
    if (rc == OCI_ERROR || rc == OCI_INVALID_HANDLE) {
        Oratcl_ErrorMsg(interp, cmdObj, ": OCIAttrGet failed", (Tcl_Obj *) NULL, (char *) NULL);
        return TCL_ERROR;
    }

    /* set "rows" to rpc (rows processed count) */
    StmPtr->ora_row = (int) rowcnt;
    return TCL_OK;
}

/*
 *----------------------------------------------------------------------
 *
 * Oratcl_LongRead --
 *    Implements the ::oratcl::longread command:
 *    usage: ::oratcl::longread stm_handle sql_stmt data_var data_type
 *
 *    results:
 *    the LONG or LONG RAW value is stored in data_var
 *      TCL_OK -
 *      TCL_ERROR -
 *----------------------------------------------------------------------
 */

int
Oratcl_LongRead(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    OratclStms *StmPtr;
    OratclLogs *LogPtr;
    OCIDefine *defnp = NULL;
    const char *sql;
    char *piece_data;
    ub4 piece_len;
    ub2 piece_size = 0;
    ub2 piece_rcode = 0;
    ub2 bind_type = SQLT_LNG;
    Tcl_DString resStr;
    Tcl_Obj *res_obj;
    sword rc;
    int tcl_return = TCL_ERROR;

    if (objc != 5) {
        Tcl_WrongNumArgs(interp, 1, objv, "stm_handle sql_str datavariable data_type");
        return TCL_ERROR;
    }

    if (Oratcl_LongArgs(interp, OratclStatePtr, objv, &StmPtr, &LogPtr, &bind_type) != TCL_OK) {
        return TCL_ERROR;
    }

    piece_data = Tcl_AttemptAlloc((size_t) StmPtr->longpsize + 1);
    if (piece_data == NULL) {
        Oratcl_ErrorMsg(interp, objv[0], ": cannot allocate longpsize bytes", (Tcl_Obj *) NULL,
                        (char *) NULL);
        return TCL_ERROR;
    }
    piece_data[StmPtr->longpsize] = '\0';
    Tcl_DStringInit(&resStr);

    StmPtr->ora_rc = 0;
    Tcl_DStringSetLength(&StmPtr->ora_err, 0);

    sql = Tcl_GetString(objv[2]);

    rc = OCI_StmtPrepare((dvoid *) StmPtr->stmhp, LogPtr->errhp, (text *) sql,
                         (ub4) strlen((char *) sql), (ub4) OCI_NTV_SYNTAX, (ub4) OCI_DEFAULT);
    if (!Oratcl_LongOk(rc)) {
        (void) Oratcl_LongFail(interp, StmPtr, LogPtr, rc);
        goto common_exit;
    }

    rc = OCI_DefineByPos(StmPtr->stmhp, &defnp, LogPtr->errhp, (ub4) 1, (dvoid *) 0, (sb4) INT_MAX,
                         (ub2) bind_type, (dvoid *) 0, (ub2 *) &piece_size, (ub2 *) &piece_rcode,
                         (ub4) OCI_DYNAMIC_FETCH);
    if (!Oratcl_LongOk(rc)) {
        (void) Oratcl_LongFail(interp, StmPtr, LogPtr, rc);
        goto common_exit;
    }

    rc = OCI_StmtExecute(LogPtr->svchp, StmPtr->stmhp, LogPtr->errhp, (ub4) 0, (ub4) 0,
                         (OCISnapshot *) NULL, (OCISnapshot *) NULL, OCI_DEFAULT);
    if (!Oratcl_LongOk(rc)) {
        (void) Oratcl_LongFail(interp, StmPtr, LogPtr, rc);
        goto common_exit;
    }

    rc = OCI_StmtFetch(StmPtr->stmhp, LogPtr->errhp, 1, (ub2) OCI_FETCH_NEXT, (ub4) OCI_DEFAULT);
    if (rc == OCI_NO_DATA) {
        StmPtr->ora_rc = 1403;
        Tcl_DStringAppend(&StmPtr->ora_err, "ORA-01403: no data found", -1);
        Oratcl_ErrorMsg(interp, objv[0], ": no row found for that rowid", (Tcl_Obj *) NULL,
                        (char *) NULL);
        goto common_exit;
    }
    if (rc != OCI_NEED_DATA && !Oratcl_LongOk(rc)) {
        (void) Oratcl_LongFail(interp, StmPtr, LogPtr, rc);
        if (!Oratcl_LongIsNull(interp, StmPtr)) {
            goto common_exit;
        }
    }

    while (rc == OCI_NEED_DATA) {
        ub4 type;
        ub1 p_type;
        ub4 iteration;
        ub4 table;
        ub1 piece;

        rc = OCI_StmtGetPieceInfo(StmPtr->stmhp, LogPtr->errhp, (dvoid *) &defnp, &type, &p_type,
                                  &iteration, &table, &piece);
        if (!Oratcl_LongOk(rc)) {
            (void) Oratcl_LongFail(interp, StmPtr, LogPtr, rc);
            goto common_exit;
        }

        /* piece_len is updated with the bytes received, so reset it for every piece */
        piece_len = (ub4) StmPtr->longpsize;
        rc = OCI_StmtSetPieceInfo(defnp, OCI_HTYPE_DEFINE, LogPtr->errhp, (dvoid *) piece_data,
                                  &piece_len, piece, (CONST dvoid *) 0, (ub2 *) NULL);
        if (!Oratcl_LongOk(rc)) {
            (void) Oratcl_LongFail(interp, StmPtr, LogPtr, rc);
            goto common_exit;
        }

        rc =
            OCI_StmtFetch(StmPtr->stmhp, LogPtr->errhp, 1, (ub2) OCI_FETCH_NEXT, (ub4) OCI_DEFAULT);
        if (rc != OCI_NEED_DATA && !Oratcl_LongOk(rc)) {
            (void) Oratcl_LongFail(interp, StmPtr, LogPtr, rc);
            if (!Oratcl_LongIsNull(interp, StmPtr)) {
                goto common_exit;
            }
            break;
        }
        Tcl_DStringAppend(&resStr, piece_data, (Tcl_Size) piece_len);
    }

    /* Convert the result to UTF from external encoding */
    if (StmPtr->utfmode) {
        Tcl_DString uniStr;

        Tcl_DStringInit(&uniStr);
        Tcl_ExternalToUtfDString(NULL, Tcl_DStringValue(&resStr), Tcl_DStringLength(&resStr),
                                 &uniStr);
        res_obj = Tcl_NewStringObj(Tcl_DStringValue(&uniStr), Tcl_DStringLength(&uniStr));
        Tcl_DStringFree(&uniStr);
    } else {
        res_obj = Tcl_NewStringObj(Tcl_DStringValue(&resStr), Tcl_DStringLength(&resStr));
    }
    if (Oratcl_LongSetVar(interp, objv[3], res_obj) != TCL_OK) {
        goto common_exit;
    }

    if (Oratcl_LongRowCount(interp, objv[0], StmPtr, LogPtr) != TCL_OK) {
        goto common_exit;
    }
    tcl_return = TCL_OK;

common_exit:

    Tcl_DStringFree(&resStr);
    ckfree(piece_data);

    return tcl_return;
}

/*
 *----------------------------------------------------------------------
 *
 * Oratcl_LongWrite --
 *    Implements the ::oratcl::longwrite command:
 *    usage: ::oratcl::longwrite stm_handle sql_stmt data_var data_type
 *
 *    results:
 *    the value of data_var is written with the statement, whose :lng bind
 *    variable receives it
 *      TCL_OK -
 *      TCL_ERROR -
 *----------------------------------------------------------------------
 */

int
Oratcl_LongWrite(ClientData clientData, Tcl_Interp *interp, int objc, Tcl_Obj *CONST objv[])
{
    OratclState *OratclStatePtr = (OratclState *) clientData;
    OratclStms *StmPtr;
    OratclLogs *LogPtr;
    OCIBind *bindp = NULL;
    const char *sql;
    Tcl_Obj *dataObj;
    const char *pre_data;
    Tcl_Size pre_data_len;
    Tcl_DString outStr;
    const char *pData;
    ub4 pLen;
    ub4 sent = 0;
    ub4 piece_max;
    ub2 bind_type = SQLT_LNG;
    sword rc;
    int tcl_return = TCL_ERROR;

    if (objc != 5) {
        Tcl_WrongNumArgs(interp, 1, objv, "stm_handle sql_str datavariable data_type");
        return TCL_ERROR;
    }

    if (Oratcl_LongArgs(interp, OratclStatePtr, objv, &StmPtr, &LogPtr, &bind_type) != TCL_OK) {
        return TCL_ERROR;
    }

    dataObj = Tcl_ObjGetVar2(interp, objv[3], NULL, TCL_LEAVE_ERR_MSG);
    if (dataObj == NULL) {
        return TCL_ERROR;
    }

    StmPtr->ora_rc = 0;
    Tcl_DStringSetLength(&StmPtr->ora_err, 0);
    sql = Tcl_GetString(objv[2]);
    piece_max = (ub4) StmPtr->longpsize;

    pre_data = Tcl_GetStringFromObj(dataObj, &pre_data_len);
    Tcl_DStringInit(&outStr);
    if (pre_data_len > 0) {
        if (StmPtr->utfmode) {
            Tcl_UtfToExternalDString(NULL, pre_data, pre_data_len, &outStr);
        } else {
            Tcl_DStringAppend(&outStr, pre_data, pre_data_len);
        }
    }
    pData = Tcl_DStringValue(&outStr);
    pLen = (ub4) Tcl_DStringLength(&outStr);

    rc = OCI_StmtPrepare((dvoid *) StmPtr->stmhp, LogPtr->errhp, (text *) sql,
                         (ub4) strlen((char *) sql), (ub4) OCI_NTV_SYNTAX, (ub4) OCI_DEFAULT);
    if (!Oratcl_LongOk(rc)) {
        (void) Oratcl_LongFail(interp, StmPtr, LogPtr, rc);
        goto common_exit;
    }

    if (pLen == 0) {
        /* if assigning the empty string, then piecewise operations are not needed */
        rc = OCI_BindByName((OCIStmt *) StmPtr->stmhp, &bindp, (OCIError *) LogPtr->errhp,
                            (text *) ":lng", (sb4) 4, (dvoid *) pData, (sb4) 0, (ub2) SQLT_STR,
                            (dvoid *) 0, (ub2 *) 0, (ub2 *) 0, (ub4) 0, (ub4 *) 0,
                            (ub4) OCI_DEFAULT);
    } else {
        rc = OCI_BindByName((OCIStmt *) StmPtr->stmhp, &bindp, (OCIError *) LogPtr->errhp,
                            (text *) ":lng", (sb4) 4, (dvoid *) 0, (sb4) INT_MAX, (ub2) bind_type,
                            (dvoid *) 0, (ub2 *) 0, (ub2 *) 0, (ub4) 0, (ub4 *) 0,
                            (ub4) OCI_DATA_AT_EXEC);
    }
    if (!Oratcl_LongOk(rc)) {
        (void) Oratcl_LongFail(interp, StmPtr, LogPtr, rc);
        goto common_exit;
    }

    rc = OCI_StmtExecute(LogPtr->svchp, StmPtr->stmhp, LogPtr->errhp, (ub4) 1, (ub4) 0,
                         (OCISnapshot *) NULL, (OCISnapshot *) NULL, OCI_DEFAULT);
    if (rc != OCI_NEED_DATA && !Oratcl_LongOk(rc)) {
        (void) Oratcl_LongFail(interp, StmPtr, LogPtr, rc);
        goto common_exit;
    }

    /* the data goes to Oracle one piece of at most longpsize bytes at a time */
    while (sent < pLen) {
        ub4 chunk = pLen - sent < piece_max ? pLen - sent : piece_max;
        ub1 piece;

        if (pLen <= piece_max) {
            piece = OCI_ONE_PIECE;
        } else if (sent == 0) {
            piece = OCI_FIRST_PIECE;
        } else if (pLen - sent <= piece_max) {
            piece = OCI_LAST_PIECE;
        } else {
            piece = OCI_NEXT_PIECE;
        }

        rc = OCI_StmtSetPieceInfo((dvoid *) bindp, OCI_HTYPE_BIND, LogPtr->errhp,
                                  (dvoid *) (pData + sent), &chunk, piece, (CONST dvoid *) 0,
                                  (ub2 *) 0);
        if (!Oratcl_LongOk(rc)) {
            (void) Oratcl_LongFail(interp, StmPtr, LogPtr, rc);
            goto common_exit;
        }

        rc = OCI_StmtExecute(LogPtr->svchp, StmPtr->stmhp, LogPtr->errhp, (ub4) 1, (ub4) 0,
                             (CONST OCISnapshot *) NULL, (OCISnapshot *) NULL, (ub4) OCI_DEFAULT);
        if (rc != OCI_NEED_DATA && !Oratcl_LongOk(rc)) {
            (void) Oratcl_LongFail(interp, StmPtr, LogPtr, rc);
            goto common_exit;
        }

        sent += chunk;
    }

    if (rc == OCI_NEED_DATA) {
        Oratcl_ErrorMsg(interp, objv[0], ": Oracle asked for more data than was sent",
                        (Tcl_Obj *) NULL, (char *) NULL);
        goto common_exit;
    }

    if (Oratcl_LongRowCount(interp, objv[0], StmPtr, LogPtr) != TCL_OK) {
        goto common_exit;
    }
    tcl_return = TCL_OK;

common_exit:

    Tcl_DStringFree(&outStr);

    return tcl_return;
}
