// Code that every target rejects or warns about: statements after a jump, and
// expressions computed only to be thrown away.

#include "grand/Lowerings/IRHelpers.h"
#include "grand/Lowerings/Lowerings.h"

using namespace mlir;
using namespace grand;

namespace {

// Java rejects statements after a jump, and the others warn.
LogicalResult removeUnreachableCode(ModuleOp module, const LoweringContext &, Diagnostics &) {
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
  return success();
}

// `a + b;` is legal in TypeScript but not Java or C#. Operands that have side
// effects stay behind as statements.
LogicalResult removeDiscardedExpressions(ModuleOp module, const LoweringContext &, Diagnostics &) {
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
  return success();
}

} // namespace

Lowering grand::removeUnreachableCodeLowering() {
  return {"remove-unreachable-code",
          "deletes statements that follow a return, break or continue",
          {Feature::UnreachableCode},
          {},
          1,
          removeUnreachableCode};
}

Lowering grand::removeDiscardedExpressionsLowering() {
  return {"remove-discarded-expressions",
          "deletes expressions whose value is unused and that have no effect",
          {Feature::DiscardedExpressions},
          {},
          1,
          removeDiscardedExpressions};
}
