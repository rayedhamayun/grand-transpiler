// Java and C# programs that print a main function cannot run statements at the
// top level of a file, so those statements become the body of main.

#include "grand/Core/Transpiler.h"
#include "grand/Dialect/GrandDialect.h"
#include "grand/Lowerings/Lowerings.h"

using namespace mlir;
using namespace grand;

namespace {

LogicalResult topLevelToMain(ModuleOp module, const LoweringContext &, Diagnostics &diagnostics) {
  for (FuncOp func : module.getOps<FuncOp>()) {
    if (!func.getEntry() || !func->hasAttr(kTopLevelAttr))
      continue;
    func->removeAttr(kTopLevelAttr);
    diagnostics.warning("top-level statements became a main function; a driver must call "
                        "it for them to run");
  }
  return success();
}

} // namespace

Lowering grand::topLevelToMainLowering() {
  return {"top-level-to-main",
          "moves top-level statements into the program's main function",
          {Feature::TopLevelStatements},
          {},
          1,
          topLevelToMain};
}
