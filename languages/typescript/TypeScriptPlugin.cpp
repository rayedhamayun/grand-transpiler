#include "languages/Plugins.h"

#include "grand/Core/Transpiler.h"
#include "grand/Emit/CLikeEmitter.h"

#include "llvm/Support/ErrorHandling.h"

using namespace mlir;
using namespace grand;

namespace {

class TypeScriptEmitter : public CLikeEmitter {
protected:
  std::string nativeBoolStyle() const override { return "lower"; }
  std::string equalsOperator(bool negate) override { return negate ? "!==" : "==="; }

  std::string typeName(Type type) override {
    if (isa<UnionType>(type))
      llvm::report_fatal_error("unions are not printed in TypeScript; the planner removes them");
    if (isa<AnyType>(type))
      return "any";
    if (isa<ClassType>(type))
      return classNameOf(type);
    if (isa<IntType>(type))
      return "number";
    return isa<BoolType>(type) ? "boolean" : "string";
  }

  // A field or variable that starts as null admits null in its type.
  std::string nullableTypeName(Type type) {
    return isa<ClassType>(type) ? typeName(type) + " | null" : typeName(type);
  }

  std::string localDeclaration(VarOp var, const std::string &init) override {
    std::string name = nameOf(var, var.getName());
    if (var.getInit() && var.getInit().getDefiningOp<NullLitOp>())
      return (isReassigned(var) ? "let " : "const ") + name + ": " +
             nullableTypeName(var.getRef().getType().getPointee()) + " = null";
    if (init.empty())
      return "let " + name + ": " + typeName(var.getRef().getType().getPointee());
    // TypeScript would infer the narrower class of an upcast initialiser, and
    // the initialiser's own type for a dynamic variable.
    if (var.getInit().getDefiningOp<UpcastOp>() || var.getInit().getDefiningOp<FromDynamicOp>() ||
        isa<AnyType>(var.getRef().getType().getPointee()))
      return (isReassigned(var) ? "let " : "const ") + name + ": " +
             typeName(var.getRef().getType().getPointee()) + " = " + init;
    return (isReassigned(var) ? "let " : "const ") + name + " = " + init;
  }

  std::string printStatement(const Expr *value, bool isString, bool newline) override {
    if (newline)
      return "console.log(" + (value ? value->text : std::string()) + ")";
    std::string text = value ? value->text : "\"\"";
    return "process.stdout.write(" + (isString ? text : "String(" + text + ")") + ")";
  }

  Expr dynamicToClass(const Expr &value, const std::string &className) override {
    std::string inner = value.precedence < kPrecUnary ? "(" + value.text + ")" : value.text;
    return {"(" + inner + " as " + className + ")", kPrecPrimary};
  }

  Expr stringLength(const Expr &value) override {
    std::string target = value.precedence < kPrecPostfix ? "(" + value.text + ")" : value.text;
    return {target + ".length", kPrecPostfix};
  }

  Expr explicitToString(const Expr &value, Type) override {
    return {"String(" + value.text + ")"};
  }

  Expr divide(const Expr &lhs, const Expr &rhs) override {
    std::string right = rhs.precedence <= kPrecMultiplicative ? "(" + rhs.text + ")" : rhs.text;
    std::string left = lhs.precedence < kPrecMultiplicative ? "(" + lhs.text + ")" : lhs.text;
    return {"Math.trunc(" + left + " / " + right + ")"};
  }

  Expr unsignedShift(const Expr &lhs, const Expr &rhs) override {
    std::string right = rhs.precedence <= kPrecShift ? "(" + rhs.text + ")" : rhs.text;
    std::string left = lhs.precedence < kPrecShift ? "(" + lhs.text + ")" : lhs.text;
    return {"(" + left + " >>> " + right + ") | 0", kPrecBitOr};
  }

  std::string compoundFallback(const std::string &kind, const std::string &target,
                               const Expr &value) override {
    Expr self{target};
    if (kind == "div")
      return target + " = " + divide(self, value).text;
    if (kind == "ushr")
      return target + " = " + unsignedShift(self, value).text;
    return {};
  }

  std::string classHeader(ClassOp cls) override {
    std::string base = baseNameOf(cls);
    return std::string("export ") + (cls.getIsAbstract() ? "abstract " : "") + "class " +
           classNameOf(cls.getInstanceType()) + (base.empty() ? "" : " extends " + base);
  }

  // A derived constructor must call super() before using `this`.
  std::string superInitStatement(SuperInitOp op) override {
    return "super(" + argumentList(op.getArgs()) + ")";
  }

  Expr dynamicTypeTest(const Expr &value, Type type) override {
    if (isa<ClassType>(type))
      return instanceOf(value, classNameOf(type));
    std::string operand = value.precedence < kPrecUnary ? "(" + value.text + ")" : value.text;
    return {"typeof " + operand + " === \"" + typeName(type) + "\"", kPrecEquality};
  }

  // `as` is unchecked in TypeScript, so casts go through a helper that throws
  // as Java and C# do.
  Expr downcast(const Expr &value, Type target) override {
    return {"checkedCast(" + value.text + ", " + typeName(target) + ")"};
  }

  // Uninitialised fields are undefined in TypeScript, so every field gets the
  // value it would have in Java and C#.
  // Public is TypeScript's default and is left unwritten.
  std::string modifiers(Operation *op, bool isStatic, bool isConst) {
    std::string visibility = visibilityOf(op);
    return (visibility == "public" ? "" : visibility + " ") + (isStatic ? "static " : "") +
           (isConst ? "readonly " : "");
  }

  std::string memberVariable(Operation *op, StringRef symbol, Type type, const std::string &init,
                             bool isStatic, bool isConst) {
    // The constructor assigns a readonly field that has no initialiser, as
    // Java requires of `final`.
    if (isConst && !isStatic && init.empty())
      return modifiers(op, isStatic, isConst) + nameOf(op, symbol) + ": " + typeName(type);
    bool mayBeNull = init.empty() || init == "null";
    return modifiers(op, isStatic, isConst) + nameOf(op, symbol) + ": " +
           (mayBeNull ? nullableTypeName(type) : typeName(type)) + " = " +
           (init.empty() ? defaultValue(type) : init);
  }

  std::string fieldDeclaration(FieldOp field, const std::string &init) override {
    return memberVariable(field, field.getSymName(), field.getType(), init, false,
                          field.getIsConst());
  }

  // Unlike Java and C#, TypeScript runs static initialisers when the class is
  // defined, which is before any code that uses it.
  std::string staticFieldDeclaration(GlobalOp global) override {
    std::string init = global.getInit().empty() ? "" : globalInit(global);
    return memberVariable(global, global.getSymName(), global.getType(), init, true,
                          global.getIsConst());
  }

  std::string constructorHeader(FuncOp ctor) override {
    return modifiers(ctor, false, false) + "constructor(" + paramList(ctor, false) + ")";
  }

  std::string methodHeader(FuncOp method) override {
    return modifiers(method, method.getIsStatic(), false) +
           (method.getIsAbstract() ? "abstract " : "") + (isOverride(method) ? "override " : "") +
           nameOf(method, method.getSymName()) + "(" + paramList(method, false) +
           "): " + resultTypeName(method);
  }

  void emitModule(ModuleOp module) override {
    bool first = true;
    bool casts = false;
    module.walk([&](DowncastOp) { casts = true; });
    if (casts) {
      first = false;
      openBlock("function checkedCast<T>(value: object | null, type: abstract new (...args: "
                "never[]) => T): T");
      openBlock("if (value !== null && !(value instanceof type))");
      line("throw new TypeError(\"cannot cast to \" + type.name);");
      closeBlock();
      line("return value as T;");
      closeBlock();
    }
    // Classes come first, base classes before derived ones: top-level code
    // and global initialisers may create objects.
    for (ClassOp cls : classesBaseFirst(module)) {
      if (!first)
        blank();
      first = false;
      emitClass(cls);
    }
    if (!first && !module.getOps<GlobalOp>().empty())
      blank();
    for (GlobalOp global : module.getOps<GlobalOp>()) {
      first = false;
      // TypeScript infers the narrowest type from the initialiser, so a global
      // that starts as null, or is dynamic, is annotated.
      std::string init = globalInit(global);
      std::string annotation;
      if (isa<AnyType>(global.getType()))
        annotation = ": any";
      else if (isa<ClassType>(global.getType()) && init == "null")
        annotation = ": " + nullableTypeName(global.getType());
      line(std::string("export ") + (global.getIsConst() ? "const " : "let ") +
           symbolNames.lookup(global.getSymName()) + annotation + " = " + init + ";");
    }
    for (FuncOp func : module.getOps<FuncOp>()) {
      if (func.getEntry())
        continue;
      if (!first)
        blank();
      first = false;
      std::string result =
          func.getResultTypes().empty() ? "void" : typeName(func.getResultTypes().front());
      openBlock("export function " + symbolNames.lookup(func.getSymName()) + "(" +
                paramList(func, false) + "): " + result);
      emitStatements(func.getBody());
      closeBlock();
    }
    for (FuncOp func : module.getOps<FuncOp>()) {
      if (!func.getEntry())
        continue;
      if (!first)
        blank();
      emitEntry(func);
    }
  }

  // `return` is illegal at module level, so such bodies stay in a function.
  void emitEntry(FuncOp func) {
    bool hasReturn = false;
    func.walk([&](ReturnOp) { hasReturn = true; });
    if (!hasReturn) {
      emitStatements(func.getBody());
      return;
    }
    std::string name = "main";
    while (symbolTaken(name, func.getSymName().str()))
      name += "_";
    openBlock("function " + name + "(): void");
    emitStatements(func.getBody());
    closeBlock();
    blank();
    line(name + "();");
  }

  bool symbolTaken(const std::string &name, const std::string &self) {
    for (auto &entry : symbolNames)
      if (entry.second == name && entry.first() != self)
        return true;
    return false;
  }
};

TargetProfile makeProfile() {
  TargetProfile profile;
  profile.features = {Feature::Classes, Feature::DynamicType, Feature::DynamicTruthiness,
                      Feature::TopLevelStatements, Feature::LocalShadowing};
  profile.nullIsZero = true;
  profile.numbersAreDoubles = true;
  profile.reservedWords = {
      "arguments", "await", "break", "case", "catch", "class", "const", "continue", "debugger",
      "default", "delete", "do", "else", "enum", "eval", "export", "extends", "false", "finally",
      "for", "function", "if", "implements", "import", "in", "instanceof", "interface", "let",
      "new", "null", "package", "private", "protected", "public", "return", "static", "super",
      "switch", "this", "throw", "true", "try", "typeof", "var", "void", "while", "with", "yield"};
  return profile;
}

class TypeScriptPlugin : public LanguagePlugin {
public:
  std::string name() const override { return "typescript"; }
  std::vector<std::string> extensions() const override { return {"ts"}; }
  const TargetProfile &profile() const override {
    static const TargetProfile instance = makeProfile();
    return instance;
  }
  OwningOpRef<ModuleOp> importSource(const std::string &source, const std::string &fileName,
                                     MLIRContext &context, Diagnostics &diagnostics,
                                     const ImportOptions &options) const override {
    return importTypeScript(source, fileName, context, diagnostics, options);
  }
  std::string displayName() const override { return "TypeScript"; }
  SourceCheck checkSource(const std::string &source) const override { return checkTypeScript(source); }
  std::string emit(ModuleOp module, const EmitOptions &options) const override {
    return TypeScriptEmitter().emit(module, options);
  }
};

} // namespace

const LanguagePlugin &grand::typescriptPlugin() {
  static const TypeScriptPlugin plugin;
  return plugin;
}
