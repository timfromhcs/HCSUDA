# Generates a C++ translation unit embedding Studio HTML, CSS, and JS assets.
# Inputs: HTML_INPUT, CSS_INPUT, JS_INPUT, OUTPUT.

function(hcs_hex_array var_name file_path out_decl out_def)
    file(READ "${file_path}" hex_content HEX)
    string(LENGTH "${hex_content}" hex_len)
    math(EXPR byte_count "${hex_len} / 2")
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${hex_content}")
    if(byte_count EQUAL 0)
        set(bytes "0x00,")
    endif()
    set(${out_decl}
        "extern const unsigned char ${var_name}[];\nextern const unsigned int ${var_name}_len;\n"
        PARENT_SCOPE)
    set(${out_def}
        "extern const unsigned char ${var_name}[] = {${bytes}};\nextern const unsigned int ${var_name}_len = ${byte_count}u;\n"
        PARENT_SCOPE)
endfunction()

hcs_hex_array(hcs_studio_html "${HTML_INPUT}" d1 f1)
hcs_hex_array(hcs_studio_css "${CSS_INPUT}" d2 f2)
hcs_hex_array(hcs_studio_js "${JS_INPUT}" d3 f3)

file(WRITE "${OUTPUT}"
"/* Generated automatically by cmake/embed_studio_ui.cmake. Do not edit. */\n"
"#include <cstddef>\n"
"${d1}${d2}${d3}${f1}${f2}${f3}")
