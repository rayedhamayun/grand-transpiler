#include "languages/Plugins.h"

#include "grand/Import/CStyleImporter.h"

extern "C" const TSLanguage *tree_sitter_java(void);

using namespace mlir;
using namespace grand;

namespace {

class JavaImporter : public CStyleImporter {
public:
  using CStyleImporter::CStyleImporter;

protected:
  std::string boolStyle() const override { return "lower"; }

  void collectDeclarations(TSNode root) override {
    std::vector<TSNode> classes, topLevel;
    for (TSNode child : namedChildren(root)) {
      std::string k = kind(child);
      if (k == "package_declaration" || k == "import_declaration")
        continue;
      if (k == "class_declaration")
        classes.push_back(child);
      else if (k == "interface_declaration")
        fail(child, "interfaces are not supported yet");
      else if (k == "enum_declaration" || k == "record_declaration")
        fail(child, "enums and records are not supported");
      else
        topLevel.push_back(child); // A compact source file has members at the top level.
    }

    // One class may hold the program: its static members become the module's
    // functions and globals, as in level 1. Every other class, and the
    // program class too if it has objects, becomes a grand class.
    int program = chooseProgramClass(
        classes, [&](TSNode cls) { return hasMethodNamed(cls, "main"); },
        [&](TSNode cls) { return hasModifier(cls, "public"); },
        [&](TSNode cls) { return isStaticOnly(cls); });
    bool programHasObjects = program >= 0 && hasObjects(root, classes[program]);
    for (size_t i = 0; i < classes.size(); ++i)
      if (static_cast<int>(i) != program || programHasObjects)
        addClass(text(field(classes[i], "name")), classes[i]);

    for (TSNode child : topLevel)
      member(child);
    if (program >= 0) {
      className = text(field(classes[program], "name"));
      // Without objects, level 1 reads every member as a global.
      for (TSNode child : namedChildren(field(classes[program], "body")))
        if (!programHasObjects || isStatic(child))
          member(child);
    }
    for (size_t i = 0; i < classes.size(); ++i)
      if (ClassInfo *info = findClass(text(field(classes[i], "name"))))
        instanceClass(*info, classes[i], /*skipStatic=*/static_cast<int>(i) == program);
  }

  bool isStatic(TSNode member) {
    std::string k = kind(member);
    return (k == "field_declaration" || k == "method_declaration") && hasModifier(member, "static");
  }

  bool hasMethodNamed(TSNode cls, const std::string &name) {
    for (TSNode child : namedChildren(field(cls, "body")))
      if (kind(child) == "method_declaration" && text(field(child, "name")) == name)
        return true;
    return false;
  }

  bool isStaticOnly(TSNode cls) {
    if (!ts_node_is_null(field(cls, "superclass")))
      return false;
    for (TSNode child : namedChildren(field(cls, "body")))
      if (!isStatic(child))
        return false;
    return true;
  }

  bool hasObjects(TSNode root, TSNode cls) {
    if (!ts_node_is_null(field(cls, "superclass")))
      return true;
    for (TSNode child : namedChildren(field(cls, "body")))
      if (kind(child) == "constructor_declaration")
        return true;
    return isInstantiated(root, text(field(cls, "name")));
  }

  // Java's package access lets other classes in the file use a member, so only
  // `private` is kept.
  std::string visibility(TSNode member) {
    return hasModifier(member, "private") ? "private" : "";
  }

  void instanceClass(ClassInfo &cls, TSNode node, bool skipStatic) {
    if (!ts_node_is_null(field(node, "interfaces")))
      fail(node, "interfaces are not supported yet");
    if (!ts_node_is_null(field(node, "type_parameters")))
      fail(node, "generic classes are not supported");
    TSNode superclass = field(node, "superclass");
    if (!ts_node_is_null(superclass)) {
      cls.baseName = namedChildren(superclass).at(0);
      if (kind(cls.baseName) != "type_identifier")
        fail(cls.baseName, "generic base classes are not supported");
    }
    cls.isAbstract = hasModifier(node, "abstract");

    for (TSNode child : namedChildren(field(node, "body"))) {
      std::string k = kind(child);
      if (skipStatic && isStatic(child))
        continue;
      if (k == "field_declaration") {
        instanceField(cls, child);
      } else if (k == "method_declaration") {
        TSNode body = field(child, "body");
        bool isAbstract = hasModifier(child, "abstract");
        if (ts_node_is_null(body) && !isAbstract)
          fail(child, "methods without bodies are not supported");
        Function &method = addMethod(cls, text(field(child, "name")));
        method.declaration = child;
        method.body = body;
        method.returnKnown = true;
        method.returnType = parseReturnType(field(child, "type"));
        method.isAbstract = isAbstract;
        method.isStatic = isStatic(child);
        method.visibility = visibility(child);
        parameters(field(child, "parameters"), method);
      } else if (k == "constructor_declaration") {
        TSNode body = field(child, "body");
        auto statements = namedChildren(body);
        Function &ctor = addConstructor(cls);
        if (!statements.empty() && kind(statements[0]) == "explicit_constructor_invocation") {
          if (kind(field(statements[0], "constructor")) != "super")
            fail(statements[0], "constructor chaining with this(...) is not supported yet");
          ctor.superCall = statements[0];
          ctor.superArguments = argumentNodes(field(statements[0], "arguments"));
        }
        ctor.declaration = child;
        ctor.body = body;
        ctor.visibility = visibility(child);
        parameters(field(child, "parameters"), ctor);
      } else if (k == "class_declaration" || k == "interface_declaration" ||
                 k == "enum_declaration" || k == "record_declaration") {
        fail(child, "nested classes are not supported yet");
      } else if (k == "static_initializer" || k == "block") {
        fail(child, "initialiser blocks are not supported");
      } else {
        unsupported(child);
      }
    }
  }

  void instanceField(ClassInfo &cls, TSNode node) {
    TSNode typeNode = field(node, "type");
    Type type = parseType(typeNode);
    if (!type)
      fail(typeNode, "'var' is not allowed for member variables");
    bool isConst = hasModifier(node, "final");
    for (TSNode declarator : fieldAll(node, "declarator")) {
      if (!ts_node_is_null(field(declarator, "dimensions")))
        unsupported(declarator);
      std::string name = text(field(declarator, "name"));
      TSNode value = field(declarator, "value");
      if (isStatic(node))
        addStatic(cls, name, declarator, type, value, isConst).visibility = visibility(node);
      else
        addField(cls, name, declarator, type, value, isConst).visibility = visibility(node);
    }
  }

  void parameters(TSNode list, Function &function) {
    for (TSNode param : namedChildren(list)) {
      if (kind(param) != "formal_parameter")
        unsupported(param);
      Type type = parseType(field(param, "type"));
      if (!type)
        fail(param, "parameters need a type");
      function.paramNames.push_back(text(field(param, "name")));
      function.paramTypes.push_back(type);
    }
  }

  void member(TSNode node) {
    std::string k = kind(node);
    if (k == "method_declaration")
      method(node);
    else if (k == "field_declaration" || k == "local_variable_declaration")
      memberVariable(node);
    else
      unsupported(node);
  }

  bool hasModifier(TSNode node, const std::string &modifier) {
    for (TSNode child : namedChildren(node))
      if (kind(child) == "modifiers")
        return text(child).find(modifier) != std::string::npos;
    return false;
  }

  void memberVariable(TSNode node) {
    TSNode typeNode = field(node, "type");
    Type type = parseType(typeNode);
    if (!type)
      fail(typeNode, "'var' is not allowed for member variables");
    bool isConst = hasModifier(node, "final");
    for (TSNode declarator : fieldAll(node, "declarator")) {
      if (!ts_node_is_null(field(declarator, "dimensions")))
        unsupported(declarator);
      TSNode initializer = field(declarator, "value");
      if (ts_node_is_null(initializer) && isa<StringType>(type))
        fail(declarator, "an uninitialised String member is null, which is not supported");
      addGlobal(text(field(declarator, "name")), declarator, type, initializer, isConst, false);
    }
  }

  void method(TSNode node) {
    TSNode body = field(node, "body");
    if (ts_node_is_null(body))
      fail(node, "methods without bodies are not supported");
    std::string name = text(field(node, "name"));
    bool entryCandidate = name == "main" && kind(field(node, "type")) == "void_type";

    std::vector<std::string> names;
    std::vector<Type> types;
    bool isEntry = entryCandidate;
    auto params = namedChildren(field(node, "parameters"));
    for (TSNode param : params) {
      TSNode typeNode = field(param, "type");
      if (kind(param) != "formal_parameter")
        unsupported(param);
      if (entryCandidate && params.size() == 1 && kind(typeNode) == "array_type")
        continue; // `String[] args`; using it fails as an unknown identifier.
      isEntry = false;
      Type type = parseType(typeNode);
      if (!type)
        fail(param, "parameters need a type");
      names.push_back(text(field(param, "name")));
      types.push_back(type);
    }

    Function &function = addFunction(name);
    function.declaration = node;
    function.body = body;
    function.paramNames = names;
    function.paramTypes = types;
    function.returnKnown = true;
    function.returnType = parseReturnType(field(node, "type"));
    function.isEntry = isEntry;
  }

  Type parseReturnType(TSNode node) {
    return kind(node) == "void_type" ? Type() : parseType(node);
  }

  Type boxedType(const std::string &name) override {
    if (name == "Integer" || name == "int")
      return intType();
    if (name == "Boolean" || name == "boolean")
      return boolType();
    if (name == "String")
      return stringType();
    return nullptr;
  }

  // Java gives `c ? "a" : 1` the common reference type of its arms.
  bool mixedTernaryIsDynamic() const override { return true; }

  Type parseType(TSNode node) override {
    std::string name = text(node);
    if (name == "int")
      return intType();
    if (name == "boolean")
      return boolType();
    if (name == "String")
      return stringType();
    // An Object variable holds a value of any type, tested with instanceof
    // and cast before use: grand's dynamic value.
    if (name == "Object")
      return anyType();
    if (name == "var")
      return nullptr;
    if (findClass(name))
      return classType(name);
    fail(node, "unsupported type '" + name + "'");
  }

  void importLocalDeclaration(TSNode node) override {
    Type type = parseType(field(node, "type"));
    bool isConst = hasModifier(node, "final");
    for (TSNode declarator : fieldAll(node, "declarator")) {
      if (!ts_node_is_null(field(declarator, "dimensions")))
        unsupported(declarator);
      declareVariable(declarator, text(field(declarator, "name")), type,
                      field(declarator, "value"), isConst);
    }
  }

  Value importCall(TSNode node) override {
    TSNode objectNode = field(node, "object");
    std::string method = text(field(node, "name"));
    auto args = argumentNodes(field(node, "arguments"));
    Location l = loc(node);

    if (ts_node_is_null(objectNode))
      return callFunction(node, method, args);
    if (kind(objectNode) == "super")
      return superCall(node, method, args);
    std::string object = text(objectNode);
    if (isSelf(object))
      return callFunction(node, method, args);
    Value result;
    if (tryClassCall(node, objectNode, method, args, result))
      return result;

    if (object == "System.out" || object == "IO") {
      if (method != "println" && method != "print")
        unsupported(node);
      if (args.size() > 1)
        fail(node, "print takes at most one argument");
      Value value = args.empty() ? Value() : requiredExpr(args[0]);
      print(l, value, method == "println");
      return nullptr;
    }
    if ((object == "String" && method == "valueOf") ||
        ((object == "Integer" || object == "Boolean") && method == "toString")) {
      if (args.size() != 1)
        unsupported(node);
      return toStringValue(l, requiredExpr(args[0]));
    }

    Value receiver = requiredExpr(objectNode);
    if (isa<ClassType>(receiver.getType()))
      return methodCall(node, receiver, method, args);
    if (method == "length" && args.empty() && isa<StringType>(receiver.getType()))
      return StrLenOp::create(builder, l, intType(), receiver);
    if (method == "equals" && args.size() == 1 && isa<StringType>(receiver.getType())) {
      Value rhs = requiredExpr(args[0]);
      if (isa<StringType>(rhs.getType()))
        return StrEqOp::create(builder, l, boolType(), receiver, rhs);
    }
    if (isa<AnyType>(receiver.getType())) {
      // Object's equals compares values, as dynamic equality does.
      if (method == "equals" && args.size() == 1)
        return binary(node, "==", receiver, requiredExpr(args[0]));
      if (method == "toString" && args.empty())
        return toStringValue(l, receiver);
    }
    unsupported(node);
  }

  Value importSpecialBinary(TSNode node) override {
    std::string op = operatorOf(node);
    if (op != "==" && op != "!=")
      return nullptr;
    Value lhs = requiredExpr(field(node, "left"));
    Value rhs = requiredExpr(field(node, "right"));
    if (isa<StringType>(lhs.getType()))
      warn(node, "'" + op + "' on Strings compares references; treated as value equality");
    bool isNull = text(field(node, "left")) == "null" || text(field(node, "right")) == "null";
    if ((isa<AnyType>(lhs.getType()) || isa<AnyType>(rhs.getType())) && !isNull)
      warn(node, "'" + op + "' on Objects compares references; treated as value equality");
    return binary(node, op, lhs, rhs);
  }
};

} // namespace

OwningOpRef<ModuleOp> grand::importJava(const std::string &source, const std::string &fileName,
                                        MLIRContext &context, Diagnostics &diagnostics,
                                const ImportOptions &options) {
  JavaImporter importer(source, fileName, context, diagnostics);
  importer.setProgramClass(options.programClass);
  return importer.run(tree_sitter_java(), "java");
}

SourceCheck grand::checkJava(const std::string &source) {
  return checkSourceText(tree_sitter_java(), source);
}
