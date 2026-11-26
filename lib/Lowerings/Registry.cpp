#include "grand/Lowerings/Lowerings.h"

using namespace grand;

// Order breaks ties between plans of equal cost.
const std::vector<Lowering> &grand::allLowerings() {
  static const std::vector<Lowering> lowerings = {
      removeUnreachableCodeLowering(), removeDiscardedExpressionsLowering(),
      topLevelToMainLowering(),        renameOverloadsLowering(),
      renameShadowedLocalsLowering(),  renameSharedMemberNamesLowering(),
      inferDynamicTypesLowering(),     unionToTaggedClassLowering(),
  };
  return lowerings;
}
