# Copies the DLLs an executable needs from the toolchain's bin directory next
# to it, so it runs from any terminal without that directory on PATH. Windows
# looks in the executable's own directory first, which also keeps other copies
# on PATH (such as Git's /mingw64) from being loaded instead.
#
#   cmake -DEXECUTABLE=<exe> -DSEARCH_DIR=<toolchain bin> -P CopyRuntimeDlls.cmake

file(GET_RUNTIME_DEPENDENCIES
  EXECUTABLES "${EXECUTABLE}"
  DIRECTORIES "${SEARCH_DIR}"
  RESOLVED_DEPENDENCIES_VAR resolved
  UNRESOLVED_DEPENDENCIES_VAR unresolved
  PRE_EXCLUDE_REGEXES "^api-ms-" "^ext-ms-"
  POST_INCLUDE_REGEXES "^${SEARCH_DIR}"
  POST_EXCLUDE_REGEXES ".*")

get_filename_component(target_dir "${EXECUTABLE}" DIRECTORY)
foreach(dll IN LISTS resolved)
  file(COPY "${dll}" DESTINATION "${target_dir}")
endforeach()
