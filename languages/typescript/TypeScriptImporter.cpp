#include "languages/Plugins.h"

#include "grand/Import/CStyleImporter.h"

extern "C" const TSLanguage *tree_sitter_typescript(void);

using namespace mlir;
using namespace grand;

namespace {

class TypeScriptImporter : public CStyleImporter {
public:
  using CStyleImporter::CStyleImporter;

protected:
  std::string boolStyle() const override { return "lower"; }
  bool divisionCanBeFractional() const override { return true; }

  bool implicitThis() const override { return false; }

  static TSNode unexported(TSNode node) {
    if (kind(node) == "export_statement") {
      TSNode declaration = field(node, "declaration");
      if (!ts_node_is_null(declaration))
        return declaration;
    }
    return node;
  }

  void collectDeclarations(TSNode root) override {
    std::vector<TSNode> statements;
    std::set<std::string> usedInFunctions;

    // Every class is registered first so annotations can name any of them.
    for (TSNode child : namedChildren(root)) {
      TSNode declaration = unexported(child);
      std::string k = kind(declaration);
      if (k == "class_declaration")
        addClass(text(field(declaration, "name")), declaration);
      else if (k == "abstract_class_declaration")
        fail(declaration, "abstract classes are not supported yet");
      else if (k == "interface_declaration")
        fail(declaration, "interfaces are not supported yet");
    }

    for (TSNode child : namedChildren(root)) {
      if (kind(child) == "export_statement") {
        TSNode declaration = field(child, "declaration");
        if (ts_node_is_null(declaration))
          unsupported(child);
        child = declaration;
      }
      if (kind(child) == "class_declaration") {
        classMembers(*findClass(text(field(child, "name"))), child);
        collectIdentifiers(field(child, "body"), usedInFunctions);
      } else if (kind(child) == "function_declaration") {
        function(child);
        collectIdentifiers(field(child, "body"), usedInFunctions);
      } else {
        statements.push_back(child);
      }
    }
    if (statements.empty())
      return;

    // Top-level variables that functions read become globals.
    std::vector<TSNode> declarations;
    for (TSNode statement : statements)
      if (kind(statement) == "lexical_declaration" || kind(statement) == "variable_declaration")
        for (TSNode declarator : declarators(statement))
          declarations.push_back(declarator);
    std::vector<TSNode> initializers;
    for (TSNode declarator : declarations)
      initializers.push_back(field(declarator, "value"));
    promoteDependencies(initializers, usedInFunctions,
                        [&](size_t i) { return text(field(declarations[i], "name")); });

    bool sawStatement = false;
    bool needsEntry = false;
    std::vector<TSNode> executable;
    for (TSNode statement : statements) {
      std::string k = kind(statement);
      if (k != "lexical_declaration" && k != "variable_declaration") {
        sawStatement = true;
        needsEntry = true;
        executable.push_back(statement);
        continue;
      }
      bool isConst = text(statement).rfind("const", 0) == 0;
      for (TSNode declarator : declarators(statement)) {
        std::string name = text(field(declarator, "name"));
        if (!usedInFunctions.count(name)) {
          needsEntry = true;
          continue;
        }
        TSNode typeNode = field(declarator, "type");
        Type type = ts_node_is_null(typeNode) ? Type() : parseType(typeNode);
        addGlobal(name, declarator, type, field(declarator, "value"), isConst, sawStatement);
        needsEntry = needsEntry || sawStatement;
      }
      executable.push_back(statement);
    }
    if (!needsEntry)
      return;

    Function &entry = addFunction("__entry");
    entry.declaration = statements[0];
    entry.statements = executable;
    entry.isEntry = true;
    entry.isTopLevel = true;
    entry.returnKnown = true;
  }

  std::vector<TSNode> declarators(TSNode declaration) {
    std::vector<TSNode> out;
    for (TSNode child : namedChildren(declaration))
      if (kind(child) == "variable_declarator")
        out.push_back(child);
    return out;
  }

  void function(TSNode node) {
    Function &function = addFunction(text(field(node, "name")));
    function.declaration = node;
    function.body = field(node, "body");
    parameters(field(node, "parameters"), function);
    returnType(node, function);
  }

  void parameters(TSNode list, Function &function) {
    for (TSNode param : namedChildren(list)) {
      if (kind(param) != "required_parameter")
        unsupported(param);
      for (TSNode child : namedChildren(param))
        if (kind(child) == "accessibility_modifier" || kind(child) == "override_modifier")
          fail(param, "parameter properties are not supported; declare the field and "
                      "assign it in the constructor");
      if (hasKeyword(param, "readonly"))
        fail(param, "parameter properties are not supported; declare the field and assign "
                    "it in the constructor");
      TSNode typeNode = field(param, "type");
      if (ts_node_is_null(typeNode))
        fail(param, "parameters need a type annotation");
      function.paramNames.push_back(text(field(param, "pattern")));
      function.paramTypes.push_back(parseType(typeNode));
    }
  }

  void returnType(TSNode node, Function &function) {
    TSNode returns = field(node, "return_type");
    if (!ts_node_is_null(returns)) {
      function.returnKnown = true;
      function.returnType = isVoid(returns) ? Type() : parseType(returns);
    }
  }

  // True if `keyword` is one of the node's unnamed tokens, such as `static`.
  static bool hasKeyword(TSNode node, const std::string &keyword) {
    uint32_t count = ts_node_child_count(node);
    for (uint32_t i = 0; i < count; ++i) {
      TSNode child = ts_node_child(node, i);
      if (!ts_node_is_named(child) && kind(child) == keyword)
        return true;
    }
    return false;
  }

  // `private` and `protected` are checked only by the compiler, as Java and C#
  // check theirs, so they carry over unchanged.
  std::string visibility(TSNode member) {
    for (TSNode child : namedChildren(member))
      if (kind(child) == "accessibility_modifier" && text(child) != "public")
        return text(child);
    return "";
  }

  void classMembers(ClassInfo &cls, TSNode node) {
    for (TSNode child : namedChildren(node)) {
      if (kind(child) == "class_heritage")
        fail(child, "inheritance is not supported yet");
      if (kind(child) == "type_parameters")
        fail(child, "generic classes are not supported");
    }
    for (TSNode member : namedChildren(field(node, "body"))) {
      std::string k = kind(member);
      bool isStatic = hasKeyword(member, "static");
      if (k == "public_field_definition") {
        TSNode name = field(member, "name");
        if (kind(name) == "private_property_identifier")
          fail(name, "#private fields are not supported; use the private keyword");
        if (kind(name) != "property_identifier")
          unsupported(name);
        if (hasKeyword(member, "declare") || hasKeyword(member, "?") ||
            hasKeyword(member, "!") || hasKeyword(member, "abstract"))
          unsupported(member);
        TSNode typeNode = field(member, "type");
        TSNode value = field(member, "value");
        if (ts_node_is_null(typeNode) && ts_node_is_null(value))
          fail(member, "fields need a type annotation or an initialiser");
        Type type = ts_node_is_null(typeNode) ? Type() : parseType(typeNode);
        bool readOnly = hasKeyword(member, "readonly");
        if (isStatic)
          addStatic(cls, text(name), member, type, value, readOnly).visibility = visibility(member);
        else
          addField(cls, text(name), member, type, value, readOnly).visibility = visibility(member);
      } else if (k == "method_definition") {
        for (const char *keyword : {"get", "set", "async", "*"})
          if (hasKeyword(member, keyword))
            fail(member, "accessors, async and generator methods are not supported");
        TSNode name = field(member, "name");
        if (kind(name) == "private_property_identifier")
          fail(name, "#private methods are not supported; use the private keyword");
        if (kind(name) != "property_identifier")
          unsupported(name);
        bool isCtor = text(name) == "constructor";
        if (isCtor && !cls.constructors.empty())
          fail(member, "a class can have only one constructor");
        Function &method = isCtor ? addConstructor(cls) : addMethod(cls, text(name));
        method.isStatic = isStatic && !isCtor;
        method.visibility = visibility(member);
        method.declaration = member;
        method.body = field(member, "body");
        parameters(field(member, "parameters"), method);
        if (!isCtor)
          returnType(member, method);
      } else if (k == "method_signature") {
        fail(member, "overload signatures are not supported");
      } else {
        unsupported(member);
      }
    }
  }

  static std::string annotationText(const std::string &annotation) {
    size_t start = annotation.find_first_not_of(": \t");
    return start == std::string::npos ? "" : annotation.substr(start);
  }

  bool isVoid(TSNode node) { return annotationText(text(node)) == "void"; }

  Type parseType(TSNode node) override {
    std::string name = annotationText(text(node));
    if (name == "number")
      return intType();
    if (name == "boolean")
      return boolType();
    if (name == "string")
      return stringType();
    // `T | null` is how TypeScript spells an object reference that may be null.
    size_t bar = name.find('|');
    if (bar != std::string::npos) {
      std::string left = trim(name.substr(0, bar)), right = trim(name.substr(bar + 1));
      std::string other = left == "null" ? right : right == "null" ? left : "";
      if (findClass(other))
        return classType(other);
    }
    if (findClass(name))
      return classType(name);
    fail(node, "unsupported type '" + name + "'");
  }

  static std::string trim(const std::string &value) {
    size_t start = value.find_first_not_of(" \t\r\n");
    size_t end = value.find_last_not_of(" \t\r\n");
    return start == std::string::npos ? "" : value.substr(start, end - start + 1);
  }

  void importLocalDeclaration(TSNode node) override {
    bool isConst = text(node).rfind("const", 0) == 0;
    for (TSNode declarator : declarators(node)) {
      TSNode nameNode = field(declarator, "name");
      if (kind(nameNode) != "identifier")
        unsupported(nameNode);
      TSNode typeNode = field(declarator, "type");
      Type type = ts_node_is_null(typeNode) ? Type() : parseType(typeNode);
      declareVariable(declarator, text(nameNode), type, field(declarator, "value"), isConst);
    }
  }

  // `Math.trunc(a / b)` is integer division; bare `/` is assumed exact.
  Value truncate(TSNode node, TSNode argument) {
    TSNode inner = unwrapParens(argument);
    if (kind(inner) == "binary_expression" && operatorOf(inner) == "/") {
      Value lhs = requiredExpr(field(inner, "left"));
      Value rhs = requiredExpr(field(inner, "right"));
      return binary(node, "/", lhs, rhs);
    }
    return requiredExpr(argument);
  }

  Value importCall(TSNode node) override {
    TSNode callee = field(node, "function");
    auto args = argumentNodes(field(node, "arguments"));
    Location l = loc(node);

    if (kind(callee) == "identifier") {
      std::string name = text(callee);
      if (name == "String" && args.size() == 1)
        return toStringValue(l, requiredExpr(args[0]));
      return callFunction(node, name, args);
    }
    if (kind(callee) != "member_expression")
      unsupported(node);

    TSNode objectNode = field(callee, "object");
    std::string object = text(objectNode);
    std::string method = text(field(callee, "property"));

    if (object == "console" && method == "log") {
      // console.log separates its arguments with spaces.
      Value line;
      for (TSNode arg : args) {
        Value value = requiredExpr(arg);
        line = line ? concat(l, concat(l, line, stringLiteral(l, " ")), value) : value;
      }
      print(l, line, true);
      return nullptr;
    }
    if (object == "process.stdout" && method == "write" && args.size() == 1) {
      print(l, requiredExpr(args[0]), false);
      return nullptr;
    }
    if (object == "Math" && method == "trunc" && args.size() == 1)
      return truncate(node, args[0]);
    Value result;
    if (tryClassCall(node, objectNode, method, args, result))
      return result;
    Value receiver = requiredExpr(objectNode);
    if (isa<ClassType>(receiver.getType()))
      return methodCall(node, receiver, method, args);
    if (method == "toString" && args.empty())
      return toStringValue(l, receiver);
    unsupported(node);
  }

  // `(a >>> b) | 0` is how TypeScript spells a signed 32-bit logical shift.
  Value importSpecialBinary(TSNode node) override {
    if (operatorOf(node) != "|")
      return nullptr;
    TSNode left = unwrapParens(field(node, "left"));
    TSNode right = field(node, "right");
    if (text(right) != "0" || kind(left) != "binary_expression" || operatorOf(left) != ">>>")
      return nullptr;
    Value lhs = requiredExpr(field(left, "left"));
    Value rhs = requiredExpr(field(left, "right"));
    return binary(node, ">>>", lhs, rhs);
  }

  Value importInterpolated(TSNode node) override {
    Location l = loc(node);
    std::string raw = text(node);
    Value result;
    auto append = [&](Value piece) {
      result = result ? concat(l, result, piece) : piece;
    };
    auto literal = [&](const std::string &part) {
      if (!part.empty())
        append(stringLiteral(l, decodeString(node, part)));
    };

    uint32_t base = ts_node_start_byte(node);
    size_t position = 1;
    for (TSNode child : namedChildren(node)) {
      if (kind(child) != "template_substitution")
        continue;
      literal(raw.substr(position, ts_node_start_byte(child) - base - position));
      position = ts_node_end_byte(child) - base;
      append(toStringValue(l, requiredExpr(namedChildren(child).at(0))));
    }
    literal(raw.substr(position, raw.size() - 1 - position));
    return result ? result : stringLiteral(l, "");
  }
};

} // namespace

OwningOpRef<ModuleOp> grand::importTypeScript(const std::string &source,
                                              const std::string &fileName, MLIRContext &context,
                                              Diagnostics &diagnostics,
                                const ImportOptions &options) {
  TypeScriptImporter importer(source, fileName, context, diagnostics);
  importer.setProgramClass(options.programClass);
  return importer.run(tree_sitter_typescript(), "typescript");
}
