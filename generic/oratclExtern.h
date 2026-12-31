/*
 * oratclExtern.h
 *
 * Oracle interface to Tcl
 *
 * Copyright 2017 Todd M. Helfter
 *
 * See the file "license.terms" for information on usage and redistribution
 * of this file, and for a DISCLAIMER OF ALL WARRANTIES.
 *
 */

#ifndef _ORATCL_EXTERN_H
#define _ORATCL_EXTERN_H

/* Finish internal operations that do not expose a Tcl-level polling contract. */
#define ORATCL_OCI_WAIT(log, result, call) do { \
    int oratcl_previous_op = (log)->pending_op; \
    int oratcl_previous_active = (log)->async_active; \
    if ((log)->async) { \
        (log)->pending_op = ORATCL_PENDING_INTERNAL; \
        (log)->async_active = 1; \
    } \
    do { \
        (result) = (call); \
        if ((log)->async && (result) == OCI_STILL_EXECUTING) Tcl_Sleep(1); \
    } while ((log)->async && (result) == OCI_STILL_EXECUTING); \
    if ((log)->async) { \
        (log)->async_active = oratcl_previous_active; \
        (log)->pending_op = oratcl_previous_op; \
    } \
} while (0)

extern void	  Oratcl_ErrorMsg(Tcl_Interp *interp,
				  Tcl_Obj *obj0,
				  const char *msg0,
				  Tcl_Obj *obj1,
				  const char *msg1);
extern int	  Oratcl_IsSqlName(const char *s, int maxParts);
extern int	  Oratcl_ClientUsesUtf8(Tcl_Interp *interp);
extern int	  Oratcl_AsyncReady(Tcl_Interp *interp, Tcl_Obj *cmdObj, OratclLogs *log,
				    const OratclStms *stm, int operation);
extern sword	  Oratcl_AsyncDrain(OratclLogs *log);
extern sb4        Oratcl_AsyncErrorCode(OratclLogs *log, sword rc);
extern sword      Oratcl_AsyncReset(OratclLogs *log, int cancelled, int *pingFailed);
extern void	  Oratcl_ClientStarted(Tcl_Interp *interp);
extern void	  Oratcl_ClientApply(OratclLogs *LogPtr);
extern void	  Oratcl_Checkerr(Tcl_Interp *interp,
				  OCIError *errhp,
				  sword rc,
				  int flag,
				  int *rcPtr,
				  Tcl_DString *errPtr);
extern void	  Oratcl_StmFree(OratclStms *StmPtr);
extern void	  Oratcl_LogFree(OratclLogs *LogPtr);
extern sword	  Oratcl_Attributes(Tcl_Interp *interp,
				    OCIError *errhp,
				    OCIParam *parmh,
				    OratclDesc *column,
				    int explicit);
extern int	  Oratcl_ColAppend(Tcl_Interp *interp,
				   OratclStms *StmPtr,
				   Tcl_Obj *listvar,
				   Tcl_Obj *arrayvar,
				   int hashType);
extern void	  Oratcl_ColFree(OratclCols *ColPtr);

extern int	  Oratcl_ColDescribe(Tcl_Interp *interp,
				     OratclStms *StmPtr);
extern OratclCols *Oratcl_ColAlloc(int fetchrows);


#endif /* _ORATCL_EXTERN_H */
