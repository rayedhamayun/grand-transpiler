#ifndef GRAND_FEATURES_FEATURE_H
#define GRAND_FEATURES_FEATURE_H

// The features a grand program can use that some languages lack. Each has a
// detector that finds it in the IR. A language lists the features it supports
// in its TargetProfile, and the planner (Lowering.h) removes the others.
//
// Adding a feature: add it to the enum, give it a row in allFeatures()
// (lib/Features/Features.cpp), and list it in the profiles of the languages
// that support it.

#include "grand/Core/Diagnostics.h"

#include "mlir/IR/BuiltinOps.h"

#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

namespace grand {

enum class Feature : unsigned {
  Classes,
  DynamicType,
  DynamicTruthiness,
  UnionTypes,
  FunctionOverloads,
  ConstructorOverloads,
  TopLevelStatements,
  UnreachableCode,
  DiscardedExpressions,
  LocalShadowing,
  SharedMemberNames,
  Count
};

static_assert(static_cast<unsigned>(Feature::Count) <= 64, "FeatureSet holds 64 features");

class FeatureSet {
public:
  FeatureSet() = default;
  FeatureSet(std::initializer_list<Feature> features) {
    for (Feature feature : features)
      insert(feature);
  }
  static FeatureSet fromBits(uint64_t bits) {
    FeatureSet set;
    set.bits = bits;
    return set;
  }
  static FeatureSet all() { return fromBits((uint64_t(1) << unsigned(Feature::Count)) - 1); }

  bool contains(Feature feature) const { return bits & bit(feature); }
  bool containsAll(FeatureSet other) const { return (other.bits & ~bits) == 0; }
  bool intersects(FeatureSet other) const { return (bits & other.bits) != 0; }
  bool empty() const { return bits == 0; }
  FeatureSet &insert(Feature feature) {
    bits |= bit(feature);
    return *this;
  }
  FeatureSet &erase(Feature feature) {
    bits &= ~bit(feature);
    return *this;
  }
  std::vector<Feature> list() const;
  uint64_t raw() const { return bits; }

  friend FeatureSet operator|(FeatureSet a, FeatureSet b) { return fromBits(a.bits | b.bits); }
  friend FeatureSet operator&(FeatureSet a, FeatureSet b) { return fromBits(a.bits & b.bits); }
  // The features of `a` that are not in `b`.
  friend FeatureSet operator-(FeatureSet a, FeatureSet b) { return fromBits(a.bits & ~b.bits); }
  friend bool operator==(FeatureSet a, FeatureSet b) { return a.bits == b.bits; }
  friend bool operator!=(FeatureSet a, FeatureSet b) { return a.bits != b.bits; }
  friend bool operator<(FeatureSet a, FeatureSet b) { return a.bits < b.bits; }

private:
  static uint64_t bit(Feature feature) { return uint64_t(1) << static_cast<unsigned>(feature); }
  uint64_t bits = 0;
};

struct FeatureInfo {
  Feature id;
  // Short kebab-case name, for --show-plan and --features.
  const char *name;
  // Completes "the target language does not support ...".
  const char *description;
  bool (*detect)(mlir::ModuleOp module);
  // Reports located errors when no lowering can remove the feature. Without
  // one, the planner reports a generic error.
  void (*reportUnsupported)(mlir::ModuleOp module, Diagnostics &diagnostics) = nullptr;
};

const std::vector<FeatureInfo> &allFeatures();
const FeatureInfo &featureInfo(Feature feature);
FeatureSet detectFeatures(mlir::ModuleOp module);
// "dynamic-type, union-types"
std::string featureNames(FeatureSet features);

} // namespace grand

#endif // GRAND_FEATURES_FEATURE_H
