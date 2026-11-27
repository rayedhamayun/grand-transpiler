#ifndef GRAND_CORE_LANGUAGEPLUGIN_H
#define GRAND_CORE_LANGUAGEPLUGIN_H

#include "grand/Core/Diagnostics.h"
#include "grand/Features/Feature.h"

#include "mlir/IR/BuiltinOps.h"
#include "mlir/IR/MLIRContext.h"
#include "mlir/IR/OwningOpRef.h"

#include <set>
#include <string>
#include <vector>

namespace grand {

// What the shared passes need to know about a language, as the target of a
// translation and as its source.
struct TargetProfile {
  // The grand features the language can express. The planner removes any
  // other feature a program uses before the program is printed.
  FeatureSet features;

  // Naming and printing. These describe how names are spelled, not what a
  // program does.
  std::set<std::string> reservedWords;
  // Prefix used to escape a reserved word (C# `@`); otherwise `_` is appended.
  std::string reservedEscapePrefix;
  // The program's functions are static members of one class (Java, C#), which
  // shares their namespace.
  bool wrapsInClass = false;

  // Meaning. Where a source and a target differ, translation either keeps the
  // source's meaning or warns that it cannot.
  // How a bool converted to text is spelled: `lower` (true) or `pascal` (True).
  std::string boolTextStyle = "lower";
  // How null converted to text is spelled: "null" in TypeScript and Java, ""
  // in C#.
  std::string nullText = "null";
  // Arithmetic and comparisons treat null as 0 (TypeScript). Otherwise null
  // makes arithmetic null and comparisons false (C#'s lifted operators).
  bool nullIsZero = false;
  // Numbers are doubles, so 32-bit integer assumptions must be reported.
  bool numbersAreDoubles = false;
  // Field initialisers run before the base constructor (C#), not after it.
  bool fieldInitBeforeBase = false;
};

// The profile of the language a module was imported from, or null.
const TargetProfile *sourceProfile(mlir::ModuleOp module);

struct ImportOptions {
  // The class that holds the program, when the caller knows it (`--class`).
  // Its static members become the module's functions and globals.
  std::string programClass;
};

// Source text parsed without translating it.
struct SourceCheck {
  // False if the text has a syntax error; `line` and `column` locate the first.
  bool parsed = false;
  unsigned line = 0;
  unsigned column = 0;
  // Every identifier in the text: names of variables, functions, types and
  // members, declared or used.
  std::set<std::string> identifiers;
};

struct EmitOptions {
  // Name of the wrapping class for languages that need one.
  std::string className;
};

// Adding a language means implementing this and listing it in
// languages/Languages.cpp; nothing else needs to change.
class LanguagePlugin {
public:
  virtual ~LanguagePlugin() = default;

  virtual std::string name() const = 0;
  // The name people use, such as "C#".
  virtual std::string displayName() const = 0;
  virtual std::vector<std::string> extensions() const = 0;
  virtual const TargetProfile &profile() const = 0;

  // Returns null after reporting errors to `diagnostics`.
  virtual mlir::OwningOpRef<mlir::ModuleOp>
  importSource(const std::string &source, const std::string &fileName,
               mlir::MLIRContext &context, Diagnostics &diagnostics,
               const ImportOptions &options) const = 0;

  virtual std::string emit(mlir::ModuleOp module, const EmitOptions &options) const = 0;

  // Parses `source` with the language's grammar, without translating it, so
  // code that grand cannot import can still be checked.
  virtual SourceCheck checkSource(const std::string &source) const = 0;
};

const std::vector<const LanguagePlugin *> &allLanguages();
const LanguagePlugin *findLanguage(const std::string &name);
const LanguagePlugin *findLanguageByExtension(const std::string &extension);

} // namespace grand

#endif // GRAND_CORE_LANGUAGEPLUGIN_H
