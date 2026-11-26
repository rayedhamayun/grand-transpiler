#ifndef GRAND_LOWERINGS_LOWERINGS_H
#define GRAND_LOWERINGS_LOWERINGS_H

// The lowerings allLowerings() registers, one per file in lib/Lowerings/.

#include "grand/Features/Lowering.h"

namespace grand {

Lowering removeUnreachableCodeLowering();
Lowering removeDiscardedExpressionsLowering();
Lowering topLevelToMainLowering();
Lowering renameOverloadsLowering();
Lowering renameShadowedLocalsLowering();
Lowering renameSharedMemberNamesLowering();
Lowering inferDynamicTypesLowering();
Lowering unionToTaggedClassLowering();

// Detectors that share their analysis with the lowering that removes the
// feature.
bool hasLocalShadowing(mlir::ModuleOp module);
bool hasSharedMemberNames(mlir::ModuleOp module);

} // namespace grand

#endif // GRAND_LOWERINGS_LOWERINGS_H
