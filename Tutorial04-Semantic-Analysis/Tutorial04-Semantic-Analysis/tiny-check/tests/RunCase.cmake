# Runs one test case. ctest calls it as:
#   cmake -DEXE=<program> -DDIR=<folder> -DCASE=<name> -DCODE=<exit code>
#         -DARGS=<options> -P RunCase.cmake
#
# It runs "<program> <options> <name>.tiny" inside <folder> and compares:
#   - standard output with <name>.out   (a missing file means "no output")
#   - standard error  with <name>.err   (a missing file means "no output")
#   - the exit code   with CODE
separate_arguments(args UNIX_COMMAND "${ARGS}")
execute_process(
    COMMAND "${EXE}" ${args} "${CASE}.tiny"
    WORKING_DIRECTORY "${DIR}"
    RESULT_VARIABLE got_code
    OUTPUT_VARIABLE got_out
    ERROR_VARIABLE got_err
    TIMEOUT 10)

function(read_expected extension result)
    set(text "")
    if(EXISTS "${DIR}/${CASE}.${extension}")
        file(READ "${DIR}/${CASE}.${extension}" text)
    endif()
    string(REPLACE "\r\n" "\n" text "${text}")
    set(${result} "${text}" PARENT_SCOPE)
endfunction()

read_expected(out want_out)
read_expected(err want_err)
string(REPLACE "\r\n" "\n" got_out "${got_out}")
string(REPLACE "\r\n" "\n" got_err "${got_err}")

set(failed FALSE)
if(NOT "${got_code}" STREQUAL "${CODE}")
    message("exit code: expected ${CODE}, got ${got_code}")
    set(failed TRUE)
endif()
if(NOT "${got_out}" STREQUAL "${want_out}")
    message("stdout is different.\n"
            "--- expected stdout ---\n${want_out}"
            "--- actual stdout -----\n${got_out}"
            "-----------------------")
    set(failed TRUE)
endif()
if(NOT "${got_err}" STREQUAL "${want_err}")
    message("stderr is different.\n"
            "--- expected stderr ---\n${want_err}"
            "--- actual stderr -----\n${got_err}"
            "-----------------------")
    set(failed TRUE)
endif()
if(failed)
    message(FATAL_ERROR "FAILED: ${CASE}.tiny (run from ${DIR} with options '${ARGS}')")
endif()
