// Names some languages let a program reuse and others do not:
//
// - local-shadowing: a local declared in a nested block with the name of a
//   local of an enclosing block, before or after it. TypeScript allows it;
//   Java and C# reject it.
// - shared-member-names: a field and a method of one class (or of its bases)
//   with one name. Java allows it; C# and TypeScript do not.
//
// Each lowering renames the second declaration, so the detector and the
// lowering share the analysis that finds them.

#include "grand/Lowerings/IRHelpers.h"
#include "grand/Lowerings/Lowerings.h"

#include <utility>
#include <vector>

using namespace mlir;
using namespace grand;

namespace {

//===----------------------------------------------------------------------===//
// Local shadowing
//===----------------------------------------------------------------------===//

using LocalRenames = std::vector<std::pair<VarOp, std::string>>;

// `visible` holds the names of the enclosing blocks' locals, including those
// declared after the nested block, which C# also rejects.
void findShadowing(Block &block, std::set<std::string> visible, LocalRenames &renames) {
  std::set<std::string> inBlock;
  for (Operation &op : block)
    if (auto var = dyn_cast<VarOp>(op))
      inBlock.insert(var.getName().str());
  for (Operation &op : block) {
    if (auto var = dyn_cast<VarOp>(op)) {
      std::string name = var.getName().str();
      std::string unique = uniqueName(name, visible);
      if (unique != name)
        renames.push_back({var, unique});
      visible.insert(unique);
    }
    std::set<std::string> nested = visible;
    nested.insert(inBlock.begin(), inBlock.end());
    for (Region &region : op.getRegions())
      if (!region.empty())
        findShadowing(region.front(), nested, renames);
  }
}

LocalRenames shadowingRenames(ModuleOp module) {
  LocalRenames renames;
  module.walk([&](FuncOp func) {
    if (!func.getBody().empty())
      findShadowing(func.getBody().front(), {}, renames);
  });
  return renames;
}

LogicalResult renameShadowedLocals(ModuleOp module, const LoweringContext &, Diagnostics &) {
  for (auto &[var, name] : shadowingRenames(module))
    var.setName(name);
  return success();
}

//===----------------------------------------------------------------------===//
// Fields and methods that share a name
//===----------------------------------------------------------------------===//

// The field names and method names of a class and its bases.
void memberNames(ClassOp cls, std::set<std::string> &fields, std::set<std::string> &methods) {
  for (; cls; cls = cls.getBaseClass())
    for (Operation &op : cls.getMembers().front()) {
      if (auto func = dyn_cast<FuncOp>(op)) {
        if (!func.getCtor())
          methods.insert(sourceNameOf(func));
      } else if (auto symbol = op.getAttrOfType<StringAttr>(SymbolTable::getSymbolAttrName())) {
        fields.insert(symbol.str());
      }
    }
}

// A class and a name that is both a field and a method in it, if any.
std::optional<std::pair<ClassOp, std::string>> findSharedName(ModuleOp module) {
  for (ClassOp cls : classesBaseFirst(module)) {
    std::set<std::string> fields, methods;
    memberNames(cls, fields, methods);
    for (const std::string &name : methods)
      if (fields.count(name))
        return std::make_pair(cls, name);
  }
  return std::nullopt;
}

// Renames every method called `name` in the hierarchy of `cls`, so overloads
// stay together and overrides keep overriding.
LogicalResult renameSharedMemberNames(ModuleOp module, const LoweringContext &,
                                      Diagnostics &diagnostics) {
  for (unsigned guard = 0; guard < 1000; ++guard) {
    auto shared = findSharedName(module);
    if (!shared)
      return success();
    auto [cls, name] = *shared;
    ClassOp root = cls;
    while (root.getBaseClass())
      root = root.getBaseClass();

    std::set<std::string> taken;
    for (ClassOp other : module.getOps<ClassOp>())
      memberNames(other, taken, taken);
    std::string renamed = uniqueName(name, taken);
    for (ClassOp other : module.getOps<ClassOp>()) {
      if (!other.isSubclassOf(root))
        continue;
      for (FuncOp func : other.getOps<FuncOp>())
        if (!func.getCtor() && sourceNameOf(func) == name) {
          func.setSourceName(renamed);
          diagnostics.warning("'" + other.getSymName().str() + "." + name + "' is emitted as '" +
                              renamed + "'");
        }
    }
  }
  return failure();
}

} // namespace

bool grand::hasLocalShadowing(ModuleOp module) { return !shadowingRenames(module).empty(); }

bool grand::hasSharedMemberNames(ModuleOp module) { return findSharedName(module).has_value(); }

Lowering grand::renameShadowedLocalsLowering() {
  return {"rename-shadowed-locals",
          "renames a local that reuses the name of a local in an enclosing block",
          {Feature::LocalShadowing},
          {},
          1,
          renameShadowedLocals};
}

Lowering grand::renameSharedMemberNamesLowering() {
  return {"rename-shared-member-names",
          "renames a method that shares its name with a field of its class",
          {Feature::SharedMemberNames},
          {},
          1,
          renameSharedMemberNames};
}
