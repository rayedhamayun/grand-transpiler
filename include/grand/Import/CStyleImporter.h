#ifndef GRAND_IMPORT_CSTYLEIMPORTER_H
#define GRAND_IMPORT_CSTYLEIMPORTER_H

#include "grand/Core/Diagnostics.h"
#include "grand/Core/LanguagePlugin.h"
#include "grand/Dialect/GrandDialect.h"

#include "mlir/IR/Builders.h"
#include "mlir/IR/BuiltinOps.h"
#include "mlir/IR/OwningOpRef.h"

#include <tree_sitter/api.h>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace grand {

// Parses `source` with `language` and reports syntax errors and identifiers.
SourceCheck checkSourceText(const TSLanguage *language, const std::string &source);

// Thrown to abandon the current statement after reporting an error.
struct ImportFailure {};

// Builds grand IR from the tree-sitter CST of a C-style language. Statements
// and expressions shared by the grammars are handled here; subclasses provide
// declarations, types and library calls.
class CStyleImporter {
public:
  CStyleImporter(const std::string &source, const std::string &fileName,
                 mlir::MLIRContext &context, Diagnostics &diagnostics);
  virtual ~CStyleImporter() = default;

  mlir::OwningOpRef<mlir::ModuleOp> run(const TSLanguage *language,
                                        const std::string &languageName);
  // Names the class that holds the program, when the caller knows it.
  void setProgramClass(const std::string &name) { programClassHint = name; }

protected:
  struct ClassInfo;

  struct Function {
    std::string name;
    std::string symbol;
    std::vector<std::string> paramNames;
    std::vector<mlir::Type> paramTypes;
    // Null means void. Meaningless until returnKnown is set.
    mlir::Type returnType;
    bool returnKnown = false;
    TSNode declaration{};
    // A block, an expression, or null when `statements` is used.
    TSNode body{};
    std::vector<TSNode> statements;
    bool isEntry = false;
    bool isTopLevel = false;
    // Set for methods and constructors of a class with instances.
    ClassInfo *owner = nullptr;
    bool isCtor = false;
    bool isStatic = false;
    bool isAbstract = false;
    // Written with C#'s `override` or `virtual`, which C# requires to override.
    bool isOverride = false;
    bool isVirtual = false;
    // Empty for public, else `private` or `protected`.
    std::string visibility;
    // A constructor's call of its base constructor. `superCall` is the node
    // to skip among the body's statements, if the call is one of them.
    std::vector<TSNode> superArguments;
    TSNode superCall{};
    enum class State { Pending, InProgress, Done } state = State::Pending;
    FuncOp op;
  };

  struct Global {
    std::string name;
    mlir::Type type;
    TSNode initializer{};
    bool isConst = false;
    // The value is assigned in the entry function, in statement order.
    bool deferred = false;
    TSNode declaration{};
    // Set for a static field of a class with objects.
    ClassInfo *owner = nullptr;
    std::string visibility;
    enum class State { Pending, InProgress, Done } state = State::Pending;
    GlobalOp op;
  };

  struct Field {
    std::string name;
    // Null until inferred from the initialiser.
    mlir::Type type;
    TSNode declaration{};
    TSNode initializer{};
    bool isConst = false;
    ClassInfo *owner = nullptr;
    std::string visibility;
    enum class State { Pending, InProgress, Done } state = State::Pending;
    FieldOp op;
  };

  // A class whose objects the program creates. A class of only static
  // members instead becomes module-level globals and functions.
  struct ClassInfo {
    std::string name;
    TSNode declaration{};
    ClassInfo *base = nullptr;
    // The base class's name, resolved once every class is registered.
    TSNode baseName{};
    bool isAbstract = false;
    std::vector<std::unique_ptr<Field>> fields;
    std::vector<std::unique_ptr<Global>> statics;
    // Instance and static methods.
    std::map<std::string, std::vector<Function *>> methods;
    std::vector<Function *> constructors;
    // Constructors and methods in source order.
    std::vector<std::unique_ptr<Function>> members;
    ClassOp op;

    Field *findField(const std::string &name) const {
      for (const auto &field : fields)
        if (field->name == name)
          return field.get();
      return nullptr;
    }
    Global *findStatic(const std::string &name) const {
      for (const auto &global : statics)
        if (global->name == name)
          return global.get();
      return nullptr;
    }
  };

  // Subclass responsibilities.
  virtual void collectDeclarations(TSNode root) = 0;
  // Returns null for an inferred type such as `var`; reports unsupported types.
  virtual mlir::Type parseType(TSNode typeNode) = 0;
  virtual std::string boolStyle() const = 0;
  virtual mlir::Value importCall(TSNode node) = 0;
  virtual void importLocalDeclaration(TSNode node) = 0;
  virtual mlir::Value importInterpolated(TSNode node);
  // Called for expression kinds the shared code does not know.
  virtual mlir::Value importLanguageExpr(TSNode node);
  // True when a bare name inside a method may mean a field or method of the
  // class, as in Java and C#. TypeScript always writes `this.`.
  virtual bool implicitThis() const { return true; }
  // A dynamic value used as a condition. C# converts it to bool, which
  // throws unless it holds one; TypeScript overrides this with truthiness.
  virtual mlir::Value dynamicCondition(TSNode node, mlir::Value value);
  // The type a boxed or primitive type name in a cast or type test means,
  // such as Java's `Integer` for a dynamic value; null if none.
  virtual mlir::Type boxedType(const std::string &) { return nullptr; }
  // True when `c ? 1 : "a"` is allowed, as in TypeScript, where its type is
  // the union of the arms'. grand then treats it as a dynamic value.
  virtual bool mixedTernaryIsDynamic() const { return false; }
  // True when overriding needs `virtual` and `override`, as in C#. Without
  // them a method of the same signature hides the base one instead.
  virtual bool overridesAreExplicit() const { return false; }

  // CST helpers.
  std::string text(TSNode node) const;
  static std::string kind(TSNode node);
  static TSNode field(TSNode node, const char *name);
  static std::vector<TSNode> fieldAll(TSNode node, const char *name);
  static std::vector<TSNode> namedChildren(TSNode node);
  // Named children, or the unnamed `this` that C# uses as a whole expression.
  static std::vector<TSNode> valueChildren(TSNode node);
  // The object and member of a member access. C# leaves `this` unnamed.
  static TSNode memberObject(TSNode node);
  static TSNode memberName(TSNode node);
  // True when some `new` in the tree creates an object of class `name`.
  bool isInstantiated(TSNode node, const std::string &name) const;
  static std::string operatorOf(TSNode node);
  static void collectIdentifiers(TSNode node, const std::string &source,
                                 std::set<std::string> &names);
  void collectIdentifiers(TSNode node, std::set<std::string> &names) const {
    collectIdentifiers(node, source, names);
  }
  // A variable read by a global must itself be global: extends `used` with the
  // identifiers in the initialisers of the names already in it.
  void promoteDependencies(const std::vector<TSNode> &initializers, std::set<std::string> &used,
                           const std::function<std::string(size_t)> &nameOf);

  [[noreturn]] void fail(TSNode node, const std::string &message);
  [[noreturn]] void unsupported(TSNode node);
  void warn(TSNode node, const std::string &message);
  mlir::Location loc(TSNode node);

  // Declarations.
  Function &addFunction(std::string name);
  Global &addGlobal(std::string name, TSNode declaration, mlir::Type type, TSNode initializer,
                    bool isConst, bool deferred);
  bool isGlobal(const std::string &name) const { return globals.count(name) != 0; }
  void declareVariable(TSNode node, const std::string &name, mlir::Type type, TSNode initializer,
                       bool isConst);
  mlir::Type intType();
  mlir::Type boolType();
  mlir::Type stringType();
  // TypeScript's `any`, C#'s `dynamic`.
  mlir::Type anyType();

  // Classes. Register every class before collecting members, so parseType can
  // recognise class names.
  ClassInfo &addClass(const std::string &name, TSNode declaration);
  ClassInfo *findClass(const std::string &name) const;
  mlir::Type classType(const std::string &name);
  Field &addField(ClassInfo &cls, const std::string &name, TSNode declaration, mlir::Type type,
                  TSNode initializer, bool isConst);
  Global &addStatic(ClassInfo &cls, const std::string &name, TSNode declaration, mlir::Type type,
                    TSNode initializer, bool isConst);
  Function &addMethod(ClassInfo &cls, const std::string &name);
  Function &addConstructor(ClassInfo &cls);
  // The class whose static members become the module's functions and globals:
  // the one the caller named, else the only class, else the only one with an
  // entry point, else the only public one, else the only one of static
  // members. -1 when none is clear.
  int chooseProgramClass(const std::vector<TSNode> &classes,
                         const std::function<bool(TSNode)> &hasEntry,
                         const std::function<bool(TSNode)> &isPublic,
                         const std::function<bool(TSNode)> &isStaticOnly);

  // Expressions.
  mlir::Value expr(TSNode node);
  mlir::Value identifier(TSNode node);
  mlir::Value requiredExpr(TSNode node);
  mlir::Value conditionExpr(TSNode node);
  mlir::Value toBoolean(TSNode node, mlir::Value value);
  mlir::Value toStringValue(mlir::Location location, mlir::Value value);
  mlir::Value concat(mlir::Location location, mlir::Value lhs, mlir::Value rhs);
  mlir::Value stringLiteral(mlir::Location location, const std::string &value);
  mlir::Value callFunction(TSNode node, const std::string &name, std::vector<TSNode> arguments);
  mlir::Value methodCall(TSNode node, mlir::Value receiver, const std::string &name,
                         std::vector<TSNode> arguments);
  mlir::Value newObject(TSNode node, const std::string &className, std::vector<TSNode> arguments);
  mlir::Value thisValue(TSNode node);
  // `super.f(args)` in Java and TypeScript, `base.F(args)` in C#.
  mlir::Value superCall(TSNode node, const std::string &name, std::vector<TSNode> arguments);
  // `x instanceof C`, `x is C`.
  mlir::Value instanceOf(TSNode node, mlir::Value value, TSNode typeNode);
  // `x is int`, `typeof x === "number"`: a test of the type a value holds.
  mlir::Value typeTest(TSNode node, mlir::Value value, mlir::Type type);
  // `(C) x`, `x as C`.
  mlir::Value castTo(TSNode node, TSNode typeNode, TSNode valueNode);
  mlir::Value fieldRef(TSNode node, mlir::Value object, const std::string &name);
  // `x.name(args)` where x is dynamic, resolved by name at run time.
  mlir::Value dynamicCall(TSNode node, mlir::Value receiver, const std::string &name,
                          std::vector<TSNode> arguments);
  mlir::Value staticRef(TSNode node, ClassInfo &cls, const std::string &name);
  // The class an expression such as `Counter` in `Counter.make()` names, if any.
  ClassInfo *classNamed(TSNode node);
  // Handles `Cls.f(args)`. False when `object` does not name a class.
  bool tryClassCall(TSNode node, TSNode object, const std::string &method,
                    std::vector<TSNode> arguments, mlir::Value &result);
  // Gives a bare null the class type `target`, or views an object as one of
  // its base classes. True if `value` now has type `target`.
  bool coerce(mlir::Value &value, mlir::Type target);
  // True if a value of type `from` may be used where `to` is expected.
  bool isAssignable(mlir::Type from, mlir::Type to) const;
  // The nearest class both types derive from, or null.
  mlir::Type commonBase(mlir::Type a, mlir::Type b) const;
  // Members of `cls` or its base classes. `owner` receives the declaring class.
  Field *lookupField(ClassInfo *cls, const std::string &name, ClassInfo **owner = nullptr) const;
  Global *lookupStatic(ClassInfo *cls, const std::string &name) const;
  std::vector<Function *> lookupMethods(ClassInfo *cls, const std::string &name) const;
  ClassInfo *classOfType(mlir::Type type) const;
  void print(mlir::Location location, mlir::Value value, bool newline);
  std::vector<TSNode> argumentNodes(TSNode argumentList);
  mlir::Value binary(TSNode node, const std::string &op, mlir::Value lhs, mlir::Value rhs);
  // An operator with a dynamic operand, resolved at run time.
  mlir::Value dynamicBinary(TSNode node, const std::string &op, mlir::Value lhs, mlir::Value rhs);
  mlir::Value divide(TSNode node, TSNode lhs, TSNode rhs);
  std::string decodeString(TSNode node, const std::string &raw);
  static TSNode unwrapParens(TSNode node);
  // True for the receivers that name the single class: `this` and its name.
  bool isSelf(const std::string &object) const;

  // True when `/` may produce a fraction, so bare division is an assumption.
  virtual bool divisionCanBeFractional() const { return false; }
  // Lets a language recognise patterns before the generic binary lowering.
  virtual mlir::Value importSpecialBinary(TSNode) { return nullptr; }

  std::string className;
  std::string programClassHint;
  // The class whose method, constructor or field initialiser is being imported.
  ClassInfo *currentClass = nullptr;
  // True inside a static method or static field initialiser, which have no `this`.
  bool staticContext = false;
  mlir::OpBuilder builder;
  mlir::MLIRContext &context;
  std::string source;
  Diagnostics &diagnostics;

private:
  struct Variable {
    mlir::Value ref;
    mlir::Type type;
  };

  void importFunction(Function &function);
  void importGlobal(Global &global);
  void importField(Field &field);
  void createGlobalOps();
  void createFuncOp(Function &function);
  void createClassOps();
  // Picks the candidate the arguments fit and gives any null argument its type.
  Function *resolveOverload(const std::vector<Function *> &candidates,
                            std::vector<mlir::Value> &values);
  mlir::Type returnTypeOf(TSNode node, Function &target);
  void reportUntypedNulls();
  // Calls method `name` of `cls` on `receiver`, or statically when it is null.
  // `bare` marks a call written without a receiver inside the class.
  mlir::Value callMember(TSNode node, ClassInfo &cls, mlir::Value receiver,
                         const std::string &name, std::vector<TSNode> arguments, bool bare);
  mlir::StringAttr visibilityAttr(const std::string &visibility);
  mlir::Value newExpression(TSNode node);
  void resolveBases();
  void checkHierarchy();
  void importSuperInit(Function &ctor);
  void statement(TSNode node);
  void statementBody(TSNode node);
  void blockContents(TSNode node);
  void importInto(mlir::Region &region, TSNode node);
  void ifStatement(TSNode node);
  void whileStatement(TSNode node);
  void doStatement(TSNode node);
  void forStatement(TSNode node);
  void forClause(TSNode node);
  void returnStatement(TSNode node);
  mlir::Value logical(TSNode node, bool coerce);
  mlir::Value ternary(TSNode node);
  mlir::Value unary(TSNode node);
  mlir::Value update(TSNode node);
  mlir::Value incDec(TSNode node, TSNode operand, bool increment, bool prefix);
  mlir::Value assignment(TSNode node);
  mlir::Value member(TSNode node);
  mlir::Value integerLiteral(TSNode node);
  mlir::Value refOf(TSNode node);
  mlir::Value lookupRef(TSNode node, const std::string &name);
  void regionResult(mlir::Region &region, TSNode node, bool asCondition,
                    mlir::Type *resultType = nullptr);
  void pushScope() { scopes.emplace_back(); }
  void popScope() { scopes.pop_back(); }

  std::string fileName;
  std::map<std::string, std::vector<std::unique_ptr<Function>>> functions;
  std::vector<Function *> functionOrder;
  std::map<std::string, std::unique_ptr<Global>> globals;
  std::vector<Global *> globalOrder;
  std::vector<std::unique_ptr<ClassInfo>> classes;
  std::vector<std::map<std::string, Variable>> scopes;
  Function *currentFunction = nullptr;
  mlir::ModuleOp module;
};

} // namespace grand

#endif // GRAND_IMPORT_CSTYLEIMPORTER_H
