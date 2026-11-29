#include "languages/Plugins.h"

#include "grand/Core/Transpiler.h"
#include "grand/Emit/CLikeEmitter.h"

#include "llvm/Support/ErrorHandling.h"

using namespace mlir;
using namespace grand;

namespace {

class CSharpEmitter : public CLikeEmitter {
protected:
  std::string nativeBoolStyle() const override { return "pascal"; }
  bool braceOnOwnLine() const override { return true; }

  std::string typeName(Type type) override {
    if (isa<UnionType>(type))
      llvm::report_fatal_error("C# has no union types; the planner removes them");
    if (isa<AnyType>(type))
      return "dynamic";
    if (isa<ClassType>(type))
      return classNameOf(type);
    if (isa<IntType>(type))
      return "int";
    return isa<BoolType>(type) ? "bool" : "string";
  }

  static bool isLiteral(Value value) {
    return value && value.getDefiningOp() &&
           isa<IntLitOp, BoolLitOp, StrLitOp>(value.getDefiningOp());
  }

  std::string localDeclaration(VarOp var, const std::string &init) override {
    // `const` needs a compile-time constant; other values are simply locals.
    std::string declaration = var.getIsConst() && isLiteral(var.getInit()) ? "const " : "";
    declaration += typeName(var.getRef().getType().getPointee()) + " " + nameOf(var, var.getName());
    return init.empty() ? declaration : declaration + " = " + init;
  }

  std::string printStatement(const Expr *value, bool, bool newline) override {
    return std::string("Console.") + (newline ? "WriteLine(" : "Write(") +
           (value ? value->text : "") + ")";
  }

  Expr stringLength(const Expr &value) override {
    std::string target = value.precedence < kPrecPostfix ? "(" + value.text + ")" : value.text;
    return {target + ".Length", kPrecPostfix};
  }

  Expr explicitToString(const Expr &value, Type) override {
    std::string target = value.precedence < kPrecPostfix ? "(" + value.text + ")" : value.text;
    return {target + ".ToString()"};
  }

  std::string classHeader(ClassOp cls) override {
    std::string base = baseNameOf(cls);
    return std::string("public ") + (cls.getIsAbstract() ? "abstract " : "") + "class " +
           classNameOf(cls.getInstanceType()) + (base.empty() ? "" : " : " + base);
  }

  // The call moves into the constructor's header as `: base(...)`.
  std::string superInitStatement(SuperInitOp) override { return ""; }
  std::string superKeyword() const override { return "base"; }
  std::string superArgument(Value arg) override {
    if (isa<AnyType>(arg.getType()))
      return "(object)" + text(arg, kPrecUnary);
    return text(arg);
  }

  Expr instanceOf(const Expr &value, const std::string &className) override {
    std::string inner = value.precedence < kPrecRelational ? "(" + value.text + ")" : value.text;
    return {inner + " is " + className, kPrecRelational};
  }

  Expr dynamicToClass(const Expr &value, const std::string &className) override {
    std::string inner = value.precedence < kPrecUnary ? "(" + value.text + ")" : value.text;
    return {"(" + className + ")" + inner, kPrecUnary};
  }

  Expr dynamicInTernary(const Expr &value) override {
    // `(dynamic)-1` would subtract from a variable named dynamic.
    bool sign = !value.text.empty() && (value.text[0] == '-' || value.text[0] == '+');
    std::string inner =
        value.precedence < kPrecUnary || sign ? "(" + value.text + ")" : value.text;
    return {"(dynamic)" + inner, kPrecUnary};
  }

  // `==` on dynamic values throws when their run-time types have no operator,
  // such as an int and a string; object.Equals compares them as TypeScript's
  // === does.
  Expr dynamicEquals(const Expr &lhs, const Expr &rhs, bool negate) override {
    // Comparing with null never throws.
    if (lhs.text == "null" || rhs.text == "null")
      return CLikeEmitter::dynamicEquals(lhs, rhs, negate);
    std::string call = "object.Equals(" + lhs.text + ", " + rhs.text + ")";
    return negate ? Expr{"!" + call, kPrecUnary} : Expr{call, kPrecPostfix};
  }

  Expr dynamicTypeTest(const Expr &value, Type type) override {
    std::string inner = value.precedence < kPrecRelational ? "(" + value.text + ")" : value.text;
    return {inner + " is " + typeName(type), kPrecRelational};
  }

  Expr downcast(const Expr &value, Type target) override {
    std::string inner = value.precedence < kPrecUnary ? "(" + value.text + ")" : value.text;
    return {"(" + typeName(target) + ")" + inner, kPrecUnary};
  }

  // C# needs one arm of `?:` to convert to the other's type.
  Expr upcastInTernary(const Expr &value, Type target) override {
    return downcast(value, target);
  }

  // C# methods are virtual only when marked.
  std::string dispatchModifier(FuncOp method) {
    if (method.getIsAbstract())
      return "abstract ";
    if (isOverride(method))
      return "override ";
    return isOverridden(method) ? "virtual " : "";
  }

  // `const` needs a compile-time constant; other constants are `static readonly`.
  std::string globalDeclaration(GlobalOp global, const std::string &visibility) {
    Region &init = global.getInit();
    bool literal = !init.empty() && isLiteral(regionValue(init));
    std::string modifier = !global.getIsConst() ? "static " : literal ? "const " : "static readonly ";
    return visibility + " " + modifier + typeName(global.getType()) + " " +
           nameOf(global, global.getSymName()) + " = " + globalInit(global);
  }

  std::string staticFieldDeclaration(GlobalOp global) override {
    return globalDeclaration(global, visibilityOf(global));
  }

  std::string fieldDeclaration(FieldOp field, const std::string &init) override {
    std::string declaration = visibilityOf(field) + " " + (field.getIsConst() ? "readonly " : "") +
                              typeName(field.getType()) + " " +
                              nameOf(field, field.getSymName());
    return init.empty() ? declaration : declaration + " = " + init;
  }

  std::string constructorHeader(FuncOp ctor) override {
    auto cls = cast<ClassOp>(ctor->getParentOp());
    std::string header = visibilityOf(ctor) + " " + classNameOf(cls.getInstanceType()) + "(" +
                         paramList(ctor, true) + ")";
    for (Operation &op : ctor.getBody().front())
      if (auto init = dyn_cast<SuperInitOp>(op))
        if (!init.getArgs().empty())
          header += " : base(" + argumentList(init.getArgs()) + ")";
    return header;
  }

  std::string methodHeader(FuncOp method) override {
    return visibilityOf(method) + (method.getIsStatic() ? " static " : " ") +
           dispatchModifier(method) + resultTypeName(method) + " " +
           nameOf(method, method.getSymName()) + "(" + paramList(method, true) + ")";
  }

  bool wrapsModuleInClass() const override { return true; }
  bool initialisersMayUseThis() const override { return false; }

  void emitModule(ModuleOp module) override {
    line("using System;");
    blank();
    ClassOp merged = mergedClass(module);
    openBlock("public class " + className);
    bool first = true;
    for (GlobalOp global : module.getOps<GlobalOp>()) {
      first = false;
      line(globalDeclaration(global, "public") + ";");
    }
    if (merged)
      emitClassMembers(merged, first);
    for (FuncOp func : module.getOps<FuncOp>()) {
      if (!first)
        blank();
      first = false;
      std::string result =
          func.getResultTypes().empty() ? "void" : typeName(func.getResultTypes().front());
      if (func.getEntry())
        openBlock("public static void Main()");
      else
        openBlock("public static " + result + " " + symbolNames.lookup(func.getSymName()) + "(" +
                  paramList(func, true) + ")");
      emitStatements(func.getBody());
      closeBlock();
    }
    closeBlock();
    for (ClassOp cls : classesBaseFirst(module)) {
      if (cls == merged)
        continue;
      blank();
      emitClass(cls);
    }
  }
};

TargetProfile makeProfile() {
  TargetProfile profile;
  // C# has no truthiness: `if (d)` throws unless d holds a bool.
  profile.features = {Feature::Classes, Feature::FunctionOverloads,
                      Feature::ConstructorOverloads, Feature::DynamicType};
  profile.boolTextStyle = "pascal";
  profile.nullText = "";
  profile.wrapsInClass = true;
  profile.fieldInitBeforeBase = true;
  profile.reservedEscapePrefix = "@";
  profile.reservedWords = {
      "abstract", "as", "base", "bool", "break", "byte", "case", "catch", "char", "checked",
      "class", "const", "continue", "decimal", "default", "delegate", "do", "double", "else",
      "enum", "event", "explicit", "extern", "false", "finally", "fixed", "float", "for",
      "foreach", "goto", "if", "implicit", "in", "int", "interface", "internal", "is", "lock",
      "long", "namespace", "new", "null", "object", "operator", "out", "override", "params",
      "private", "protected", "public", "readonly", "ref", "return", "sbyte", "sealed", "short",
      "sizeof", "stackalloc", "static", "string", "struct", "switch", "this", "throw", "true",
      "try", "typeof", "uint", "ulong", "unchecked", "unsafe", "ushort", "using", "virtual",
      "void", "volatile", "while"};
  return profile;
}

class CSharpPlugin : public LanguagePlugin {
public:
  std::string name() const override { return "csharp"; }
  std::vector<std::string> extensions() const override { return {"cs"}; }
  const TargetProfile &profile() const override {
    static const TargetProfile instance = makeProfile();
    return instance;
  }
  OwningOpRef<ModuleOp> importSource(const std::string &source, const std::string &fileName,
                                     MLIRContext &context, Diagnostics &diagnostics,
                                     const ImportOptions &options) const override {
    return importCSharp(source, fileName, context, diagnostics, options);
  }
  std::string displayName() const override { return "C#"; }
  SourceCheck checkSource(const std::string &source) const override { return checkCSharp(source); }
  std::string emit(ModuleOp module, const EmitOptions &options) const override {
    return CSharpEmitter().emit(module, options);
  }
};

} // namespace

const LanguagePlugin &grand::csharpPlugin() {
  static const CSharpPlugin plugin;
  return plugin;
}
