#include "languages/Plugins.h"

#include "grand/Core/Transpiler.h"
#include "grand/Emit/CLikeEmitter.h"

using namespace mlir;
using namespace grand;

namespace {

class CSharpEmitter : public CLikeEmitter {
protected:
  std::string nativeBoolStyle() const override { return "pascal"; }
  bool braceOnOwnLine() const override { return true; }

  std::string typeName(Type type) override {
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

  std::string classHeader(const std::string &name) override { return "public class " + name; }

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
    return visibilityOf(ctor) + " " + classNameOf(cls.getInstanceType()) + "(" +
           paramList(ctor, true) + ")";
  }

  std::string methodHeader(FuncOp method) override {
    return visibilityOf(method) + (method.getIsStatic() ? " static " : " ") +
           resultTypeName(method) + " " + nameOf(method, method.getSymName()) + "(" +
           paramList(method, true) + ")";
  }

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
    for (ClassOp cls : module.getOps<ClassOp>()) {
      if (cls == merged)
        continue;
      blank();
      emitClass(cls);
    }
  }
};

TargetProfile makeProfile() {
  TargetProfile profile;
  profile.wrapsInClass = true;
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
  std::string emit(ModuleOp module, const EmitOptions &options) const override {
    return CSharpEmitter().emit(module, options);
  }
};

} // namespace

const LanguagePlugin &grand::csharpPlugin() {
  static const CSharpPlugin plugin;
  return plugin;
}
