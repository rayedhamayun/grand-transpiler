#include "grand/Core/Transpiler.h"

#include "grand/Dialect/GrandDialect.h"

#include "mlir/IR/Builders.h"
#include "llvm/ADT/StringMap.h"
#include "llvm/ADT/StringSet.h"

#include <map>
#include <set>
#include <string>

using namespace mlir;
using namespace grand;

namespace {

// True if control never reaches the op after `op`.
bool alwaysExits(Operation *op);

bool blockAlwaysExits(Region &region) {
  if (region.empty())
    return false;
  for (Operation &op : region.front())
    if (alwaysExits(&op))
      return true;
  return false;
}

bool containsBreak(Region &region) {
  bool found = false;
  region.walk<WalkOrder::PreOrder>([&](Operation *op) {
    if (isa<WhileOp, DoWhileOp, ForOp>(op))
      return WalkResult::skip();
    if (isa<BreakOp>(op)) {
      found = true;
      return WalkResult::interrupt();
    }
    return WalkResult::advance();
  });
  return found;
}

bool isLiteralTrue(Region &region) {
  if (region.empty() || region.front().empty())
    return false;
  auto result = dyn_cast<RegionResultOp>(region.front().back());
  if (!result)
    return false;
  auto literal = result.getValue().getDefiningOp<BoolLitOp>();
  return literal && literal.getValue();
}

bool alwaysExits(Operation *op) {
  if (isa<ReturnOp, BreakOp, ContinueOp>(op))
    return true;
  if (auto ifOp = dyn_cast<IfOp>(op))
    return blockAlwaysExits(ifOp.getThenRegion()) && blockAlwaysExits(ifOp.getElseRegion());
  if (auto loop = dyn_cast<WhileOp>(op))
    return isLiteralTrue(loop.getCondRegion()) && !containsBreak(loop.getBodyRegion());
  if (auto forOp = dyn_cast<ForOp>(op)) {
    ForLoopOp loop = forOp.getLoop();
    bool forever = loop.getCondRegion().empty() || loop.getCondRegion().front().empty() ||
                   isLiteralTrue(loop.getCondRegion());
    return forever && !containsBreak(loop.getBodyRegion());
  }
  return false;
}

// Java rejects statements after a jump, and the others warn.
void removeUnreachableCode(ModuleOp module) {
  module.walk([](Block *block) {
    Operation *firstDead = nullptr;
    for (Operation &op : *block)
      if (alwaysExits(&op)) {
        firstDead = op.getNextNode();
        break;
      }
    while (firstDead) {
      Operation *next = firstDead->getNextNode();
      firstDead->dropAllUses();
      firstDead->erase();
      firstDead = next;
    }
  });
}

bool isDiscardable(Operation *op) {
  return isa<AddOp, SubOp, MulOp, DivOp, RemOp, NegOp, BitAndOp, BitOrOp, BitXorOp, BitNotOp,
             ShlOp, ShrOp, UShrOp, CmpOp, NotOp, IntLitOp, BoolLitOp, StrLitOp, StrConcatOp,
             StrLenOp, StrEqOp, ToStringOp, LoadOp, GlobalRefOp, ThisOp, NullLitOp,
             FieldRefOp>(op);
}

// `a + b;` is legal in TypeScript but not Java or C#. Operands that have side
// effects stay behind as statements.
void removeDiscardedExpressions(ModuleOp module) {
  bool changed = true;
  while (changed) {
    changed = false;
    SmallVector<Operation *> dead;
    module.walk([&](Operation *op) {
      if (isDiscardable(op) && op->use_empty())
        dead.push_back(op);
    });
    for (Operation *op : dead) {
      op->erase();
      changed = true;
    }
  }
}

std::string legalName(const std::string &name, const TargetProfile &target) {
  if (!target.reservedWords.count(name))
    return name;
  return target.reservedEscapePrefix.empty() ? name + "_" : target.reservedEscapePrefix + name;
}

std::string uniqueName(const std::string &base, const std::set<std::string> &taken) {
  if (!taken.count(base))
    return base;
  for (unsigned i = 2;; ++i) {
    std::string candidate = base + "_" + std::to_string(i);
    if (!taken.count(candidate))
      return candidate;
  }
}

std::string typeSuffix(Type type) {
  if (isa<IntType>(type))
    return "Int";
  if (isa<BoolType>(type))
    return "Bool";
  if (auto cls = dyn_cast<ClassType>(type))
    return cls.getClassName().str();
  return "String";
}

// Assigns names to locals. `visible` holds every enclosing name.
void nameLocals(Block &block, std::set<std::string> visible, const TargetProfile &target);

void nameRegions(Operation &op, const std::set<std::string> &visible,
                 const TargetProfile &target) {
  for (Region &region : op.getRegions())
    if (!region.empty())
      nameLocals(region.front(), visible, target);
}

void nameLocals(Block &block, std::set<std::string> visible, const TargetProfile &target) {
  std::set<std::string> declaredHere;
  // C# also rejects an inner name that a later outer declaration reuses.
  std::set<std::string> inBlock;
  for (Operation &op : block)
    if (auto var = dyn_cast<VarOp>(op))
      inBlock.insert(legalName(var.getName().str(), target));
  for (Operation &op : block) {
    if (auto var = dyn_cast<VarOp>(op)) {
      std::string name = legalName(var.getName().str(), target);
      const std::set<std::string> &taken = target.allowsLocalShadowing ? declaredHere : visible;
      name = uniqueName(name, taken);
      var->setAttr(kEmitNameAttr, StringAttr::get(op.getContext(), name));
      visible.insert(name);
      declaredHere.insert(name);
    }
    if (target.allowsLocalShadowing) {
      nameRegions(op, visible, target);
    } else {
      std::set<std::string> nested = visible;
      nested.insert(inBlock.begin(), inBlock.end());
      nameRegions(op, nested, target);
    }
  }
}

// Names the fields and methods of one class. Constructors take the class's name.
void assignMemberNames(ClassOp cls, const std::string &className, const TargetProfile &target,
                       Diagnostics &diagnostics, const std::set<std::string> &reserved) {
  MLIRContext *context = cls.getContext();
  // C# rejects a member named after its class, and TypeScript reserves
  // `constructor`.
  std::set<std::string> fieldNames = reserved;
  fieldNames.insert(className);
  fieldNames.insert("constructor");
  std::set<std::string> methodNames = fieldNames;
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
  // Java keeps fields and methods apart; C# and TypeScript do not.
  if (!target.separateFieldAndMethodNames)
    methodNames.insert(fieldNames.begin(), fieldNames.end());

  // Overloads share a name when the target has overloads.
  std::map<std::string, std::string> overloadNames;
  for (FuncOp func : cls.getOps<FuncOp>()) {
    if (func.getCtor())
      continue;
    std::string source =
        func.getSourceName() ? func.getSourceName()->str() : func.getSymName().str();
    auto previous = overloadNames.find(source);
    if (previous != overloadNames.end() && target.allowsOverloads) {
      rename(func, source, previous->second, methodNames);
      continue;
    }
    std::string name = legalName(source, target);
    if (previous != overloadNames.end()) {
      name = source;
      for (Type type : func.getArgumentTypes())
        name += typeSuffix(type);
    }
    name = uniqueName(name, methodNames);
    if (previous == overloadNames.end())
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

  // Overloads share a name in their source, so they stay together when the
  // target has overloads. Entry functions are named by the emitter.
  llvm::StringMap<unsigned> seen;
  for (FuncOp func : module.getOps<FuncOp>()) {
    if (func.getEntry())
      continue;
    std::string source =
        func.getSourceName() ? func.getSourceName()->str() : func.getSymName().str();
    std::string name = legalName(source, target);
    bool overload = seen[source]++ != 0;
    if (overload && !target.allowsOverloads) {
      name = source;
      for (Type type : func.getArgumentTypes())
        name += typeSuffix(type);
      name = uniqueName(name, taken);
    }
    rename(func, source, name);
  }

  // The merged class shares the wrapper with the module's functions and globals.
  for (ClassOp cls : module.getOps<ClassOp>())
    assignMemberNames(cls, cast<StringAttr>(cls->getAttr(kEmitNameAttr)).str(), target,
                      diagnostics, cls == merged ? taken : std::set<std::string>());

  for (ClassOp cls : module.getOps<ClassOp>())
    for (FuncOp func : cls.getOps<FuncOp>())
      if (!func.getBody().empty())
        nameLocals(func.getBody().front(), {}, target);

  for (FuncOp func : module.getOps<FuncOp>()) {
    if (func.getBody().empty())
      continue;
    std::set<std::string> visible;
    // A top-level entry body shares its scope with the module's declarations.
    if (func.getEntry() && target.entryIsTopLevel)
      visible = taken;
    if (func.getEntry() && target.entryIsTopLevel) {
      TargetProfile strict = target;
      strict.allowsLocalShadowing = false;
      nameLocals(func.getBody().front(), visible, strict);
    } else {
      nameLocals(func.getBody().front(), visible, target);
    }
  }
}

void warnAboutIntegerModel(ModuleOp module, const TargetProfile &target,
                           Diagnostics &diagnostics) {
  auto source = module->getAttrOfType<StringAttr>(kSourceLanguageAttr);
  if (!source)
    return;
  bool sourceIsDoubles = source.getValue() == "typescript";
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

// A language without overloads, such as TypeScript, has one constructor per
// class. Merging several into one is not attempted.
void rejectConstructorOverloads(ModuleOp module, const TargetProfile &target,
                                Diagnostics &diagnostics) {
  if (target.allowsOverloads)
    return;
  for (ClassOp cls : module.getOps<ClassOp>()) {
    unsigned count = 0;
    for (FuncOp func : cls.getOps<FuncOp>())
      count += func.getCtor() ? 1 : 0;
    if (count < 2)
      continue;
    unsigned line = 0, column = 0;
    if (auto location = dyn_cast<FileLineColLoc>(cls.getLoc())) {
      line = location.getLine();
      column = location.getColumn();
    }
    diagnostics.error("class '" + cls.getSymName().str() + "' has " + std::to_string(count) +
                          " constructors, but the target language allows only one per class",
                      line, column);
  }
}

} // namespace

void grand::legalizeForTarget(ModuleOp module, const TargetProfile &target,
                              Diagnostics &diagnostics, const EmitOptions &options) {
  rejectConstructorOverloads(module, target, diagnostics);
  removeUnreachableCode(module);
  removeDiscardedExpressions(module);
  warnAboutIntegerModel(module, target, diagnostics);
  assignNames(module, target, diagnostics, wrapperClassName(module, options));

  module.walk([&](FuncOp func) {
    if (func.getEntry() && func->hasAttr(kTopLevelAttr) && !target.entryIsTopLevel)
      diagnostics.warning("top-level statements became a main function; a driver must call "
                          "it for them to run");
  });
}
