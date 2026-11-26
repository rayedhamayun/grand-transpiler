#ifndef GRAND_DIALECT_GRANDDIALECT_H
#define GRAND_DIALECT_GRANDDIALECT_H

#include "mlir/Bytecode/BytecodeOpInterface.h"
#include "mlir/IR/BuiltinOps.h"
#include "mlir/IR/BuiltinTypes.h"
#include "mlir/IR/Dialect.h"
#include "mlir/IR/OpDefinition.h"
#include "mlir/IR/OpImplementation.h"
#include "mlir/IR/RegionKindInterface.h"
#include "mlir/IR/SymbolTable.h"
#include "mlir/Interfaces/FunctionInterfaces.h"
#include "mlir/Interfaces/InferTypeOpInterface.h"
#include "mlir/Interfaces/SideEffectInterfaces.h"

#include "llvm/ADT/SmallVector.h"

#include "grand/Dialect/GrandDialect.h.inc"

namespace grand {
// Sorted and without duplicates: int, bool, string, then classes by name.
llvm::SmallVector<mlir::Type> canonicalUnionAlternatives(llvm::ArrayRef<mlir::Type> types);
} // namespace grand

#define GET_TYPEDEF_CLASSES
#include "grand/Dialect/GrandTypes.h.inc"

#define GET_OP_CLASSES
#include "grand/Dialect/GrandOps.h.inc"

namespace grand {
// The module's classes with every base class before the classes derived from
// it, otherwise in module order.
llvm::SmallVector<ClassOp> classesBaseFirst(mlir::ModuleOp module);

// int, bool, string or a class: a type whose values every language can name.
bool isConcreteType(mlir::Type type);
// True if `type` is or contains (through ref and function types) a `T`.
template <typename T> bool containsType(mlir::Type type) {
  if (!type)
    return false;
  if (mlir::isa<T>(type))
    return true;
  if (auto ref = mlir::dyn_cast<RefType>(type))
    return containsType<T>(ref.getPointee());
  if (auto function = mlir::dyn_cast<mlir::FunctionType>(type)) {
    for (mlir::Type inner : function.getInputs())
      if (containsType<T>(inner))
        return true;
    for (mlir::Type inner : function.getResults())
      if (containsType<T>(inner))
        return true;
  }
  return false;
}
} // namespace grand

#endif // GRAND_DIALECT_GRANDDIALECT_H
