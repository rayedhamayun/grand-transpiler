#ifndef GRAND_LOWERINGS_IRHELPERS_H
#define GRAND_LOWERINGS_IRHELPERS_H

// Queries and builders shared by the feature detectors, the lowerings and the
// naming pass.

#include "grand/Dialect/GrandDialect.h"

#include "mlir/IR/Builders.h"

#include <set>
#include <string>

namespace grand {

// True if control never reaches the op after `op`.
bool alwaysExits(mlir::Operation *op);
// An op that computes a value without side effects, so it can go if unused.
bool isDiscardable(mlir::Operation *op);

// The name a function had in its source, before overloads got symbols.
std::string sourceNameOf(FuncOp func);
bool isPrivate(mlir::Operation *op);
// The nearest base class method that `func` overrides: the same name and
// parameter types, and neither static nor private.
FuncOp overriddenMethod(ClassOp cls, FuncOp func);
// The class a class type names, looked up in `module`.
ClassOp classNamed(mlir::ModuleOp module, mlir::Type type);

// `base`, or `base_2`, `base_3`... if taken.
std::string uniqueName(const std::string &base, const std::set<std::string> &taken);
// A word for a type, used to build names: Int, Bool, String or the class name.
std::string typeSuffix(mlir::Type type);
// The source position of an op, or 0 and 0.
void lineAndColumn(mlir::Location location, unsigned &line, unsigned &column);

// A 32-bit integer literal.
mlir::Value intLiteral(mlir::OpBuilder &builder, mlir::Location location, int64_t value);

// A bool that is true when `value` is truthy in TypeScript: not 0, not "",
// not false and not null.
mlir::Value buildTruthiness(mlir::OpBuilder &builder, mlir::Location location, mlir::Value value);

} // namespace grand

#endif // GRAND_LOWERINGS_IRHELPERS_H
