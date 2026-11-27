add_executable(grandc main.cpp)
target_link_libraries(grandc PRIVATE GrandLanguages GrandPost)
grand_copy_runtime_dlls(grandc)
