# Generates fw_version.h from the current git state.
# Runs on every build; rewrites the file only when the content changes,
# so unchanged versions do not trigger recompilation.

execute_process(
    COMMAND git describe --always --dirty --abbrev=8
    WORKING_DIRECTORY ${SRC_DIR}
    OUTPUT_VARIABLE GIT_DESC
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
    RESULT_VARIABLE GIT_RESULT)
if(NOT GIT_RESULT EQUAL 0)
    set(GIT_DESC "unknown")
endif()

set(CONTENT "#ifndef FW_VERSION_H
#define FW_VERSION_H
#define FW_VERSION \"${FW_VERSION}\"
#define FW_GIT_DESC \"${GIT_DESC}\"
#define FW_BUILD_TYPE \"${BUILD_TYPE}\"
#endif
")

if(EXISTS ${OUT})
    file(READ ${OUT} OLD_CONTENT)
endif()
if(NOT "${OLD_CONTENT}" STREQUAL "${CONTENT}")
    file(WRITE ${OUT} "${CONTENT}")
endif()