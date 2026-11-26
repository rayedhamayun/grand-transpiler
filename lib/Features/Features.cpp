#include "grand/Features/Feature.h"

#include "grand/Core/Transpiler.h"
#include "grand/Dialect/GrandDialect.h"
#include "grand/Lowerings/IRHelpers.h"
#include "grand/Lowerings/Lowerings.h"

#include <cassert>
#include <set>

using namespace mlir;
using namespace grand;

std::vector<Feature> FeatureSet::list() const {
  std::vector<Feature> out;
  for (unsigned i = 0; i < unsigned(Feature::Count); ++i)
    if (contains(Feature(i)))
      out.push_back(Feature(i));
  return out;
}

std::string grand::featureNames(FeatureSet features) {
  std::string out;
  for (Feature feature : features.list()) {
    if (!out.empty())
      out += ", ";
    out += featureInfo(feature).name;
  }
  return out.empty() ? "none" : out;
}

namespace {

// True if any value, slot or signature in the module has a type containing T.
template <typename T> bool usesType(ModuleOp module) {
  bool found = false;
  module.walk([&](Operation *op) {
    auto check = [&](Type type) { found = found || containsType<T>(type); };
    for (Type type : op->getResultTypes())
      check(type);
    for (Type type : op->getOperandTypes())
      check(type);
    if (auto field = dyn_cast<FieldOp>(op))
      check(field.getType());
    else if (auto global = dyn_cast<GlobalOp>(op))
      check(global.getType());
    else if (auto func = dyn_cast<FuncOp>(op))
      check(func.getFunctionType());
    return found ? WalkResult::interrupt() : WalkResult::advance();
  });
  return found;
}

bool hasClasses(ModuleOp module) { return !module.getOps<ClassOp>().empty(); }

bool hasDynamicTruthiness(ModuleOp module) {
  return module.walk([](DynTruthyOp) { return WalkResult::interrupt(); }).wasInterrupted();
}

// Two module functions with one source name, or a method that shares its name
// with another method of its class or a base class without overriding it.
bool hasFunctionOverloads(ModuleOp module) {
  std::set<std::string> seen;
  for (FuncOp func : module.getOps<FuncOp>())
    if (!func.getEntry() && !seen.insert(sourceNameOf(func)).second)
      return true;
  for (ClassOp cls : module.getOps<ClassOp>()) {
    std::set<std::string> names;
    for (ClassOp base = cls.getBaseClass(); base; base = base.getBaseClass())
      for (FuncOp func : base.getOps<FuncOp>())
        if (!func.getCtor())
          names.insert(sourceNameOf(func));
    for (FuncOp func : cls.getOps<FuncOp>()) {
      if (func.getCtor() || overriddenMethod(cls, func))
        continue;
      if (!names.insert(sourceNameOf(func)).second)
        return true;
    }
  }
  return false;
}

unsigned constructorCount(ClassOp cls) {
  unsigned count = 0;
  for (FuncOp func : cls.getOps<FuncOp>())
    count += func.getCtor() ? 1 : 0;
  return count;
}

bool hasConstructorOverloads(ModuleOp module) {
  for (ClassOp cls : module.getOps<ClassOp>())
    if (constructorCount(cls) > 1)
      return true;
  return false;
}

// Merging several constructors into one is not attempted.
void reportConstructorOverloads(ModuleOp module, Diagnostics &diagnostics) {
  for (ClassOp cls : module.getOps<ClassOp>()) {
    unsigned count = constructorCount(cls);
    if (count < 2)
      continue;
    unsigned line, column;
    lineAndColumn(cls.getLoc(), line, column);
    diagnostics.error("class '" + cls.getSymName().str() + "' has " + std::to_string(count) +
                          " constructors, but the target language allows only one per class",
                      line, column);
  }
}

bool hasTopLevelStatements(ModuleOp module) {
  for (FuncOp func : module.getOps<FuncOp>())
    if (func.getEntry() && func->hasAttr(kTopLevelAttr))
      return true;
  return false;
}

bool hasUnreachableCode(ModuleOp module) {
  return module
      .walk([](Operation *op) {
        return alwaysExits(op) && op->getNextNode() ? WalkResult::interrupt()
                                                    : WalkResult::advance();
      })
      .wasInterrupted();
}

bool hasDiscardedExpressions(ModuleOp module) {
  return module
      .walk([](Operation *op) {
        return isDiscardable(op) && op->use_empty() ? WalkResult::interrupt()
                                                    : WalkResult::advance();
      })
      .wasInterrupted();
}

} // namespace

const std::vector<FeatureInfo> &grand::allFeatures() {
  static const std::vector<FeatureInfo> features = {
      {Feature::Classes, "classes", "classes and objects", hasClasses},
      {Feature::DynamicType, "dynamic-type",
       "values whose type is only known at run time (TypeScript any, C# dynamic)",
       usesType<AnyType>},
      {Feature::DynamicTruthiness, "dynamic-truthiness",
       "dynamic values used as conditions, as TypeScript allows", hasDynamicTruthiness},
      {Feature::UnionTypes, "union-types", "values of one of several types", usesType<UnionType>},
      {Feature::FunctionOverloads, "function-overloads",
       "several functions or methods with one name", hasFunctionOverloads},
      {Feature::ConstructorOverloads, "constructor-overloads",
       "classes with several constructors", hasConstructorOverloads, reportConstructorOverloads},
      {Feature::TopLevelStatements, "top-level-statements",
       "statements outside any function", hasTopLevelStatements},
      {Feature::UnreachableCode, "unreachable-code", "statements that can never run",
       hasUnreachableCode},
      {Feature::DiscardedExpressions, "discarded-expressions",
       "expressions whose value is unused and that have no effect", hasDiscardedExpressions},
      {Feature::LocalShadowing, "local-shadowing",
       "locals that reuse the name of a local of an enclosing block", hasLocalShadowing},
      {Feature::SharedMemberNames, "shared-member-names",
       "a field and a method of one class with the same name", hasSharedMemberNames},
  };
  return features;
}

const FeatureInfo &grand::featureInfo(Feature feature) {
  const FeatureInfo &info = allFeatures().at(static_cast<unsigned>(feature));
  assert(info.id == feature && "allFeatures() must follow the order of the enum");
  return info;
}

FeatureSet grand::detectFeatures(ModuleOp module) {
  FeatureSet found;
  for (const FeatureInfo &info : allFeatures())
    if (info.detect(module))
      found.insert(info.id);
  return found;
}
