#include "grand/Post/IdiomPass.h"

#include "grand/Core/Transpiler.h"
#include "grand/Dialect/GrandDialect.h"
#include "grand/Lowerings/IRHelpers.h"

#include "mlir/IR/MLIRContext.h"

using namespace mlir;
using namespace grand;

namespace {

constexpr const char *kSystemPrompt =
    R"(You improve programs that a source-to-source translator produced. The translator is
correct but mechanical: it writes code a person would not, such as helper classes standing in
for features the language has (nullable or union values), redundant parentheses and temporary
variables, needless `final` or `const`, and verbose conditionals.

Rewrite the program as an experienced developer of the language would write it, using its
standard library and idioms. The rewrite must behave exactly as the original does: the same
output for every run, including the exact text printed, and the same order of side effects.
Code outside this file calls it, so keep the names listed in the request, with the same
parameters, results and visibility; any other name is yours to change. Return the whole file.
If the program is already idiomatic, return it unchanged.

In `changes`, list each kind of change you made in one short sentence.)";

llvm::json::Value replySchema() {
  return llvm::json::Object{
      {"type", "object"},
      {"properties",
       llvm::json::Object{
           {"code", llvm::json::Object{{"type", "string"},
                                       {"description", "The complete rewritten file"}}},
           {"changes",
            llvm::json::Object{{"type", "array"},
                               {"items", llvm::json::Object{{"type", "string"}}},
                               {"description", "One sentence per kind of change"}}}}},
      {"required", llvm::json::Array{"code", "changes"}},
      {"additionalProperties", false},
  };
}

std::string joined(const std::set<std::string> &names) {
  std::string out;
  for (const std::string &name : names)
    out += (out.empty() ? "" : ", ") + name;
  return out;
}

struct Rewrite {
  std::string code;
  std::vector<std::string> changes;
};

llvm::Expected<Rewrite> readRewrite(const std::string &reply) {
  llvm::Expected<llvm::json::Value> parsed = llvm::json::parse(reply);
  if (!parsed)
    return parsed.takeError();
  const llvm::json::Object *object = parsed->getAsObject();
  auto code = object ? object->getString("code") : std::nullopt;
  if (!code)
    return llvm::createStringError("the reply has no code");
  Rewrite rewrite;
  rewrite.code = code->str();
  if (!rewrite.code.empty() && rewrite.code.back() != '\n')
    rewrite.code += '\n';
  if (const llvm::json::Array *changes = object->getArray("changes"))
    for (const llvm::json::Value &change : *changes)
      if (auto text = change.getAsString())
        rewrite.changes.push_back(text->str());
  return rewrite;
}

// Why `rewrite` cannot replace the program, or empty if it can.
std::string rejection(const std::string &rewrite, const LanguagePlugin &language,
                      const std::set<std::string> &required) {
  SourceCheck check = language.checkSource(rewrite);
  if (!check.parsed)
    return "it has a syntax error at line " + std::to_string(check.line) + ", column " +
           std::to_string(check.column);
  std::set<std::string> missing;
  for (const std::string &name : required)
    if (!check.identifiers.count(name))
      missing.insert(name);
  if (!missing.empty())
    return "it no longer has " + joined(missing) + ", which code outside the file may call";
  return {};
}

} // namespace

namespace {

OwningOpRef<ModuleOp> importQuietly(const std::string &code, const LanguagePlugin &language,
                                    const std::string &programClass, MLIRContext &context) {
  registerGrandDialect(context);
  Diagnostics ignored;
  ImportOptions options;
  options.programClass = programClass;
  auto module = language.importSource(code, "program", context, ignored, options);
  if (ignored.hasErrors())
    return nullptr;
  return module;
}

void collectPublicNames(ModuleOp module, std::set<std::string> &names) {
  for (Operation &op : *module.getBody()) {
    if (auto func = dyn_cast<FuncOp>(op)) {
      if (!func.getEntry())
        names.insert(sourceNameOf(func));
    } else if (auto global = dyn_cast<GlobalOp>(op)) {
      names.insert(global.getSymName().str());
    } else if (auto cls = dyn_cast<ClassOp>(op)) {
      names.insert(cls.getSymName().str());
      for (Operation &member : cls.getMembers().front()) {
        if (member.hasAttr("access"))
          continue;
        if (auto method = dyn_cast<FuncOp>(member)) {
          if (!method.getCtor())
            names.insert(sourceNameOf(method));
        } else if (auto symbol =
                       member.getAttrOfType<StringAttr>(SymbolTable::getSymbolAttrName())) {
          names.insert(symbol.str());
        }
      }
    }
  }
}

} // namespace

std::set<std::string> grand::publicNames(const std::string &code, const LanguagePlugin &language,
                                         const std::string &programClass) {
  MLIRContext context;
  std::set<std::string> names;
  if (auto module = importQuietly(code, language, programClass, context))
    collectPublicNames(*module, names);
  return names;
}

std::set<std::string> grand::requiredNames(const std::string &translation,
                                           const LanguagePlugin &language,
                                           const EmitOptions &emitOptions,
                                           const std::set<std::string> *sourceNames) {
  MLIRContext context;
  auto module = importQuietly(translation, language, emitOptions.className, context);
  std::set<std::string> names;
  if (!module)
    return names;
  std::set<std::string> all;
  collectPublicNames(*module, all);
  for (const std::string &name : all)
    if (!sourceNames || sourceNames->count(name))
      names.insert(name);
  // Java and C# drivers call the program class, and its entry point.
  if (language.profile().wrapsInClass) {
    names.insert(wrapperClassName(*module, emitOptions));
    bool hasEntry = false;
    for (FuncOp func : module->getOps<FuncOp>())
      hasEntry = hasEntry || func.getEntry();
    if (hasEntry)
      names.insert(language.name() == "csharp" ? "Main" : "main");
  }
  return names;
}

std::string grand::improveIdioms(const std::string &code, const LanguagePlugin &language,
                                 const EmitOptions &emitOptions, LlmClient &client,
                                 const IdiomPassOptions &options, Diagnostics &diagnostics,
                                 const std::set<std::string> *sourceNames) {
  std::set<std::string> required = requiredNames(code, language, emitOptions, sourceNames);
  if (required.empty())
    diagnostics.warning("llm pass: could not find the names other code calls; rewrites are "
                        "only checked for syntax");

  std::string current = code;
  for (unsigned cycle = 1; cycle <= options.cycles; ++cycle) {
    std::string prefix =
        options.cycles > 1 ? "llm pass " + std::to_string(cycle) + ": " : "llm pass: ";
    LlmRequest request;
    request.model = options.model;
    request.effort = options.effort;
    request.system = kSystemPrompt;
    request.schema = replySchema();
    request.user = "Language: " + language.displayName() + "\n\nNames to keep: " +
                   (required.empty() ? std::string("(unknown)") : joined(required)) +
                   "\n\n<program>\n" + current + "</program>";

    llvm::Expected<std::string> reply = client.complete(request);
    if (!reply) {
      diagnostics.warning(prefix + llvm::toString(reply.takeError()) +
                          "; kept the translation as it was");
      break;
    }
    llvm::Expected<Rewrite> rewrite = readRewrite(*reply);
    if (!rewrite) {
      diagnostics.warning(prefix + "the reply is not a rewrite (" +
                          llvm::toString(rewrite.takeError()) + "); kept the translation as it was");
      break;
    }
    if (rewrite->code == current) {
      diagnostics.warning(prefix + "the model made no changes");
      break;
    }
    std::string why = rejection(rewrite->code, language, required);
    if (!why.empty()) {
      diagnostics.warning(prefix + "rejected the rewrite because " + why +
                          "; kept the translation as it was");
      break;
    }
    for (const std::string &change : rewrite->changes)
      diagnostics.warning(prefix + change);
    current = rewrite->code;
  }
  return current;
}
