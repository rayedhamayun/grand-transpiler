#ifndef GRAND_EMIT_CLIKEEMITTER_H
#define GRAND_EMIT_CLIKEEMITTER_H

#include "grand/Core/LanguagePlugin.h"
#include "grand/Core/Transpiler.h"
#include "grand/Dialect/GrandDialect.h"

#include "llvm/ADT/StringMap.h"

#include <string>

namespace grand {

// Operator precedence, shared by the C-like languages. Higher binds tighter.
enum Precedence {
  kPrecAssign = 1,
  kPrecTernary,
  kPrecLogicalOr,
  kPrecLogicalAnd,
  kPrecBitOr,
  kPrecBitXor,
  kPrecBitAnd,
  kPrecEquality,
  kPrecRelational,
  kPrecShift,
  kPrecAdditive,
  kPrecMultiplicative,
  kPrecUnary,
  kPrecPostfix,
  kPrecPrimary,
};

struct Expr {
  std::string text;
  int precedence = kPrecPrimary;
};

// Prints grand IR as curly-brace source. Expression trees are rebuilt from
// their single-use SSA values; subclasses provide language spellings.
class CLikeEmitter {
public:
  virtual ~CLikeEmitter() = default;
  std::string emit(mlir::ModuleOp module, const EmitOptions &options);

protected:
  virtual void emitModule(mlir::ModuleOp module) = 0;

  // Spellings.
  virtual std::string typeName(mlir::Type type) = 0;
  virtual std::string localDeclaration(VarOp var, const std::string &init) = 0;
  virtual std::string printStatement(const Expr *value, bool isString, bool newline) = 0;
  virtual std::string equalsOperator(bool negate) { return negate ? "!=" : "=="; }
  virtual Expr stringEquals(const Expr &lhs, const Expr &rhs, bool negate);
  virtual Expr stringLength(const Expr &value) = 0;
  virtual Expr explicitToString(const Expr &value, mlir::Type type) = 0;
  virtual Expr divide(const Expr &lhs, const Expr &rhs);
  virtual Expr unsignedShift(const Expr &lhs, const Expr &rhs);
  // Classes. A class is printed as its header, then fields, then members.
  virtual std::string classHeader(ClassOp cls) = 0;
  // A line to print before a method, such as Java's `@Override`.
  virtual std::string methodAnnotation(FuncOp) { return {}; }
  // The base constructor call as a statement, or empty to leave it implicit.
  virtual std::string superInitStatement(SuperInitOp op) = 0;
  virtual std::string superKeyword() const { return "super"; }
  // True if the module's functions and globals are static members of the
  // program class, so other classes name them through it.
  virtual bool wrapsModuleInClass() const { return false; }
  // False if a field initialiser cannot read `this` (C#): such initialisers
  // become assignments at the start of each constructor, after the base
  // constructor, where Java and TypeScript run them.
  virtual bool initialisersMayUseThis() const { return true; }
  std::string moduleSymbolText(mlir::Operation *use, mlir::SymbolRefAttr symbol);
  // An argument of a base method call: C# cannot dispatch `base.m(x)`
  // dynamically, so a dynamic argument is cast to `object` there.
  virtual std::string superArgument(mlir::Value arg) { return text(arg); }
  virtual Expr instanceOf(const Expr &value, const std::string &className);
  // A value made dynamic in an arm of `?:`, where C# needs the conversion
  // spelled out for arms of different types.
  virtual Expr dynamicInTernary(const Expr &value) { return value; }
  // A dynamic value used as an object of a class: written as a cast, as the
  // source would, so translating the output back still knows the class.
  virtual Expr dynamicToClass(const Expr &value, const std::string &) { return value; }
  // `a == b` on dynamic values.
  virtual Expr dynamicEquals(const Expr &lhs, const Expr &rhs, bool negate);
  // A test of the type a dynamic value holds, for languages that have them.
  virtual Expr dynamicTypeTest(const Expr &value, mlir::Type type);
  virtual Expr downcast(const Expr &value, mlir::Type target) = 0;
  // An upcast is usually invisible; C# spells it out in a ternary arm.
  virtual Expr upcastInTernary(const Expr &value, mlir::Type) { return value; }
  // `init` is the initialiser's text, or empty when the field has none.
  virtual std::string fieldDeclaration(FieldOp field, const std::string &init) = 0;
  virtual std::string constructorHeader(FuncOp ctor) = 0;
  virtual std::string methodHeader(FuncOp method) = 0;
  virtual std::string staticFieldDeclaration(GlobalOp global) = 0;

  // Returns text for `target op= value` when the language has no such form.
  virtual std::string compoundFallback(const std::string &, const std::string &, const Expr &) {
    return {};
  }
  virtual std::string nativeBoolStyle() const = 0;

  // Layout.
  virtual bool braceOnOwnLine() const { return false; }
  void line(const std::string &text);
  void blank();
  void openBlock(const std::string &header);
  void closeBlock();
  void elseBlock(const std::string &header);

  // Helpers for subclasses.
  void emitBlock(mlir::Block &block);
  void emitStatements(mlir::Region &region);
  Expr expr(mlir::Value value);
  std::string text(mlir::Value value, int minPrecedence = kPrecAssign);
  std::string quote(const std::string &value);
  std::string paramList(FuncOp func, bool typeFirst);
  std::string nameOf(mlir::Operation *op, llvm::StringRef fallback);
  mlir::Value regionValue(mlir::Region &region);
  // The initial value of a global as text: its initialiser, or the default.
  std::string globalInit(GlobalOp global);
  std::string defaultValue(mlir::Type type);
  void emitClass(ClassOp cls);
  // Prints a class's fields, static fields, constructors and methods.
  void emitClassMembers(ClassOp cls, bool &first);
  // In Java and C#, a class named like the program's class is printed as part
  // of it.
  ClassOp mergedClass(mlir::ModuleOp module);
  // `public`, `private` or `protected`.
  std::string visibilityOf(mlir::Operation *op);
  // The printed form of `@f` or `@Cls::@f`.
  std::string symbolText(mlir::SymbolRefAttr symbol);
  // The printed name of a class, or of a field or method of a class.
  std::string classNameOf(mlir::Type type);
  std::string memberName(mlir::Type classType, llvm::StringRef symbol);
  std::string resultTypeName(FuncOp func);
  // The printed name of a class's base class, or empty.
  std::string baseNameOf(ClassOp cls);
  std::string argumentList(mlir::ValueRange args);
  bool isOverride(FuncOp func) { return func->hasAttr(kOverridesAttr); }
  bool isOverridden(FuncOp func) { return func->hasAttr(kOverriddenAttr); }
  bool isReassigned(VarOp var);

  std::string className;
  llvm::StringMap<std::string> symbolNames;
  llvm::StringMap<ClassOp> classOps;

private:
  void statement(mlir::Operation &op);
  void ifStatement(IfOp op, const std::string &prefix);
  std::string forHeader(ForOp op);
  std::string forClause(mlir::Region &region);
  std::string refName(mlir::Value ref);
  Expr binary(const Expr &lhs, const std::string &op, const Expr &rhs, int precedence);
  std::string operand(const Expr &value, int minPrecedence);
  Expr expressionOp(mlir::Operation *op);
  // The value of a to_string without conversion, or an explicit form when the
  // surrounding context will not convert implicitly.
  Expr stringOperand(mlir::Value value, bool implicit);
  Expr boolToString(ToStringOp op);

  std::string out;
  int indent = 0;
};

} // namespace grand

#endif // GRAND_EMIT_CLIKEEMITTER_H
