# tiny_test(<step> <name> <exit code> [options...])
# Runs tiny-check [options] cases/<step>/<name>.tiny and compares the result
# with <name>.out (stdout), <name>.err (stderr) and the exit code.
# Every test gets the label <step>, so "ctest -L step2" runs only Step 2.
function(tiny_test step name code)
    string(JOIN " " options ${ARGN})
    add_test(NAME ${step}_${name}
        COMMAND ${CMAKE_COMMAND}
            -DEXE=$<TARGET_FILE:tiny-check>
            -DDIR=${CMAKE_CURRENT_SOURCE_DIR}/cases/${step}
            -DCASE=${name}
            -DCODE=${code}
            "-DARGS=${options}"
            -P ${CMAKE_CURRENT_SOURCE_DIR}/RunCase.cmake)
    set_tests_properties(${step}_${name} PROPERTIES LABELS ${step} TIMEOUT 20)
endfunction()

# Step 1: a first visitor
tiny_test(step1 uses        0 --uses)
tiny_test(step1 uses_nested 0 --uses)

# Step 2: symbols, type inference and decorations
tiny_test(step2 types_literals 0 --types)
tiny_test(step2 infer          0 --types)
tiny_test(step2 undeclared     2)
tiny_test(step2 self_init      2)
tiny_test(step2 redeclare      2)
tiny_test(step2 assign         2)
tiny_test(step2 cascade        2)

# Step 3: from a typing rule to code
tiny_test(step3 cond_ok     0 --types)
tiny_test(step3 cond_errors 2)
tiny_test(step3 cond_error_type 2 --types)

# Step 4: an inherited attribute
tiny_test(step4 break_ok  0)
tiny_test(step4 break_bad 2)
