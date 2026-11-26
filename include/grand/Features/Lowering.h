#ifndef GRAND_FEATURES_LOWERING_H
#define GRAND_FEATURES_LOWERING_H

// Lowerings rewrite grand IR to remove features. The planner compares the
// features a module uses with those the target supports, finds the cheapest
// sequence of lowerings that leaves only supported ones, and applies it.
//
// Adding a lowering: write a function that builds a `Lowering` in
// lib/Lowerings/, and list it in allLowerings() (lib/Lowerings/Registry.cpp).

#include "grand/Core/Diagnostics.h"
#include "grand/Core/LanguagePlugin.h"
#include "grand/Features/Feature.h"

#include "mlir/IR/BuiltinOps.h"
#include "llvm/ADT/ArrayRef.h"

#include <functional>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace grand {

// What a lowering may consult besides the module.
struct LoweringContext {
  const TargetProfile &target;
  // The language the module came from, or null if unknown. Rewrites that
  // replace a dynamic operation with typed code keep this language's meaning.
  const TargetProfile *source = nullptr;
};

struct Lowering {
  std::string name;
  std::string description;
  // Features no longer present afterwards.
  FeatureSet removes;
  // Features the result may use. The planner assumes all of them appear, then
  // detects what actually did after running the lowering.
  FeatureSet mayAdd;
  unsigned cost = 1;
  // Failure with new errors stops translation. Failure without errors means
  // the lowering does not apply to this program, and another path is tried.
  std::function<mlir::LogicalResult(mlir::ModuleOp, const LoweringContext &, Diagnostics &)> run;
};

const std::vector<Lowering> &allLowerings();

// The cheapest sequence of `lowerings` that turns a module using `have` into
// one using only `supported`, or nothing if there is none.
std::optional<std::vector<const Lowering *>>
planLowerings(FeatureSet have, FeatureSet supported, llvm::ArrayRef<const Lowering *> lowerings,
              const std::set<const Lowering *> &banned = {});

struct PlanStep {
  std::string lowering;
  FeatureSet before;
  FeatureSet after;
};

struct PlanTrace {
  FeatureSet detected;
  FeatureSet unsupported;
  std::vector<PlanStep> steps;
};

// Plans and applies lowerings until `module` only uses features the target
// supports. Features are detected again after every step. Returns false after
// reporting errors.
bool lowerUnsupportedFeatures(mlir::ModuleOp module, const TargetProfile &target,
                              Diagnostics &diagnostics, PlanTrace *trace = nullptr);
// The same with an explicit set of lowerings, for tests.
bool lowerUnsupportedFeatures(mlir::ModuleOp module, const TargetProfile &target,
                              Diagnostics &diagnostics, PlanTrace *trace,
                              llvm::ArrayRef<const Lowering *> lowerings);

} // namespace grand

#endif // GRAND_FEATURES_LOWERING_H
