// A language without overloads, such as TypeScript, needs a distinct name for
// each function. The first of a group keeps the source name and the others
// append their parameter types: `f(int)`, `f(String)` become `f`, `fString`.

#include "grand/Lowerings/IRHelpers.h"
#include "grand/Lowerings/Lowerings.h"

#include "llvm/ADT/DenseMap.h"

#include <map>

using namespace mlir;
using namespace grand;

namespace {

std::string withParameterTypes(const std::string &name, FuncOp func) {
  std::string out = name;
  for (Type type : func.getArgumentTypes())
    out += typeSuffix(type);
  return out;
}

void renameModuleFunctions(ModuleOp module, Diagnostics &diagnostics) {
  std::set<std::string> taken;
  for (ClassOp cls : module.getOps<ClassOp>())
    taken.insert(cls.getSymName().str());
  for (GlobalOp global : module.getOps<GlobalOp>())
    taken.insert(global.getSymName().str());
  for (FuncOp func : module.getOps<FuncOp>())
    taken.insert(sourceNameOf(func));

  std::map<std::string, unsigned> seen;
  for (FuncOp func : module.getOps<FuncOp>()) {
    if (func.getEntry())
      continue;
    std::string source = sourceNameOf(func);
    if (seen[source]++ == 0)
      continue;
    std::string name = uniqueName(withParameterTypes(source, func), taken);
    taken.insert(name);
    func.setSourceName(name);
    diagnostics.warning("'" + source + "' is emitted as '" + name +
                        "'; update any driver code that refers to it");
  }
}

// Base classes first. An override takes the name of the method it overrides,
// so overriding survives the renaming.
void renameMethods(ModuleOp module, Diagnostics &diagnostics) {
  // Found before renaming, which changes the names overriding is judged by.
  llvm::DenseMap<Operation *, FuncOp> overrides;
  std::map<Operation *, std::string> original;
  for (ClassOp cls : module.getOps<ClassOp>())
    for (FuncOp func : cls.getOps<FuncOp>()) {
      original[func] = sourceNameOf(func);
      if (FuncOp base = overriddenMethod(cls, func))
        overrides[func] = base;
    }

  for (ClassOp cls : classesBaseFirst(module)) {
    // Names already used by methods of the class and its bases, as written.
    std::set<std::string> methodNames;
    // Every name a new one must avoid, as now printed.
    std::set<std::string> taken = {cls.getSymName().str(), "constructor"};
    auto note = [&](ClassOp owner, bool inherited) {
      for (Operation &op : owner.getMembers().front()) {
        if (auto func = dyn_cast<FuncOp>(op)) {
          if (func.getCtor())
            continue;
          if (inherited)
            methodNames.insert(original[func]);
          taken.insert(sourceNameOf(func));
        } else if (auto symbol = op.getAttrOfType<StringAttr>(SymbolTable::getSymbolAttrName())) {
          taken.insert(symbol.str());
        }
      }
    };
    for (ClassOp base = cls.getBaseClass(); base; base = base.getBaseClass())
      note(base, /*inherited=*/true);
    note(cls, /*inherited=*/false);

    for (FuncOp func : cls.getOps<FuncOp>()) {
      if (func.getCtor())
        continue;
      std::string source = original[func];
      std::string name;
      if (FuncOp base = overrides.lookup(func)) {
        name = sourceNameOf(base);
      } else if (!methodNames.insert(source).second) {
        name = uniqueName(withParameterTypes(source, func), taken);
        taken.insert(name);
      } else {
        continue;
      }
      if (name == source)
        continue;
      func.setSourceName(name);
      diagnostics.warning("'" + cls.getSymName().str() + "." + source + "' is emitted as '" +
                          name + "'");
    }
  }
}

LogicalResult renameOverloads(ModuleOp module, const LoweringContext &, Diagnostics &diagnostics) {
  renameModuleFunctions(module, diagnostics);
  renameMethods(module, diagnostics);
  return success();
}

} // namespace

Lowering grand::renameOverloadsLowering() {
  return {"rename-overloads",
          "gives each overload of a function or method its own name",
          {Feature::FunctionOverloads},
          {},
          1,
          renameOverloads};
}
