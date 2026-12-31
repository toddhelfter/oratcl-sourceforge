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

puts "static const char *const oratclUtilsScript\[\] = {"
foreach line $lines {
    set escaped [string map [list "\\" "\\\\" "\"" "\\\"" "\t" "\\t" "\r" "\\r"] $line]
    puts "    \"$escaped\\n\","
}
puts {    NULL}
puts "};"
