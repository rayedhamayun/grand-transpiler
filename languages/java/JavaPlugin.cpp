#include "languages/Plugins.h"

#include "grand/Core/Transpiler.h"
#include "grand/Emit/CLikeEmitter.h"

#include "llvm/Support/ErrorHandling.h"

using namespace mlir;
using namespace grand;

namespace {

class JavaEmitter : public CLikeEmitter {
protected:
  std::string nativeBoolStyle() const override { return "lower"; }

  std::string typeName(Type type) override {
    if (isa<AnyType, UnionType>(type))
      llvm::report_fatal_error("Java has no dynamic or union types; the planner removes them");
    if (isa<ClassType>(type))
      return classNameOf(type);
    if (isa<IntType>(type))
      return "int";
    return isa<BoolType>(type) ? "boolean" : "String";
  }

  std::string localDeclaration(VarOp var, const std::string &init) override {
    std::string declaration = var.getIsConst() ? "final " : "";
    declaration += typeName(var.getRef().getType().getPointee()) + " " + nameOf(var, var.getName());
    return init.empty() ? declaration : declaration + " = " + init;
  }

  std::string printStatement(const Expr *value, bool, bool newline) override {
    return std::string("System.out.") + (newline ? "println(" : "print(") +
           (value ? value->text : "") + ")";
  }

  Expr stringEquals(const Expr &lhs, const Expr &rhs, bool negate) override {
    std::string left = lhs.precedence < kPrecPostfix ? "(" + lhs.text + ")" : lhs.text;
    std::string call = left + ".equals(" + rhs.text + ")";
    return negate ? Expr{"!" + call, kPrecUnary} : Expr{call, kPrecPostfix};
  }

  Expr stringLength(const Expr &value) override {
    std::string target = value.precedence < kPrecPostfix ? "(" + value.text + ")" : value.text;
    return {target + ".length()", kPrecPostfix};
  }

  Expr explicitToString(const Expr &value, Type) override {
    return {"String.valueOf(" + value.text + ")"};
  }

  // Classes other than the program's are package-private, as Java allows
  // only one public class in a file.
  std::string classHeader(ClassOp cls) override {
    std::string base = baseNameOf(cls);
    return std::string(cls.getIsAbstract() ? "abstract " : "") + "class " +
           classNameOf(cls.getInstanceType()) + (base.empty() ? "" : " extends " + base);
  }

  std::string methodAnnotation(FuncOp func) override {
    return isOverride(func) ? "@Override" : "";
  }

  // Java calls the base constructor without arguments by itself.
  std::string superInitStatement(SuperInitOp op) override {
    return op.getArgs().empty() ? "" : "super(" + argumentList(op.getArgs()) + ")";
  }

  Expr downcast(const Expr &value, Type target) override {
    std::string inner = value.precedence < kPrecUnary ? "(" + value.text + ")" : value.text;
    return {"(" + typeName(target) + ") " + inner, kPrecUnary};
  }

  std::string globalDeclaration(GlobalOp global, const std::string &visibility) {
    return visibility + " static " + (global.getIsConst() ? "final " : "") +
           typeName(global.getType()) + " " + nameOf(global, global.getSymName()) + " = " +
           globalInit(global);
  }

  std::string staticFieldDeclaration(GlobalOp global) override {
    return globalDeclaration(global, visibilityOf(global));
  }

  std::string fieldDeclaration(FieldOp field, const std::string &init) override {
    std::string declaration = visibilityOf(field) + " " + (field.getIsConst() ? "final " : "") +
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
           (method.getIsAbstract() ? "abstract " : "") + resultTypeName(method) + " " +
           nameOf(method, method.getSymName()) + "(" + paramList(method, true) + ")";
  }

  bool wrapsModuleInClass() const override { return true; }

  void emitModule(ModuleOp module) override {
    ClassOp merged = mergedClass(module);
    openBlock("public class " + className);
    bool first = true;
    auto separate = [&] {
      if (!first)
        blank();
      first = false;
    };
    for (GlobalOp global : module.getOps<GlobalOp>()) {
      first = false;
      line(globalDeclaration(global, "public") + ";");
    }
    if (merged)
      emitClassMembers(merged, first);
    for (FuncOp func : module.getOps<FuncOp>()) {
      separate();
      std::string result =
          func.getResultTypes().empty() ? "void" : typeName(func.getResultTypes().front());
      if (func.getEntry())
        openBlock("public static void main(String[] args)");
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
  profile.features = {Feature::Classes, Feature::FunctionOverloads,
                      Feature::ConstructorOverloads, Feature::SharedMemberNames};
  profile.wrapsInClass = true;
  profile.reservedWords = {
      "abstract", "assert", "boolean", "break", "byte", "case", "catch", "char", "class", "const",
      "continue", "default", "do", "double", "else", "enum", "extends", "false", "final",
      "finally", "float", "for", "goto", "if", "implements", "import", "instanceof", "int",
      "interface", "long", "native", "new", "null", "package", "private", "protected", "public",
      "return", "short", "static", "strictfp", "super", "switch", "synchronized", "this", "throw",
      "throws", "transient", "true", "try", "void", "volatile", "while", "_"};
  return profile;
}

class JavaPlugin : public LanguagePlugin {
public:
  std::string name() const override { return "java"; }
  std::vector<std::string> extensions() const override { return {"java"}; }
  const TargetProfile &profile() const override {
    static const TargetProfile instance = makeProfile();
    return instance;
  }
  OwningOpRef<ModuleOp> importSource(const std::string &source, const std::string &fileName,
                                     MLIRContext &context, Diagnostics &diagnostics,
                                     const ImportOptions &options) const override {
    return importJava(source, fileName, context, diagnostics, options);
  }
  std::string displayName() const override { return "Java"; }
  SourceCheck checkSource(const std::string &source) const override { return checkJava(source); }
  std::string emit(ModuleOp module, const EmitOptions &options) const override {
    return JavaEmitter().emit(module, options);
  }
};

} // namespace

const LanguagePlugin &grand::javaPlugin() {
  static const JavaPlugin plugin;
  return plugin;
}
