if {$argc < 1} {
    error "usage: embed_utils.tcl file ?file ...?"
}

fconfigure stdout -encoding utf-8 -translation lf
puts "static const char *const oratclUtilsScript\[\] = {"
foreach file $argv {
    set input [open $file r]
    fconfigure $input -encoding utf-8 -translation auto
    try {
        set lines [split [read $input] \n]
    } finally {
        close $input
    }
    foreach line $lines {
        set escaped [string map [list "\\" "\\\\" "\"" "\\\"" "\t" "\\t" "\r" "\\r"] $line]
        puts "    \"$escaped\\n\","
    }
}
puts {    NULL}
puts "};"
