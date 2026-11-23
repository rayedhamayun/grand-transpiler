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

    // Classes with objects become grand classes. A class of only static
    // members becomes the module's globals and functions.
    std::vector<TSNode> staticClasses;
    for (TSNode cls : classes) {
      if (hasInstances(root, cls, classes.size()))
        addClass(text(field(cls, "name")), cls);
      else
        staticClasses.push_back(cls);
    }
    if (staticClasses.size() > 1)
      fail(staticClasses[1], "only one class of static members is supported; the others "
                             "need a constructor or instance members");

    for (TSNode child : topLevel)
      member(child);
    if (!staticClasses.empty()) {
      className = text(field(staticClasses[0], "name"));
      for (TSNode child : namedChildren(field(staticClasses[0], "body")))
        member(child);
    }
    for (TSNode cls : classes)
      if (ClassInfo *info = findClass(text(field(cls, "name"))))
        instanceClass(*info, cls);
  }

  // A lone class that is never instantiated keeps level 1's reading, where
  // members act as globals even without `static`.
  bool hasInstances(TSNode root, TSNode cls, size_t classCount) {
    for (TSNode child : namedChildren(field(cls, "body"))) {
      std::string k = kind(child);
      if (k == "constructor_declaration")
        return true;
      if ((k == "field_declaration" || k == "method_declaration") && classCount > 1 &&
          !hasModifier(child, "static"))
        return true;
    }
    return isInstantiated(root, text(field(cls, "name")));
  }

  void instanceClass(ClassInfo &cls, TSNode node) {
    if (!ts_node_is_null(field(node, "superclass")) || !ts_node_is_null(field(node, "interfaces")))
      fail(node, "inheritance is not supported yet");
    if (!ts_node_is_null(field(node, "type_parameters")))
      fail(node, "generic classes are not supported");
    if (hasModifier(node, "abstract"))
      fail(node, "abstract classes are not supported yet");

    for (TSNode child : namedChildren(field(node, "body"))) {
      std::string k = kind(child);
      if ((k == "field_declaration" || k == "method_declaration") && hasModifier(child, "static"))
        fail(child, "static members of a class with objects are not supported yet");
      if (k == "field_declaration") {
        instanceField(cls, child);
      } else if (k == "method_declaration") {
        TSNode body = field(child, "body");
        if (ts_node_is_null(body))
          fail(child, "methods without bodies are not supported");
        Function &method = addMethod(cls, text(field(child, "name")));
        method.declaration = child;
        method.body = body;
        method.returnKnown = true;
        method.returnType = parseReturnType(field(child, "type"));
        parameters(field(child, "parameters"), method);
      } else if (k == "constructor_declaration") {
        TSNode body = field(child, "body");
        auto statements = namedChildren(body);
        if (!statements.empty() && kind(statements[0]) == "explicit_constructor_invocation")
          fail(statements[0], "constructor chaining with this(...) or super(...) is not "
                              "supported yet");
        Function &ctor = addConstructor(cls);
        ctor.declaration = child;
        ctor.body = body;
        parameters(field(child, "parameters"), ctor);
      } else if (k == "class_declaration" || k == "interface_declaration" ||
                 k == "enum_declaration" || k == "record_declaration") {
        fail(child, "nested classes are not supported yet");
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
      addField(cls, text(field(declarator, "name")), declarator, type,
               field(declarator, "value"), isConst);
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

  Type parseType(TSNode node) override {
    std::string name = text(node);
    if (name == "int")
      return intType();
    if (name == "boolean")
      return boolType();
    if (name == "String")
      return stringType();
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
    std::string object = text(objectNode);
    if (isSelf(object))
      return callFunction(node, method, args);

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
    return binary(node, op, lhs, rhs);
  }
};

} // namespace

OwningOpRef<ModuleOp> grand::importJava(const std::string &source, const std::string &fileName,
                                        MLIRContext &context, Diagnostics &diagnostics) {
  JavaImporter importer(source, fileName, context, diagnostics);
  return importer.run(tree_sitter_java(), "java");
}
