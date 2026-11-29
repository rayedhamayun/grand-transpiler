// Compares every translation of tests/programs with its checked-in output, so
// readability changes show up in review. To accept new output, run the tests
// with GRAND_UPDATE_GOLDEN=1 and review the diff.

#include "grand/Core/Transpiler.h"

#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace grand;

namespace {

std::string readFile(const fs::path &path) {
  std::ifstream file(path, std::ios::binary);
  std::stringstream buffer;
  buffer << file.rdbuf();
  return buffer.str();
}

std::vector<fs::path> programs() {
  std::vector<fs::path> found;
  for (const auto &entry : fs::directory_iterator(GRAND_PROGRAMS_DIR))
    if (entry.is_directory())
      found.push_back(entry.path());
  return found;
}

TEST(GoldenTest, AllTranslationsMatch) {
  bool update = std::getenv("GRAND_UPDATE_GOLDEN") != nullptr;
  ASSERT_FALSE(programs().empty());

  for (const fs::path &program : programs()) {
    for (const LanguagePlugin *from : allLanguages()) {
      for (const LanguagePlugin *to : allLanguages()) {
        fs::path source = program / ("Prog." + from->extensions()[0]);
        fs::path golden = program / "golden" /
                          (from->extensions()[0] + "_to_" + to->extensions()[0] + ".txt");
        SCOPED_TRACE(golden.string());

        TranspileRequest request;
        request.source = readFile(source);
        request.fileName = source.string();
        request.from = from;
        request.to = to;
        request.options.className = "Prog";
        Diagnostics diagnostics;
        std::string result = transpile(request, diagnostics);
        for (const Diagnostic &diagnostic : diagnostics.all())
          if (diagnostic.severity == Diagnostic::Severity::Error)
            ADD_FAILURE() << diagnostic.format(source.string());

        if (update) {
          fs::create_directories(golden.parent_path());
          std::ofstream(golden, std::ios::binary) << result;
          continue;
        }
        ASSERT_TRUE(fs::exists(golden)) << "run with GRAND_UPDATE_GOLDEN=1 to create it";
        EXPECT_EQ(readFile(golden), result);
      }
    }
  }
}

// The three versions of a dynamic program are the same program: each declares
// every function and method the TypeScript version declares, rather than
// printing precomputed results. (Other programs may differ on purpose: Java
// and C# overload `sum` where TypeScript needs `sum2` and `sum3`.)
TEST(GoldenTest, VersionsKeepTheSameFunctions) {
  // A line that declares a function, `function f(...)`, or a method,
  // `static f(...): T {`.
  const std::regex declaration(
      R"(^\s*(?:export\s+)?(?:function\s+(\w+)|(?:(?:static|override|abstract)\s+)*(\w+)\s*\([^)]*\)\s*(?::\s*[\w|\s]+)?\{))");
  for (const fs::path &program : programs()) {
    if (program.filename().string().rfind("dyn", 0) != 0)
      continue;
    std::stringstream ts(readFile(program / "Prog.ts"));
    std::set<std::string> names;
    std::string line;
    std::smatch match;
    while (std::getline(ts, line)) {
      if (!std::regex_search(line, match, declaration))
        continue;
      std::string name = match[1].matched ? match[1].str() : match[2].str();
      if (name != "if" && name != "while" && name != "for" && name != "constructor" &&
          name != "run" && name != "switch")
        names.insert(name);
    }
    for (const char *extension : {"java", "cs"}) {
      std::string other = readFile(program / (std::string("Prog.") + extension));
      for (const std::string &name : names)
        // C# writes method names in PascalCase.
        EXPECT_TRUE(std::regex_search(
            other, std::regex("\\b" + name + "\\s*\\(", std::regex::icase)))
            << program.filename().string() << "/Prog." << extension << " has no '" << name
            << "', which Prog.ts declares";
    }
  }
}

} // namespace
