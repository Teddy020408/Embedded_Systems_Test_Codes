file(READ "${INPUT_FILE}" HTML_CONTENT)
# Escape backslashes en dubbele quotes voor geldige C-syntax
string(REPLACE "\\" "\\\\" HTML_CONTENT "${HTML_CONTENT}")
string(REPLACE "\"" "\\\"" HTML_CONTENT "${HTML_CONTENT}")
string(REPLACE "\r" "" HTML_CONTENT "${HTML_CONTENT}")
string(REPLACE "\n" "\\n\"\n\"" HTML_CONTENT "${HTML_CONTENT}")

file(WRITE "${OUTPUT_FILE}" "const char INDEX_HTML[] = \"${HTML_CONTENT}\";\n")
