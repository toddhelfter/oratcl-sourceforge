# all.tcl --
#
# This file is sourced by the 'make test' target to execute the
# Oratcl test suite
#
# Copyright (c) 2017 by Todd M. Helfter
# All rights reserved.
#
# RCS: @(#) $Id: all.tcl,v 1.13 2017/09/21 17:37:11 tmh Exp $

global ora_lda

source [file join [file dirname [info script]] defs.tcl]
source [file join [file dirname [info script]] startup.tcl]

set testlist [list \
		oralogon.test \
		oraopen.test \
		orainfo.test \
		oraping.test \
		oraparse.test \
		oramsg.test \
		oraconfig.test \
		oraclient.test \
		orabind.test \
		oraexec.test \
		orafetch.test \
		oracols.test \
		oradesc.test \
		oracommit.test \
		oralob.test \
		oralob2.test \
		oralong.test \
		slaveinterps.test \
		orasql.test \
		orabindexec.test \
		oraplexec.test \
		codes.test \
		async.test \
		usertype.test \
		merge.test \
		unicode.test \
		arraydml.test \
		load.test \
		threads.test \
		taf.test \
		types26.test \
		sql26.test \
		tablewizard.test \
		logondialog.test \
	]

# Keep GUI tests last: Tk remains loaded after their opt-in GUI tests.
#	This test hasn't worked right in ages
#		 i18n.test

# honor the tcltest -file and -notfile patterns, so that one file can be run:
#   make test TESTFLAGS='-file oralong.test'
foreach test $testlist {
	set keep 0
	foreach pat [::tcltest::configure -file] {
		if {[string match $pat $test]} {
			set keep 1
		}
	}
	foreach pat [::tcltest::configure -notfile] {
		if {[string match $pat $test]} {
			set keep 0
		}
	}
	if {$keep} {
		lappend tests [file join [file dirname [info script]] $test]
	}
}

set testtimes {}
set loadErrors {}
set failedFiles {}
set hadTkAtStart [expr {[package provide Tk] ne {}}]

# Each test file prints and resets its own statistics (tcltest only fills
# ::tcltest::failFiles when statistics are deferred), so record failing files
# from the hook cleanupTests calls before it resets the counters.
proc ::tcltest::cleanupTestsHook {} {
	if {$::tcltest::numTests(Failed) > 0} {
		lappend ::failedFiles [file tail [info script]]
	}
}

foreach test $tests {
	#puts stdout \n$test
	flush stdout
	set t0 [clock clicks -milliseconds]
	if {[catch {source $test} msg]} {
		puts $msg
		lappend loadErrors [file tail $test] $msg
	}
	set tD [clock clicks -milliseconds]
	set times "$test :: [expr {$tD - $t0}] ms"
	#puts stdout $times
	lappend testtimes $times
}     

if {!$hadTkAtStart && [package provide Tk] ne {} && [winfo exists .]} {
	destroy .
}

source [file join [file dirname [info script]] cleanup.tcl]

puts stderr "\ntest timings\n"
foreach times $testtimes {
	puts stdout $times
}

# A test file that fails to load runs none of its tests and prints no summary,
# so report it, and any file with failing tests, and fail the run.
set runFailed 0
if {[llength $loadErrors] > 0} {
	set runFailed 1
	puts stderr "\nTest files that failed to load:\n"
	foreach {file err} $loadErrors {
		puts stderr "  $file: $err"
	}
}
if {[llength $failedFiles] > 0} {
	set runFailed 1
	puts stderr "\nTest files with failing tests: $failedFiles"
}

unset t0
unset tD
unset test
unset times
unset testlist
unset testtimes
unset loadErrors
unset failedFiles
unset hadTkAtStart
unset ora_server
unset ora_pw
unset ora_userid 
unset ora_constr

if {$runFailed} {
	exit 1
}
