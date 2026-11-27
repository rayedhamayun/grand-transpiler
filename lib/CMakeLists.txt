add_subdirectory(Dialect)

add_library(GrandCore STATIC
  Core/Diagnostics.cpp
  Core/Transpiler.cpp
  Features/Features.cpp
  Features/Planner.cpp
  Lowerings/Cleanup.cpp
  Lowerings/InferDynamicTypes.cpp
  Lowerings/IRHelpers.cpp
  Lowerings/NameClashes.cpp
  Lowerings/Registry.cpp
  Lowerings/RenameOverloads.cpp
  Lowerings/TopLevelToMain.cpp
  Lowerings/UnionToTaggedClass.cpp
  Passes/Legalize.cpp
  Emit/CLikeEmitter.cpp
  Import/CStyleImporter.cpp)
add_dependencies(GrandCore GrandIncGen)
target_link_libraries(GrandCore PUBLIC GrandDialect tree-sitter)

# The LLM pass after translation, which calls the Claude API over libcurl.
find_package(CURL REQUIRED)
add_library(GrandPost STATIC
  Post/AnthropicClient.cpp
  Post/IdiomPass.cpp)
target_link_libraries(GrandPost PUBLIC GrandCore CURL::libcurl)
