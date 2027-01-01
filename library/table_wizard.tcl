namespace eval ::Oratcl::tableWizardImpl {
    variable serial 0
    variable state
    variable form
}

proc ::Oratcl::tableWizard {logon table {owner {}}} {
    package require Tk
    tailcall ::Oratcl::tableWizardImpl::open $logon $table $owner
}

proc ::Oratcl::tableWizardImpl::identifier {name} {
    if {$name eq {} || [string first \x00 $name] >= 0} {
        error {table and schema names must be nonempty and cannot contain NUL}
    }
    return \"[string map [list \" \"\"] $name]\"
}

proc ::Oratcl::tableWizardImpl::waitCall {args} {
    while 1 {
        set result [uplevel 1 $args]
        if {$result != -3123} {
            return $result
        }
        after 10
    }
}

proc ::Oratcl::tableWizardImpl::check {result operation} {
    if {$result != 0} {
        error "$operation returned Oracle status $result"
    }
}

proc ::Oratcl::tableWizardImpl::run {logon sql binds {fetch 0}} {
    set statement [oraopen $logon]
    set code [catch {
        oraconfig $statement nullvalue {} bindsize 4000 numbsize 4000 fetchrows 1
        check [waitCall oraparse $statement $sql] oraparse
        foreach {name value} $binds {
            if {[string first \x00 $value] >= 0 ||
                [string length [encoding convertto utf-8 $value]] > 3999} {
                error {a value contains NUL or exceeds the wizard's 3999-byte bind limit}
            }
            # Prefixing prevents Oratcl from interpreting data as a cursor handle.
            check [orabind $statement :$name x$value] orabind
        }
        check [waitCall oraexec $statement] oraexec
        if {$fetch} {
            set rows {}
            while 1 {
                set status [waitCall orafetch $statement -datavariable row]
                if {$status == 1403} {
                    break
                }
                check $status orafetch
                lappend rows $row
            }
            set rows
        } else {
            oramsg $statement rows
        }
    } result options]
    set closeCode [catch {oraclose $statement} closeMessage closeOptions]
    if {$code} {
        if {$closeCode} {
            append result "\nAdditionally, closing the statement failed: $closeMessage"
            dict append options -errorinfo "\nAdditionally, closing the statement failed: $closeMessage"
        }
        return -options $options $result
    }
    if {$closeCode} {
        if {!$fetch} {
            set closeMessage "SQL executed, but closing the statement failed: $closeMessage"
        }
        return -options $closeOptions $closeMessage
    }
    return $result
}

proc ::Oratcl::tableWizardImpl::sessionLocale {logon} {
    set rows [run $logon {
        select parameter, value from nls_session_parameters
        where parameter in ('NLS_NUMERIC_CHARACTERS', 'NLS_CALENDAR',
                            'NLS_DATE_FORMAT', 'NLS_TIMESTAMP_FORMAT',
                            'NLS_DATE_LANGUAGE', 'NLS_TERRITORY')
    } {} 1]
    set locale {}
    foreach row $rows {
        dict set locale [lindex $row 0] [lindex $row 1]
    }
    set settings {}
    foreach name {NLS_NUMERIC_CHARACTERS NLS_CALENDAR NLS_DATE_FORMAT
                  NLS_TIMESTAMP_FORMAT NLS_DATE_LANGUAGE NLS_TERRITORY} {
        if {![dict exists $locale $name]} {
            error "cannot determine the session's $name setting"
        }
        lappend settings [dict get $locale $name]
    }
    return $settings
}

proc ::Oratcl::tableWizardImpl::kind {type} {
    if {$type in {CHAR VARCHAR2 NCHAR NVARCHAR2 NUMBER FLOAT}} {
        return scalar
    }
    if {$type eq "DATE"} {
        return date
    }
    if {[regexp {^TIMESTAMP(\([0-9]+\))?$} $type]} {
        return timestamp
    }
    return unsupported
}

proc ::Oratcl::tableWizardImpl::displayExpr {column} {
    set name [identifier [dict get $column name]]
    switch -- [dict get $column kind] {
        date - timestamp {return "to_char($name)"}
        unsupported {return "'<unsupported>'"}
        default {return $name}
    }
}

proc ::Oratcl::tableWizardImpl::snapshotExpr {column} {
    set name [identifier [dict get $column name]]
    # DUMP preserves the stored value independently of the session calendar.
    return "case when $name is null then null else dump($name, 16) end"
}

proc ::Oratcl::tableWizardImpl::bindExpr {column name} {
    set value "substr(:$name, 2)"
    switch -- [dict get $column kind] {
        date {return "to_date($value)"}
        timestamp {return "to_timestamp($value)"}
        default {return $value}
    }
}

proc ::Oratcl::tableWizardImpl::metadata {logon owner table} {
    if {$owner eq {}} {
        set owner [lindex [run $logon {select sys_context('USERENV', 'CURRENT_SCHEMA') from dual} {} 1] 0 0]
    }
    identifier $owner
    identifier $table
    set binds [list owner $owner tab $table]
    set found [run $logon {
        select table_name from all_tables
        where owner = substr(:owner, 2) and table_name = substr(:tab, 2)
    } $binds 1]
    if {[llength $found] != 1} {
        error "table \"$owner\".\"$table\" was not found or is not accessible"
    }
    set rows [run $logon {
        select column_name, data_type, nullable, virtual_column, identity_column
        from all_tab_cols
        where owner = substr(:owner, 2) and table_name = substr(:tab, 2)
          and hidden_column = 'NO'
        order by column_id
    } $binds 1]
    set columns {}
    foreach row $rows {
        lassign $row name type nullable virtual identity
        set kind [kind $type]
        lappend columns [dict create name $name type $type kind $kind virtual $virtual \
            nullable $nullable writable [expr {$kind ne "unsupported" &&
                                                $virtual eq "NO" && $identity eq "NO"}]]
    }
    if {![llength $columns]} {
        error {the table has no visible columns}
    }
    set keyRows [run $logon {
        select c.column_name from all_constraints p
        join all_cons_columns c on c.owner = p.owner and c.constraint_name = p.constraint_name
        where p.owner = substr(:owner, 2) and p.table_name = substr(:tab, 2)
          and p.constraint_type = 'P' and p.status = 'ENABLED'
          and p.validated = 'VALIDATED' and p.deferrable = 'NOT DEFERRABLE'
        order by c.position
    } $binds 1]
    set keys {}
    foreach row $keyRows {
        set found -1
        for {set i 0} {$i < [llength $columns]} {incr i} {
            set col [lindex $columns $i]
            if {[dict get $col name] eq [lindex $row 0] && [dict get $col kind] ne "unsupported"} {
                set found $i
                break
            }
        }
        if {$found < 0} {
            set keys {}
            break
        }
        lappend keys $found
    }
    return [dict create owner $owner table $table columns $columns keys $keys]
}

proc ::Oratcl::tableWizardImpl::target {meta} {
    return "[identifier [dict get $meta owner]].[identifier [dict get $meta table]]"
}

proc ::Oratcl::tableWizardImpl::selectRows {logon meta page {sort -1} {direction ASC}} {
    set expressions {rowidtochar(rowid)}
    foreach col [dict get $meta columns] {
        lappend expressions [displayExpr $col]
    }
    foreach col [dict get $meta columns] {
        if {[dict get $col kind] in {date timestamp}} {
            lappend expressions [snapshotExpr $col]
        }
    }
    set order rowid
    if {$sort >= 0} {
        set column [lindex [dict get $meta columns] $sort]
        if {$column eq {} || [dict get $column kind] eq "unsupported" ||
            $direction ni {ASC DESC}} {
            error {invalid sort column or direction}
        }
        set order "[identifier [dict get $column name]] $direction, rowid"
    }
    set sql "select [join $expressions {, }] from [target $meta] order by $order"
    append sql " offset [expr {$page * 30}] rows fetch next 31 rows only"
    return [run $logon $sql {} 1]
}

proc ::Oratcl::tableWizardImpl::predicate {column value name bindsVar} {
    upvar 1 $bindsVar binds
    set field [identifier [dict get $column name]]
    if {$value eq {}} {
        return "$field is null"
    }
    lappend binds $name $value
    if {[dict get $column kind] in {date timestamp}} {
        return "nlssort(dump($field, 16), 'NLS_SORT=BINARY') = nlssort(substr(:$name, 2), 'NLS_SORT=BINARY')"
    }
    return "$field = [bindExpr $column $name]"
}

proc ::Oratcl::tableWizardImpl::originalValue {columns row index} {
    set column [lindex $columns $index]
    if {[dict get $column kind] ni {date timestamp}} {
        return [lindex $row [expr {$index + 1}]]
    }
    set position [expr {[llength $columns] + 1}]
    for {set i 0} {$i < $index} {incr i} {
        if {[dict get [lindex $columns $i] kind] in {date timestamp}} {
            incr position
        }
    }
    return [lindex $row $position]
}

proc ::Oratcl::tableWizardImpl::mutate {logon meta action row changes} {
    set columns [dict get $meta columns]
    if {![llength [dict get $meta keys]]} {
        error {the table has no usable primary key and is read-only}
    }
    set binds {}
    if {$action eq "insert"} {
        set names {}
        set values {}
        dict for {index value} $changes {
            set column [lindex $columns $index]
            if {![dict get $column writable]} {
                error {attempted to write a read-only column}
            }
            lappend names [identifier [dict get $column name]]
            if {$value eq {}} {
                lappend values NULL
            } else {
                lappend binds n$index $value
                lappend values [bindExpr $column n$index]
            }
        }
        if {![llength $names]} {
            foreach column $columns {
                if {[dict get $column virtual] eq "NO"} {
                    lappend names [identifier [dict get $column name]]
                    lappend values DEFAULT
                    break
                }
            }
            if {![llength $names]} {
                error {the table has no column that can receive a default}
            }
        }
        set sql "insert into [target $meta] ([join $names {, }]) values ([join $values {, }])"
    } else {
        set conditions [list {rowid = substr(:rid, 2)}]
        lappend binds rid [lindex $row 0]
        set compare [dict get $meta keys]
        if {$action eq "update"} {
            set assignments {}
            dict for {index value} $changes {
                set column [lindex $columns $index]
                if {![dict get $column writable]} {
                    error {attempted to write a read-only column}
                }
                set name [identifier [dict get $column name]]
                if {$value eq {}} {
                    lappend assignments "$name = NULL"
                } else {
                    lappend binds n$index $value
                    lappend assignments "$name = [bindExpr $column n$index]"
                }
                if {$index ni $compare} {
                    lappend compare $index
                }
            }
            if {![llength $assignments]} {
                return 0
            }
        } elseif {$action eq "delete"} {
            for {set index 0} {$index < [llength $columns]} {incr index} {
                if {[dict get [lindex $columns $index] kind] ne "unsupported" &&
                    $index ni $compare} {
                    lappend compare $index
                }
            }
        } else {
            error "unknown mutation \"$action\""
        }
        foreach index $compare {
            set column [lindex $columns $index]
            set old [originalValue $columns $row $index]
            lappend conditions [predicate $column $old o$index binds]
        }
        if {$action eq "delete"} {
            set sql "delete from [target $meta]"
        } else {
            set sql "update [target $meta] set [join $assignments {, }]"
        }
        append sql " where [join $conditions { and }]"
    }
    set count [run $logon $sql $binds]
    if {$count != 1} {
        error "expected one affected row, got $count; the row may have changed or disappeared"
    }
    return $count
}

proc ::Oratcl::tableWizardImpl::open {logon table owner} {
    variable serial
    variable state
    set meta [metadata $logon $owner $table]
    set locale [sessionLocale $logon]
    while 1 {
        set id [incr serial]
        set window .oratclTableWizard$id
        if {![winfo exists $window] && ![llength [info commands ::$window]]} {
            break
        }
    }
    set state($id,logon) $logon
    set state($id,meta) $meta
    set state($id,locale) $locale
    set state($id,page) 0
    set state($id,sort) -1
    set state($id,direction) ASC
    set state($id,rows) {}
    set created 0
    try {
        toplevel $window
        set created 1
        wm title $window "Table Wizard: [dict get $meta owner].[dict get $meta table]"
        bind $window <Destroy> [list ::Oratcl::tableWizardImpl::destroyed $id %W]
        ttk::label $window.warning -wraplength 900 -justify left \
            -textvariable ::Oratcl::tableWizardImpl::state($id,warning)
        ttk::label $window.status -textvariable ::Oratcl::tableWizardImpl::state($id,status)
        ttk::frame $window.table
        set headings {}
        set index 0
        foreach column [dict get $meta columns] {
            lappend headings c$index
            incr index
        }
        ttk::treeview $window.table.rows -columns $headings -show headings -selectmode browse \
            -yscrollcommand [list $window.table.y set] -xscrollcommand [list $window.table.x set]
        ttk::scrollbar $window.table.y -orient vertical -command [list $window.table.rows yview]
        ttk::scrollbar $window.table.x -orient horizontal -command [list $window.table.rows xview]
        set index 0
        foreach column [dict get $meta columns] {
            set name [dict get $column name]
            if {[dict get $column kind] eq "unsupported"} {
                append name " ([dict get $column type]: unsupported)"
            }
            $window.table.rows heading c$index -text $name
            if {[dict get $column kind] ne "unsupported"} {
                $window.table.rows heading c$index -command \
                    [list ::Oratcl::tableWizardImpl::safe $id [list sortBy $id $index]]
            }
            $window.table.rows column c$index -width 150 -minwidth 70 -stretch 0
            incr index
        }
        grid $window.table.rows -row 0 -column 0 -sticky nsew
        grid $window.table.y -row 0 -column 1 -sticky ns
        grid $window.table.x -row 1 -column 0 -sticky ew
        grid rowconfigure $window.table 0 -weight 1
        grid columnconfigure $window.table 0 -weight 1
        ttk::frame $window.actions
        foreach {name text script} [list \
            previous Previous [list page $id -1] \
            next Next [list page $id 1] \
            refresh Refresh [list refresh $id] \
            insert Add [list edit $id insert] \
            update Edit [list edit $id update] \
            delete Delete [list deleteRow $id] \
            commit Commit [list transaction $id commit] \
            rollback Rollback [list transaction $id rollback] \
            close Close [list destroy $window]] {
            if {$name eq "close"} {
                set command $script
            } else {
                set command [list ::Oratcl::tableWizardImpl::safe $id $script]
            }
            ttk::button $window.actions.$name -text $text \
                -command $command
            pack $window.actions.$name -side left -padx 2 -pady 4
        }
        if {![llength [dict get $meta keys]]} {
            foreach name {insert update delete} {
                $window.actions.$name state disabled
            }
        }
        grid $window.warning -row 0 -column 0 -sticky ew -padx 6 -pady 4
        grid $window.status -row 1 -column 0 -sticky ew -padx 6
        grid $window.table -row 2 -column 0 -sticky nsew -padx 6
        grid $window.actions -row 3 -column 0 -sticky ew -padx 6
        grid rowconfigure $window 2 -weight 1
        grid columnconfigure $window 0 -weight 1
        updateAutocommit $id
        refresh $id
        update idletasks
        if {![info exists state($id,logon)] || ![winfo exists $window]} {
            error {the table wizard was closed while opening}
        }
    } on error {message options} {
        if {$created && [info exists state($id,logon)] && [winfo exists $window]} {
            destroy $window
        }
        destroyed $id $window
        return -options $options $message
    }
    return $window
}

proc ::Oratcl::tableWizardImpl::destroyed {id window} {
    variable state
    variable form
    if {$window ne ".oratclTableWizard$id"} {
        return
    }
    if {[info exists state($id,autocommitTimer)]} {
        after cancel $state($id,autocommitTimer)
    }
    foreach name [array names state "$id,*"] {
        unset state($name)
    }
    foreach name [array names form "$id,*"] {
        unset form($name)
    }
}

proc ::Oratcl::tableWizardImpl::updateAutocommit {id} {
    variable state
    set warning {Commit and Rollback affect ALL pending work on this connection.}
    if {[catch {oraconfig $state($id,logon) autocommit} mode]} {
        append warning " Autocommit status unavailable: $mode"
    } elseif {$mode} {
        append warning { Autocommit: ON. Executions may commit pending work immediately.}
    } else {
        append warning { Autocommit: OFF.}
    }
    set state($id,warning) $warning
    set state($id,autocommitTimer) \
        [after 500 [list ::Oratcl::tableWizardImpl::updateAutocommit $id]]
}

proc ::Oratcl::tableWizardImpl::safe {id script} {
    if {[catch {invoke $script} message]} {
        set parent .oratclTableWizard$id
        if {[winfo exists $parent.editor]} {
            set parent $parent.editor
        }
        tk_messageBox -parent $parent -icon error -type ok \
            -title {Table Wizard} -message $message
    }
}

proc ::Oratcl::tableWizardImpl::invoke {script} {
    set command ::Oratcl::tableWizardImpl::[lindex $script 0]
    $command {*}[lrange $script 1 end]
}

proc ::Oratcl::tableWizardImpl::refresh {id} {
    variable state
    set window .oratclTableWizard$id
    set rows [selectRows $state($id,logon) $state($id,meta) $state($id,page) \
        $state($id,sort) $state($id,direction)]
    if {![llength $rows] && $state($id,page) > 0} {
        incr state($id,page) -1
        set rows [selectRows $state($id,logon) $state($id,meta) $state($id,page) \
            $state($id,sort) $state($id,direction)]
    }
    set locale [sessionLocale $state($id,logon)]
    set state($id,locale) $locale
    set state($id,more) [expr {[llength $rows] > 30}]
    set state($id,rows) [lrange $rows 0 29]
    $window.table.rows delete [$window.table.rows children {}]
    set index 0
    foreach row $state($id,rows) {
        $window.table.rows insert {} end -id r$index \
            -values [lrange $row 1 [llength [dict get $state($id,meta) columns]]]
        incr index
    }
    set state($id,status) "Page [expr {$state($id,page) + 1}], $index rows"
    if {$state($id,sort) >= 0} {
        set column [lindex [dict get $state($id,meta) columns] $state($id,sort)]
        append state($id,status) "; sorted by [dict get $column name] $state($id,direction)"
    }
    if {![llength [dict get $state($id,meta) keys]]} {
        append state($id,status) {; read-only: no usable primary key}
    }
    if {$state($id,page) == 0} {
        $window.actions.previous state disabled
    } else {
        $window.actions.previous state !disabled
    }
    if {$state($id,more)} {
        $window.actions.next state !disabled
    } else {
        $window.actions.next state disabled
    }
}

proc ::Oratcl::tableWizardImpl::sortBy {id index} {
    variable state
    set old [list $state($id,sort) $state($id,direction) $state($id,page)]
    if {$state($id,sort) == $index && $state($id,direction) eq "ASC"} {
        set state($id,direction) DESC
    } else {
        set state($id,direction) ASC
    }
    set state($id,sort) $index
    set state($id,page) 0
    try {
        refresh $id
    } on error {message options} {
        lassign $old state($id,sort) state($id,direction) state($id,page)
        return -options $options $message
    }
}

proc ::Oratcl::tableWizardImpl::page {id offset} {
    variable state
    set old $state($id,page)
    incr state($id,page) $offset
    try {
        refresh $id
    } on error {message options} {
        set state($id,page) $old
        return -options $options $message
    }
}

proc ::Oratcl::tableWizardImpl::selected {id} {
    variable state
    set selected [.oratclTableWizard$id.table.rows selection]
    if {[llength $selected] != 1} {
        error {select one row first}
    }
    set index [string range [lindex $selected 0] 1 end]
    return [lindex $state($id,rows) $index]
}

proc ::Oratcl::tableWizardImpl::checkLocale {id} {
    variable state
    if {[sessionLocale $state($id,logon)] ne $state($id,locale)} {
        error {the session's NLS settings changed; refresh the table before editing}
    }
}

proc ::Oratcl::tableWizardImpl::deleteRow {id} {
    variable state
    set row [selected $id]
    if {[tk_messageBox -parent .oratclTableWizard$id -type yesno -icon warning \
             -title {Delete row} -message {Delete the selected row? This may commit immediately if autocommit is enabled.}] ne "yes"} {
        return
    }
    checkLocale $id
    mutate $state($id,logon) $state($id,meta) delete $row {}
    refreshAfter $id {The row was deleted}
}

proc ::Oratcl::tableWizardImpl::refreshAfter {id description} {
    if {[catch {refresh $id} message options]} {
        return -options $options "$description, but refresh failed: $message"
    }
}

proc ::Oratcl::tableWizardImpl::transaction {id action} {
    variable state
    if {[tk_messageBox -parent .oratclTableWizard$id -type yesno -icon warning \
             -title "Confirm $action" \
             -message "$action ALL pending work on this shared connection?"] ne "yes"} {
        return
    }
    if {$action eq "commit"} {
        check [waitCall oracommit $state($id,logon)] oracommit
    } else {
        check [waitCall oraroll $state($id,logon)] oraroll
    }
    refreshAfter $id "The $action completed"
}

proc ::Oratcl::tableWizardImpl::edit {id action} {
    variable state
    variable form
    set parent .oratclTableWizard$id
    set dialog $parent.editor
    set row {}
    if {$action eq "update"} {
        set row [selected $id]
    }
    set form($id,row) $row
    toplevel $dialog
    wm title $dialog [expr {$action eq "insert" ? "Add row" : "Edit row"}]
    wm transient $dialog $parent
    ttk::label $dialog.help -wraplength 700 -justify left -text \
        {Choose value, NULL, or (for inserts) default. Oracle treats an empty string as NULL. Dates and timestamps use the session's NLS formats; editing may lose components those formats omit.}
    grid $dialog.help -row 0 -column 0 -columnspan 3 -sticky ew -padx 6 -pady 4
    canvas $dialog.canvas -width 750 -height 450 -highlightthickness 0 \
        -yscrollcommand [list $dialog.scroll set] -xscrollcommand [list $dialog.xscroll set]
    ttk::scrollbar $dialog.scroll -orient vertical -command [list $dialog.canvas yview]
    ttk::scrollbar $dialog.xscroll -orient horizontal -command [list $dialog.canvas xview]
    ttk::frame $dialog.canvas.fields
    $dialog.canvas create window 0 0 -anchor nw -window $dialog.canvas.fields
    bind $dialog.canvas.fields <Configure> \
        [list $dialog.canvas configure -scrollregion [list 0 0 %w %h]]
    grid $dialog.canvas -row 1 -column 0 -columnspan 2 -sticky nsew -padx 6
    grid $dialog.scroll -row 1 -column 2 -sticky ns
    grid $dialog.xscroll -row 2 -column 0 -columnspan 2 -sticky ew -padx 6
    set fields $dialog.canvas.fields
    set index 0
    set gridRow 0
    foreach column [dict get $state($id,meta) columns] {
        if {![dict get $column writable]} {
            incr index
            continue
        }
        set form($id,$index,value) [lindex $row [expr {$index + 1}]]
        if {$action eq "insert"} {
            set form($id,$index,mode) default
            set modes {default value NULL}
        } else {
            set form($id,$index,mode) [expr {$form($id,$index,value) eq {} ? "NULL" : "value"}]
            set modes {value NULL}
        }
        ttk::label $fields.l$index -text "[dict get $column name] ([dict get $column type])"
        ttk::combobox $fields.m$index -state readonly -width 8 -values $modes \
            -textvariable ::Oratcl::tableWizardImpl::form($id,$index,mode)
        ttk::entry $fields.v$index -width 50 \
            -textvariable ::Oratcl::tableWizardImpl::form($id,$index,value)
        grid $fields.l$index -row $gridRow -column 0 -sticky w -padx 4
        grid $fields.m$index -row $gridRow -column 1 -sticky ew -padx 4
        grid $fields.v$index -row $gridRow -column 2 -sticky ew -padx 4
        incr index
        incr gridRow
    }
    ttk::frame $dialog.buttons
    ttk::button $dialog.buttons.save -text Save \
        -command [list ::Oratcl::tableWizardImpl::safe $id [list save $id $action]]
    ttk::button $dialog.buttons.cancel -text Cancel -command [list destroy $dialog]
    pack $dialog.buttons.save $dialog.buttons.cancel -side left -padx 4
    grid $dialog.buttons -row 3 -column 0 -columnspan 3 -pady 6
    grid rowconfigure $dialog 1 -weight 1
    grid columnconfigure $dialog 1 -weight 1
    grab set $dialog
}

proc ::Oratcl::tableWizardImpl::save {id action} {
    variable state
    variable form
    set changes {}
    set row $form($id,row)
    set index 0
    foreach column [dict get $state($id,meta) columns] {
        if {[dict get $column writable]} {
            set mode $form($id,$index,mode)
            if {$mode ne "default"} {
                set value [expr {$mode eq "NULL" ? {} : $form($id,$index,value)}]
                if {$action eq "insert" || $value ne [lindex $row [expr {$index + 1}]]} {
                    dict set changes $index $value
                }
            }
        }
        incr index
    }
    checkLocale $id
    mutate $state($id,logon) $state($id,meta) $action $row $changes
    destroy .oratclTableWizard$id.editor
    refreshAfter $id {The change was applied}
}
