#include "grand/Features/Lowering.h"

#include "mlir/IR/Verifier.h"

#include <map>
#include <tuple>

using namespace mlir;
using namespace grand;

std::optional<std::vector<const Lowering *>>
grand::planLowerings(FeatureSet have, FeatureSet supported, ArrayRef<const Lowering *> lowerings,
                     const std::set<const Lowering *> &banned) {
  // Dijkstra over sets of features. Ties go to the state reached first, and
  // lowerings are tried in registry order, so plans are deterministic.
  std::map<uint64_t, unsigned> best;
  std::map<uint64_t, std::pair<uint64_t, const Lowering *>> previous;
  std::set<std::tuple<unsigned, unsigned, uint64_t>> queue;
  unsigned sequence = 0;
  best[have.raw()] = 0;
  queue.insert({0, sequence++, have.raw()});

  while (!queue.empty()) {
    auto [cost, order, raw] = *queue.begin();
    queue.erase(queue.begin());
    (void)order;
    if (cost != best[raw])
      continue;
    FeatureSet state = FeatureSet::fromBits(raw);
    if (supported.containsAll(state)) {
      std::vector<const Lowering *> path;
      for (uint64_t at = raw; at != have.raw(); at = previous[at].first)
        path.insert(path.begin(), previous[at].second);
      return path;
    }
    FeatureSet missing = state - supported;
    for (const Lowering *lowering : lowerings) {
      // A step must remove something the target lacks.
      if (banned.count(lowering) || !lowering->removes.intersects(missing))
        continue;
      FeatureSet next = (state - lowering->removes) | lowering->mayAdd;
      if (next == state)
        continue;
      unsigned nextCost = cost + lowering->cost;
      auto found = best.find(next.raw());
      if (found != best.end() && found->second <= nextCost)
        continue;
      best[next.raw()] = nextCost;
      previous[next.raw()] = {raw, lowering};
      queue.insert({nextCost, sequence++, next.raw()});
    }
  }
  return std::nullopt;
}

namespace {

std::vector<const Lowering *> registeredLowerings() {
  std::vector<const Lowering *> out;
  for (const Lowering &lowering : allLowerings())
    out.push_back(&lowering);
  return out;
}

void merge(Diagnostics &into, const Diagnostics &from) {
  for (const grand::Diagnostic &diagnostic : from.all()) {
    if (diagnostic.severity == grand::Diagnostic::Severity::Error)
      into.error(diagnostic.message, diagnostic.line, diagnostic.column);
    else
      into.warning(diagnostic.message, diagnostic.line, diagnostic.column);
  }
}

// Explains why no plan exists, feature by feature where possible.
void reportNoPlan(ModuleOp module, FeatureSet missing, ArrayRef<const Lowering *> lowerings,
                  const std::set<const Lowering *> &banned, Diagnostics &diagnostics) {
  bool reported = false;
  for (Feature feature : missing.list()) {
    bool removable = false, inapplicable = false;
    for (const Lowering *lowering : lowerings)
      if (lowering->removes.contains(feature))
        (banned.count(lowering) ? inapplicable : removable) = true;
    if (removable)
      continue;
    reported = true;
    const FeatureInfo &info = featureInfo(feature);
    if (info.reportUnsupported && !inapplicable) {
      info.reportUnsupported(module, diagnostics);
      continue;
    }
    diagnostics.error(std::string("the target language does not support ") + info.description +
                      (inapplicable ? ", and no way of removing it applies to this program"
                                    : ", and no lowering removes it"));
  }
  if (!reported)
    diagnostics.error("no sequence of lowerings removes every feature the target language "
                      "lacks: " +
                      featureNames(missing));
}

} // namespace

bool grand::lowerUnsupportedFeatures(ModuleOp module, const TargetProfile &target,
                                     Diagnostics &diagnostics, PlanTrace *trace) {
  std::vector<const Lowering *> lowerings = registeredLowerings();
  return lowerUnsupportedFeatures(module, target, diagnostics, trace, lowerings);
}

bool grand::lowerUnsupportedFeatures(ModuleOp module, const TargetProfile &target,
                                     Diagnostics &diagnostics, PlanTrace *trace,
                                     ArrayRef<const Lowering *> lowerings) {
  FeatureSet have = detectFeatures(module);
  if (trace) {
    trace->detected = have;
    trace->unsupported = have - target.features;
  }
  std::set<const Lowering *> banned;
  // Each step removes a feature or bans a lowering, so this bound is generous.
  for (unsigned step = 0; step < 64; ++step) {
    if (target.features.containsAll(have))
      return true;
    auto plan = planLowerings(have, target.features, lowerings, banned);
    if (!plan) {
      reportNoPlan(module, have - target.features, lowerings, banned, diagnostics);
      return false;
    }
    const Lowering *lowering = plan->front();

    // Work on a copy, so a lowering that does not apply leaves no trace.
    OwningOpRef<ModuleOp> copy = module.clone();
    Diagnostics scratch;
    LoweringContext context{target, sourceProfile(module)};
    LogicalResult result = lowering->run(*copy, context, scratch);
    if (failed(result) && !scratch.hasErrors()) {
      banned.insert(lowering);
      continue;
    }
    merge(diagnostics, scratch);
    if (failed(result))
      return false;
    if (failed(verify(*copy))) {
      diagnostics.error("internal error: lowering '" + lowering->name + "' produced invalid IR");
      return false;
    }
    module.getBodyRegion().takeBody(copy->getBodyRegion());
    module->setAttrs(copy.get()->getAttrDictionary());

    FeatureSet after = detectFeatures(module);
    if (trace)
      trace->steps.push_back({lowering->name, have, after});
    FeatureSet leftover = after & lowering->removes & have;
    if (!leftover.empty()) {
      diagnostics.error("internal error: lowering '" + lowering->name + "' left " +
                        featureNames(leftover) + " behind");
      return false;
    }
    have = after;
  }
  diagnostics.error("internal error: lowering did not finish");
  return false;
}
