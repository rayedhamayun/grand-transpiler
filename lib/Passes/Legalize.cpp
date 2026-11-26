#include "grand/Core/Transpiler.h"

#include "grand/Dialect/GrandDialect.h"
#include "grand/Lowerings/IRHelpers.h"

#include "mlir/IR/Builders.h"
#include "llvm/ADT/StringMap.h"
#include "llvm/ADT/StringSet.h"

#include <map>
#include <set>
#include <string>

using namespace mlir;
using namespace grand;

namespace {

std::string legalName(const std::string &name, const TargetProfile &target) {
  if (!target.reservedWords.count(name))
    return name;
  return target.reservedEscapePrefix.empty() ? name + "_" : target.reservedEscapePrefix + name;
}

// Assigns names to locals. `visible` holds every enclosing name. Where the
// target forbids shadowing, rename-shadowed-locals has already renamed
// clashing locals; this only resolves clashes that escaping reserved words
// creates.
void nameLocals(Block &block, std::set<std::string> visible, const TargetProfile &target,
                bool shadowing);

void nameRegions(Operation &op, const std::set<std::string> &visible,
                 const TargetProfile &target, bool shadowing) {
  for (Region &region : op.getRegions())
    if (!region.empty())
      nameLocals(region.front(), visible, target, shadowing);
}

void nameLocals(Block &block, std::set<std::string> visible, const TargetProfile &target,
                bool shadowing) {
  std::set<std::string> declaredHere;
  // C# also rejects an inner name that a later outer declaration reuses.
  std::set<std::string> inBlock;
  for (Operation &op : block)
    if (auto var = dyn_cast<VarOp>(op))
      inBlock.insert(legalName(var.getName().str(), target));
  for (Operation &op : block) {
    if (auto var = dyn_cast<VarOp>(op)) {
      std::string name = legalName(var.getName().str(), target);
      const std::set<std::string> &taken = shadowing ? declaredHere : visible;
      name = uniqueName(name, taken);
      var->setAttr(kEmitNameAttr, StringAttr::get(op.getContext(), name));
      visible.insert(name);
      declaredHere.insert(name);
    }
    if (shadowing) {
      nameRegions(op, visible, target, shadowing);
    } else {
      std::set<std::string> nested = visible;
      nested.insert(inBlock.begin(), inBlock.end());
      nameRegions(op, nested, target, shadowing);
    }
  }
}

void markOverrides(ModuleOp module) {
  for (ClassOp cls : classesBaseFirst(module))
    for (FuncOp func : cls.getOps<FuncOp>())
      if (FuncOp base = overriddenMethod(cls, func)) {
        func->setAttr(kOverridesAttr, UnitAttr::get(module.getContext()));
        base->setAttr(kOverriddenAttr, UnitAttr::get(module.getContext()));
      }
}

// Names a class's members already hold, by kind, so a derived class can avoid
// or share them.
struct InheritedNames {
  std::set<std::string> fields;
  // Source name of each method to its printed name.
  std::map<std::string, std::string> methods;
};

InheritedNames inheritedNames(ClassOp cls) {
  InheritedNames names;
  for (ClassOp base = cls.getBaseClass(); base; base = base.getBaseClass()) {
    for (Operation &op : base.getMembers().front()) {
      auto name = op.getAttrOfType<StringAttr>(kEmitNameAttr);
      if (!name)
        continue;
      if (auto func = dyn_cast<FuncOp>(op))
        names.methods.emplace(sourceNameOf(func), name.str());
      else
        names.fields.insert(name.str());
    }
  }
  return names;
}

// Names the fields and methods of one class. Constructors take the class's
// name. Base classes are named first: an override keeps the name of the
// method it overrides.
void assignMemberNames(ClassOp cls, const std::string &className, const TargetProfile &target,
                       Diagnostics &diagnostics, const std::set<std::string> &reserved) {
  MLIRContext *context = cls.getContext();
  InheritedNames inherited = inheritedNames(cls);
  // C# rejects a member named after its class, and TypeScript reserves
  // `constructor`.
  std::set<std::string> fieldNames = reserved;
  fieldNames.insert(className);
  fieldNames.insert("constructor");
  fieldNames.insert(inherited.fields.begin(), inherited.fields.end());
  std::set<std::string> methodNames = fieldNames;
  // Java keeps fields and methods apart; elsewhere rename-shared-member-names
  // has already separated them, and this resolves what escaping creates.
  bool shared = target.features.contains(Feature::SharedMemberNames);
  for (const auto &method : inherited.methods) {
    methodNames.insert(method.second);
    if (!shared)
      fieldNames.insert(method.second);
  }
  auto rename = [&](Operation *op, const std::string &source, const std::string &name,
                    std::set<std::string> &taken) {
    if (name != source)
      diagnostics.warning("'" + cls.getSymName().str() + "." + source + "' is emitted as '" +
                          name + "'");
    taken.insert(name);
    op->setAttr(kEmitNameAttr, StringAttr::get(context, name));
  };

  for (FieldOp field : cls.getOps<FieldOp>()) {
    std::string source = field.getSymName().str();
    rename(field, source, uniqueName(legalName(source, target), fieldNames), fieldNames);
  }
  for (GlobalOp global : cls.getOps<GlobalOp>()) {
    std::string source = global.getSymName().str();
    rename(global, source, uniqueName(legalName(source, target), fieldNames), fieldNames);
  }
  if (!shared)
    methodNames.insert(fieldNames.begin(), fieldNames.end());

  std::map<std::string, std::string> overloadNames = inherited.methods;
  for (FuncOp func : cls.getOps<FuncOp>()) {
    if (func.getCtor())
      continue;
    std::string source = sourceNameOf(func);
    if (FuncOp base = overriddenMethod(cls, func)) {
      rename(func, source, cast<StringAttr>(base->getAttr(kEmitNameAttr)).str(), methodNames);
      continue;
    }
    // Overloads share a name. Where the target has none, rename-overloads has
    // already given each its own.
    auto previous = overloadNames.find(source);
    if (previous != overloadNames.end()) {
      rename(func, source, previous->second, methodNames);
      continue;
    }
    std::string name = uniqueName(legalName(source, target), methodNames);
    overloadNames[source] = name;
    rename(func, source, name, methodNames);
  }
}

void assignNames(ModuleOp module, const TargetProfile &target, Diagnostics &diagnostics,
                 const std::string &wrapperName) {
  MLIRContext *context = module.getContext();
  std::set<std::string> taken;

  auto rename = [&](Operation *op, const std::string &source, std::string name) {
    if (name != source)
      diagnostics.warning("'" + source + "' is emitted as '" + name +
                          "'; update any driver code that refers to it");
    taken.insert(name);
    op->setAttr(kEmitNameAttr, StringAttr::get(context, name));
  };

  // Classes share the module's namespace, and in Java and C# sit beside the
  // class that wraps the program.
  // A class named like the wrapper is printed as part of it.
  ClassOp merged;
  if (target.wrapsInClass)
    taken.insert(wrapperName);
  for (ClassOp cls : module.getOps<ClassOp>()) {
    std::string source = cls.getSymName().str();
    std::string name = legalName(source, target);
    if (target.wrapsInClass && name == wrapperName && !merged) {
      merged = cls;
      rename(cls, source, name);
      continue;
    }
    rename(cls, source, uniqueName(name, taken));
  }

  for (GlobalOp global : module.getOps<GlobalOp>()) {
    std::string source = global.getSymName().str();
    rename(global, source, legalName(source, target));
  }

  // Overloads share their source name, so they stay together. Entry
  // functions are named by the emitter.
  for (FuncOp func : module.getOps<FuncOp>())
    if (!func.getEntry())
      rename(func, sourceNameOf(func), legalName(sourceNameOf(func), target));

  // The merged class shares the wrapper with the module's functions and globals.
  for (ClassOp cls : classesBaseFirst(module))
    assignMemberNames(cls, cast<StringAttr>(cls->getAttr(kEmitNameAttr)).str(), target,
                      diagnostics, cls == merged ? taken : std::set<std::string>());

  bool shadowing = target.features.contains(Feature::LocalShadowing);
  for (ClassOp cls : module.getOps<ClassOp>())
    for (FuncOp func : cls.getOps<FuncOp>())
      if (!func.getBody().empty())
        nameLocals(func.getBody().front(), {}, target, shadowing);

  // A target that runs top-level statements prints the entry body beside the
  // module's declarations, so it shares their scope and may not shadow them.
  bool topLevel = target.features.contains(Feature::TopLevelStatements);
  for (FuncOp func : module.getOps<FuncOp>()) {
    if (func.getBody().empty())
      continue;
    if (func.getEntry() && topLevel)
      nameLocals(func.getBody().front(), taken, target, /*shadowing=*/false);
    else
      nameLocals(func.getBody().front(), {}, target, shadowing);
  }
}

void warnAboutIntegerModel(ModuleOp module, const TargetProfile &target,
                           Diagnostics &diagnostics) {
  const TargetProfile *source = sourceProfile(module);
  if (!source)
    return;
  bool sourceIsDoubles = source->numbersAreDoubles;
  if (sourceIsDoubles == target.numbersAreDoubles)
    return;
  bool hasArithmetic = false;
  module.walk([&](Operation *op) {
    if (isa<AddOp, SubOp, MulOp, NegOp, ShlOp, IncDecOp, CompoundAssignOp>(op))
      hasArithmetic = true;
  });
  if (!hasArithmetic)
    return;
  diagnostics.warning(sourceIsDoubles
                          ? "numbers are translated as 32-bit integers; values outside that "
                            "range are not preserved"
                          : "translated arithmetic assumes no 32-bit overflow; wrapping is "
                            "not preserved");
}

// C# runs a derived class's field initialisers before the base constructor;
// Java and TypeScript run them after it. A base constructor that calls a
// method could see the difference.
void warnAboutInitialisationOrder(ModuleOp module, const TargetProfile &target,
                                  Diagnostics &diagnostics) {
  const TargetProfile *source = sourceProfile(module);
  if (!source || source->fieldInitBeforeBase == target.fieldInitBeforeBase)
    return;
  for (ClassOp cls : module.getOps<ClassOp>()) {
    bool initialises = false;
    for (FieldOp field : cls.getOps<FieldOp>())
      initialises = initialises || !field.getInit().empty();
    if (!initialises)
      continue;
    bool callsMethod = false;
    for (ClassOp base = cls.getBaseClass(); base; base = base.getBaseClass())
      for (FuncOp func : base.getOps<FuncOp>())
        if (func.getCtor())
          func.walk([&](MethodCallOp) { callsMethod = true; });
    if (callsMethod)
      diagnostics.warning("field initialisers of '" + cls.getSymName().str() +
                          "' run before its base constructor in C# but after it in Java and "
                          "TypeScript; the base constructor calls a method that may see the "
                          "difference");
  }
}

// A dynamic value converted to text prints a bool as the target spells it,
// which may not be how the source spelled it.
void warnAboutDynamicText(ModuleOp module, const TargetProfile &target,
                          Diagnostics &diagnostics) {
  module.walk([&](ToStringOp op) {
    auto style = op.getBoolStyle();
    if (!isa<AnyType>(op.getValue().getType()) || !style || *style == target.boolTextStyle)
      return WalkResult::advance();
    diagnostics.warning(std::string("dynamic values converted to text print a bool as ") +
                        (target.boolTextStyle == "pascal" ? "True" : "true") +
                        " in the target language but as " +
                        (*style == "pascal" ? "True" : "true") + " in the source");
    return WalkResult::interrupt();
  });
}

} // namespace

void grand::legalizeForTarget(ModuleOp module, const TargetProfile &target,
                              Diagnostics &diagnostics, const EmitOptions &options) {
  warnAboutIntegerModel(module, target, diagnostics);
  warnAboutInitialisationOrder(module, target, diagnostics);
  warnAboutDynamicText(module, target, diagnostics);
  markOverrides(module);
  assignNames(module, target, diagnostics, wrapperClassName(module, options));
}
