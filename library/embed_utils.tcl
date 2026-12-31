if {$argc != 1} {
    error "usage: embed_utils.tcl oratcl_utils.tcl"
}

set input [open [lindex $argv 0] r]
fconfigure $input -encoding utf-8 -translation lf
fconfigure stdout -encoding utf-8 -translation lf
try {
    set lines [split [read $input] \n]
} finally {
    close $input
}

if {[lindex $lines 0] ne {package require Oratcl} ||
    ![string match {package provide Oratcl::utils *} [lindex $lines 1]]} {
    error "unexpected Oratcl::utils package declarations"
}

puts "static const char *const oratclUtilsScript\[\] = {"
foreach line [lrange $lines 2 end] {
    set escaped [string map [list "\\" "\\\\" "\"" "\\\"" "\t" "\\t" "\r" "\\r"] $line]
    puts "    \"$escaped\\n\","
}
puts {    NULL}
puts "};"
