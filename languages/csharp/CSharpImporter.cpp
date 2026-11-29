#include "languages/Plugins.h"

#include "grand/Import/CStyleImporter.h"

extern "C" const TSLanguage *tree_sitter_c_sharp(void);

using namespace mlir;
using namespace grand;

namespace {

class CSharpImporter : public CStyleImporter {
public:
  using CStyleImporter::CStyleImporter;

protected:
  std::string boolStyle() const override { return "pascal"; }

  void collectDeclarations(TSNode root) override {
    std::vector<TSNode> classes, statements;
    std::set<std::string> usedInFunctions;

    for (TSNode child : namedChildren(root)) {
      std::string k = kind(child);
      if (k == "using_directive")
        continue;
      if (k == "class_declaration") {
        classes.push_back(child);
      } else if (k == "struct_declaration" || k == "record_declaration") {
        fail(child, "structs and records are not supported; they are copied by value");
      } else if (k == "interface_declaration") {
        fail(child, "interfaces are not supported yet");
      } else if (k == "global_statement") {
        TSNode inner = namedChildren(child).at(0);
        if (kind(inner) == "local_function_statement") {
          localFunction(inner);
          collectIdentifiers(field(inner, "body"), usedInFunctions);
        } else {
          statements.push_back(inner);
        }
      } else {
        unsupported(child);
      }
    }
    // One class may hold the program: its static members become the module's
    // functions and globals, as in level 1. Every other class, and the
    // program class too if it has objects, becomes a grand class.
    int program = chooseProgramClass(
        classes, [&](TSNode cls) { return hasMethodNamed(cls, "Main"); },
        [&](TSNode cls) { return hasModifier(cls, "public"); },
        [&](TSNode cls) { return isStaticOnly(cls); });
    bool programHasObjects = program >= 0 && hasObjects(root, classes[program]);
    for (size_t i = 0; i < classes.size(); ++i)
      if (static_cast<int>(i) != program || programHasObjects)
        addClass(text(field(classes[i], "name")), classes[i]);
    if (program >= 0) {
      className = text(field(classes[program], "name"));
      // Without objects, level 1 reads every member as a global.
      for (TSNode member : namedChildren(field(classes[program], "body")))
        if (!programHasObjects || isStatic(member))
          classMember(member);
    }
    for (size_t i = 0; i < classes.size(); ++i)
      if (ClassInfo *info = findClass(text(field(classes[i], "name"))))
        instanceClass(*info, classes[i], /*skipStatic=*/static_cast<int>(i) == program);
    if (statements.empty())
      return;

    // Top-level variables that functions read become globals.
    std::vector<TSNode> declared;
    for (TSNode statement : statements)
      if (kind(statement) == "local_declaration_statement")
        for (TSNode declarator : declarators(namedChildren(statement).back()))
          declared.push_back(declarator);
    std::vector<TSNode> initializers;
    for (TSNode declarator : declared)
      initializers.push_back(initializerOf(declarator));
    promoteDependencies(initializers, usedInFunctions,
                        [&](size_t i) { return text(field(declared[i], "name")); });

    bool sawStatement = false;
    bool needsEntry = false;
    for (TSNode statement : statements) {
      if (kind(statement) != "local_declaration_statement") {
        sawStatement = true;
        needsEntry = true;
        continue;
      }
      TSNode declaration = namedChildren(statement).back();
      Type type = parseType(field(declaration, "type"));
      for (TSNode declarator : declarators(declaration)) {
        std::string name = text(field(declarator, "name"));
        if (!usedInFunctions.count(name)) {
          needsEntry = true;
          continue;
        }
        addGlobal(name, declarator, type, initializerOf(declarator),
                  isConstDeclaration(statement), sawStatement);
        needsEntry = needsEntry || sawStatement;
      }
    }
    if (!needsEntry)
      return;
    Function &entry = addFunction("__entry");
    entry.declaration = statements[0];
    entry.statements = statements;
    entry.isEntry = true;
    entry.isTopLevel = true;
    entry.returnKnown = true;
  }

  bool overridesAreExplicit() const override { return true; }

  // `x is T && rest` (or `||`), from the misparse `x is (T && rest)`. Longer
  // chains nest to the left: `x is A || x is B || x is C` parses as
  // `x is ((A || x is B) || x is C)`.
  Value patternThenLogic(TSNode node, TSNode subject, TSNode combined) {
    TSNode left = field(combined, "left");
    TSNode rest = field(combined, "right");
    Value lhs;
    if (kind(left) == "binary_expression" &&
        (operatorOf(left) == "&&" || operatorOf(left) == "||")) {
      lhs = patternThenLogic(node, subject, left);
    } else {
      std::string name = text(left);
      if (name != "int" && name != "bool" && name != "string" && !findClass(name))
        fail(node, "only 'is T' and 'is null' patterns are supported");
      lhs = typeTest(node, requiredExpr(subject), parseType(left));
    }
    auto build = [&](auto op) {
      Region &region = op.getRhs();
      region.push_back(new Block());
      OpBuilder::InsertionGuard guard(builder);
      builder.setInsertionPointToEnd(&region.front());
      RegionResultOp::create(builder, loc(rest), conditionExpr(rest));
      return Value(op.getResult());
    };
    if (operatorOf(combined) == "&&")
      return build(LogicalAndOp::create(builder, loc(node), boolType(), lhs));
    return build(LogicalOrOp::create(builder, loc(node), boolType(), lhs));
  }

  // `i * j` in argument position parses as declaring a pointer `j`.
  Value importLanguageExpr(TSNode node) override {
    // `x is int`, `x is C`: a test of the type a value holds.
    if (kind(node) == "is_expression") {
      auto parts = namedChildren(node);
      if (parts.size() != 2)
        unsupported(node);
      Type type = parseType(parts[1]);
      if (!type || isa<AnyType>(type))
        fail(parts[1], "only int, bool, string and classes can be tested with 'is'");
      return typeTest(node, requiredExpr(parts[0]), type);
    }
    // `x is C` tests the class; `x is null` compares with null.
    if (kind(node) == "is_pattern_expression") {
      TSNode pattern = field(node, "pattern");
      auto parts = namedChildren(pattern);
      // The grammar reads `a is Point && b is int` as `a is (Point && b is int)`;
      // C# reads it as `(a is Point) && (b is int)`, since Point is a type.
      if (kind(pattern) == "constant_pattern" && parts.size() == 1 &&
          kind(parts[0]) == "binary_expression" &&
          (operatorOf(parts[0]) == "&&" || operatorOf(parts[0]) == "||"))
        return patternThenLogic(node, field(node, "expression"), parts[0]);
      if (kind(pattern) == "constant_pattern" && parts.size() == 1) {
        if (kind(parts[0]) == "null_literal") {
          Value value = requiredExpr(field(node, "expression"));
          Value none = NullLitOp::create(builder, loc(node), NullType::get(&context));
          return binary(node, "==", value, none);
        }
        if (kind(parts[0]) == "identifier" && findClass(text(parts[0])))
          return instanceOf(node, requiredExpr(field(node, "expression")), parts[0]);
      }
      // `x is int`, `x is Point` written as a type pattern.
      std::string name = text(pattern);
      if (name == "int" || name == "bool" || name == "string" || findClass(name))
        return typeTest(node, requiredExpr(field(node, "expression")), parseType(pattern));
      fail(node, "only 'is T' and 'is null' patterns are supported");
    }
    if (kind(node) == "declaration_expression") {
      TSNode typeNode = field(node, "type");
      TSNode name = field(node, "name");
      if (kind(typeNode) == "pointer_type" && !ts_node_is_null(name)) {
        Value lhs = identifier(namedChildren(typeNode).at(0));
        Value rhs = identifier(name);
        return binary(node, "*", lhs, rhs);
      }
    }
    unsupported(node);
  }

  static bool hasModifier(TSNode node, const std::string &modifier, const std::string &source) {
    for (TSNode child : namedChildren(node)) {
      if (kind(child) != "modifier")
        continue;
      uint32_t start = ts_node_start_byte(child);
      if (source.substr(start, ts_node_end_byte(child) - start) == modifier)
        return true;
    }
    return false;
  }
  bool hasModifier(TSNode node, const std::string &modifier) {
    return hasModifier(node, modifier, source);
  }

  // `const` members are static too.
  bool isStatic(TSNode member) {
    return hasModifier(member, "static") || hasModifier(member, "const");
  }

  bool hasMethodNamed(TSNode cls, const std::string &name) {
    for (TSNode child : namedChildren(field(cls, "body")))
      if (kind(child) == "method_declaration" && text(field(child, "name")) == name)
        return true;
    return false;
  }

  static bool hasBaseList(TSNode cls) {
    for (TSNode child : namedChildren(cls))
      if (kind(child) == "base_list")
        return true;
    return false;
  }

  bool isStaticOnly(TSNode cls) {
    if (hasModifier(cls, "static"))
      return true;
    if (hasBaseList(cls))
      return false;
    for (TSNode child : namedChildren(field(cls, "body")))
      if (!isStatic(child))
        return false;
    return true;
  }

  bool hasObjects(TSNode root, TSNode cls) {
    if (hasModifier(cls, "static"))
      return false;
    if (hasBaseList(cls))
      return true;
    for (TSNode child : namedChildren(field(cls, "body")))
      if (kind(child) == "constructor_declaration" && !isStatic(child))
        return true;
    return isInstantiated(root, text(field(cls, "name")));
  }

  // C# members are private unless marked otherwise. `internal` and `protected
  // internal` reach other classes in the program, so they count as public.
  std::string visibility(TSNode member) {
    if (hasModifier(member, "public") || hasModifier(member, "internal"))
      return "";
    if (hasModifier(member, "protected") && !hasModifier(member, "private"))
      return "protected";
    return "private";
  }

  // `{ get; set; }` and `{ get; }` store a value like a field. Properties with
  // bodies run code on every access, which has no translation yet.
  bool isAutoProperty(TSNode node, bool &readOnly) {
    TSNode accessors = field(node, "accessors");
    if (ts_node_is_null(accessors))
      return false;
    readOnly = true;
    for (TSNode accessor : namedChildren(accessors)) {
      if (kind(accessor) != "accessor_declaration" || !ts_node_is_null(field(accessor, "body")))
        return false;
      for (TSNode child : namedChildren(accessor))
        if (kind(child) != "modifier")
          return false;
      if (text(accessor).find("set") != std::string::npos)
        readOnly = false;
    }
    return true;
  }

  void property(TSNode member, ClassInfo *cls) {
    bool readOnly = false;
    if (!isAutoProperty(member, readOnly))
      fail(member, "properties with bodies are not supported; use a field or { get; set; }");
    Type type = parseType(field(member, "type"));
    if (!type)
      fail(member, "properties need a type");
    std::string name = text(field(member, "name"));
    TSNode value = field(member, "value");
    if (!cls)
      addGlobal(name, member, type, value, readOnly, false);
    else if (isStatic(member))
      addStatic(*cls, name, member, type, value, readOnly).visibility = visibility(member);
    else
      addField(*cls, name, member, type, value, readOnly).visibility = visibility(member);
  }

  void instanceClass(ClassInfo &cls, TSNode node, bool skipStatic) {
    for (TSNode child : namedChildren(node)) {
      if (kind(child) == "base_list") {
        auto bases = namedChildren(child);
        if (bases.size() != 1 || kind(bases[0]) != "identifier" || !findClass(text(bases[0])))
          fail(child, "interfaces are not supported yet; a base list may name one class");
        cls.baseName = bases[0];
      }
      if (kind(child) == "type_parameter_list")
        fail(child, "generic classes are not supported");
    }
    cls.isAbstract = hasModifier(node, "abstract");

    for (TSNode member : namedChildren(field(node, "body"))) {
      std::string k = kind(member);
      if (skipStatic && isStatic(member))
        continue;
      if (k == "field_declaration") {
        TSNode declaration = namedChildren(member).back();
        Type type = parseType(field(declaration, "type"));
        if (!type)
          fail(declaration, "'var' is not allowed for member variables");
        bool isConst = hasModifier(member, "readonly") || hasModifier(member, "const");
        for (TSNode declarator : declarators(declaration)) {
          std::string name = text(field(declarator, "name"));
          if (isStatic(member))
            addStatic(cls, name, declarator, type, initializerOf(declarator), isConst)
                .visibility = visibility(member);
          else
            addField(cls, name, declarator, type, initializerOf(declarator), isConst)
                .visibility = visibility(member);
        }
      } else if (k == "method_declaration") {
        for (const char *modifier : {"new", "sealed"})
          if (hasModifier(member, modifier))
            fail(member, std::string("'") + modifier + "' methods are not supported");
        bool isAbstract = hasModifier(member, "abstract");
        TSNode returns = field(member, "returns");
        if (ts_node_is_null(returns))
          returns = field(member, "type");
        TSNode body = field(member, "body");
        if (ts_node_is_null(body) && !isAbstract)
          fail(member, "methods without bodies are not supported");
        if (!ts_node_is_null(body) && kind(body) == "arrow_expression_clause")
          body = namedChildren(body).at(0);
        Function &method = addMethod(cls, text(field(member, "name")));
        method.declaration = member;
        method.body = body;
        method.returnKnown = true;
        method.returnType = text(returns) == "void" ? Type() : parseType(returns);
        method.isStatic = isStatic(member);
        method.isAbstract = isAbstract;
        method.isVirtual = hasModifier(member, "virtual");
        method.isOverride = hasModifier(member, "override");
        method.visibility = visibility(member);
        parameters(field(member, "parameters"), method, false);
      } else if (k == "constructor_declaration") {
        if (isStatic(member))
          fail(member, "static constructors are not supported");
        TSNode body = field(member, "body");
        if (ts_node_is_null(body) || kind(body) != "block")
          fail(member, "constructors need a block body");
        Function &ctor = addConstructor(cls);
        for (TSNode child : namedChildren(member)) {
          if (kind(child) != "constructor_initializer")
            continue;
          std::string initializer = text(child);
          size_t start = initializer.find_first_not_of(": \t\r\n");
          if (start == std::string::npos || initializer.compare(start, 4, "base") != 0)
            fail(child, "constructor chaining with : this(...) is not supported yet");
          for (TSNode part : namedChildren(child))
            if (kind(part) == "argument_list")
              ctor.superArguments = argumentNodes(part);
        }
        ctor.declaration = member;
        ctor.body = body;
        ctor.visibility = visibility(member);
        parameters(field(member, "parameters"), ctor, false);
      } else if (k == "property_declaration") {
        property(member, &cls);
      } else if (k == "class_declaration" || k == "struct_declaration" ||
                 k == "interface_declaration") {
        fail(member, "nested classes are not supported yet");
      } else {
        unsupported(member);
      }
    }
  }

  bool isConstDeclaration(TSNode statement) {
    return text(statement).rfind("const", 0) == 0;
  }

  std::vector<TSNode> declarators(TSNode declaration) {
    std::vector<TSNode> out;
    for (TSNode child : namedChildren(declaration))
      if (kind(child) == "variable_declarator")
        out.push_back(child);
    return out;
  }

  // A declarator's initialiser is its only unnamed-field named child.
  TSNode initializerOf(TSNode declarator) {
    TSNode name = field(declarator, "name");
    for (TSNode child : namedChildren(declarator))
      if (!ts_node_eq(child, name))
        return child;
    // `this` is an unnamed token.
    uint32_t count = ts_node_child_count(declarator);
    for (uint32_t i = 0; i < count; ++i)
      if (kind(ts_node_child(declarator, i)) == "this")
        return ts_node_child(declarator, i);
    return TSNode{};
  }

  void classMember(TSNode node) {
    std::string k = kind(node);
    if (k == "method_declaration") {
      method(node);
    } else if (k == "field_declaration") {
      bool isConst = false;
      for (TSNode child : namedChildren(node)) {
        std::string modifier = text(child);
        isConst = isConst || (kind(child) == "modifier" &&
                              (modifier == "const" || modifier == "readonly"));
      }
      TSNode declaration = namedChildren(node).back();
      Type type = parseType(field(declaration, "type"));
      if (!type)
        fail(declaration, "'var' is not allowed for member variables");
      for (TSNode declarator : declarators(declaration)) {
        TSNode initializer = initializerOf(declarator);
        if (ts_node_is_null(initializer) && isa<StringType>(type))
          fail(declarator, "an uninitialised string member is null, which is not supported");
        addGlobal(text(field(declarator, "name")), declarator, type, initializer, isConst, false);
      }
    } else if (k == "property_declaration") {
      property(node, nullptr);
    } else {
      unsupported(node);
    }
  }

  void parameters(TSNode list, Function &function, bool allowArgs) {
    auto params = namedChildren(list);
    for (TSNode param : params) {
      TSNode typeNode = field(param, "type");
      if (kind(param) != "parameter" || ts_node_is_null(typeNode))
        unsupported(param);
      if (allowArgs && params.size() == 1 && kind(typeNode) == "array_type")
        continue; // `string[] args`; using it fails as an unknown identifier.
      function.isEntry = false;
      for (TSNode child : namedChildren(param))
        if (kind(child) == "modifier")
          fail(child, "ref, out and params parameters are not supported");
      Type type = parseType(typeNode);
      if (!type)
        fail(param, "parameters need a type");
      function.paramNames.push_back(text(field(param, "name")));
      function.paramTypes.push_back(type);
    }
  }

  void method(TSNode node) {
    TSNode returns = field(node, "returns");
    if (ts_node_is_null(returns))
      returns = field(node, "type");
    TSNode body = field(node, "body");
    if (ts_node_is_null(body))
      fail(node, "methods without bodies are not supported");
    if (kind(body) == "arrow_expression_clause")
      body = namedChildren(body).at(0);

    std::string name = text(field(node, "name"));
    bool isVoid = text(returns) == "void";
    Function &function = addFunction(name);
    function.declaration = node;
    function.body = body;
    function.returnKnown = true;
    function.returnType = isVoid ? Type() : parseType(returns);
    function.isEntry = name == "Main" && isVoid;
    parameters(field(node, "parameters"), function, function.isEntry);
  }

  void localFunction(TSNode node) {
    TSNode returns = field(node, "type");
    TSNode body = field(node, "body");
    if (kind(body) == "arrow_expression_clause")
      body = namedChildren(body).at(0);
    Function &function = addFunction(text(field(node, "name")));
    function.declaration = node;
    function.body = body;
    function.returnKnown = true;
    function.returnType = text(returns) == "void" ? Type() : parseType(returns);
    parameters(field(node, "parameters"), function, false);
  }

  Type parseType(TSNode node) override {
    std::string name = text(node);
    if (name == "int" || name == "Int32")
      return intType();
    if (name == "bool" || name == "Boolean")
      return boolType();
    if (name == "string" || name == "String")
      return stringType();
    if (name == "dynamic")
      return anyType();
    if (name == "var")
      return nullptr;
    if (findClass(name))
      return classType(name);
    fail(node, "unsupported type '" + name + "'");
  }

  void importLocalDeclaration(TSNode node) override {
    TSNode declaration = kind(node) == "variable_declaration" ? node : namedChildren(node).back();
    bool isConst = kind(node) != "variable_declaration" && isConstDeclaration(node);
    Type type = parseType(field(declaration, "type"));
    for (TSNode declarator : declarators(declaration))
      declareVariable(declarator, text(field(declarator, "name")), type,
                      initializerOf(declarator), isConst);
  }

  Value importCall(TSNode node) override {
    TSNode function = field(node, "function");
    auto args = argumentNodes(field(node, "arguments"));
    Location l = loc(node);

    if (kind(function) == "identifier")
      return callFunction(node, text(function), args);
    // `(dynamic)(x * y)` parses as a call of `(dynamic)`; it is a cast.
    if (kind(function) == "parenthesized_expression" && args.size() == 1) {
      TSNode type = unwrapParens(function);
      if (kind(type) == "identifier" && text(type) == "dynamic") {
        Value value = requiredExpr(args[0]);
        coerce(value, anyType());
        return value;
      }
    }
    if (kind(function) != "member_access_expression")
      unsupported(node);

    TSNode objectNode = memberObject(function);
    if (ts_node_is_null(objectNode))
      unsupported(node);
    std::string object = text(objectNode);
    if (kind(objectNode) == "base")
      return superCall(node, text(field(function, "name")), args);
    std::string method = text(field(function, "name"));
    if (isSelf(object))
      return callFunction(node, method, args);
    Value result;
    if (tryClassCall(node, objectNode, method, args, result))
      return result;

    // `object.Equals(a, b)`, as translations compare dynamic values.
    if ((object == "object" || object == "Object") && method == "Equals" && args.size() == 2)
      return binary(node, "==", requiredExpr(args[0]), requiredExpr(args[1]));
    if (object == "Console" || object == "System.Console") {
      if (method != "WriteLine" && method != "Write")
        unsupported(node);
      if (args.size() > 1)
        fail(node, "format strings are not supported; use interpolation");
      Value value = args.empty() ? Value() : requiredExpr(args[0]);
      print(l, value, method == "WriteLine");
      return nullptr;
    }
    Value receiver = requiredExpr(objectNode);
    if (isa<ClassType>(receiver.getType()))
      return methodCall(node, receiver, method, args);
    if (method == "ToString" && args.empty())
      return toStringValue(l, receiver);
    if (method == "Equals" && args.size() == 1 && isa<StringType>(receiver.getType())) {
      Value rhs = requiredExpr(args[0]);
      if (isa<StringType>(rhs.getType()))
        return StrEqOp::create(builder, l, boolType(), receiver, rhs);
    }
    if (isa<AnyType>(receiver.getType()))
      return dynamicCall(node, receiver, method, args);
    unsupported(node);
  }

  // `$"a{x}b"` becomes a concatenation of its pieces.
  Value importInterpolated(TSNode node) override {
    Location l = loc(node);
    std::string raw = text(node);
    if (raw.rfind("$\"", 0) != 0)
      fail(node, "only plain $\"...\" interpolated strings are supported");

    Value result;
    auto append = [&](Value piece) {
      result = result ? concat(l, result, piece) : piece;
    };
    auto literal = [&](const std::string &part) {
      std::string unescaped;
      for (size_t i = 0; i < part.size(); ++i) {
        unescaped += part[i];
        if ((part[i] == '{' || part[i] == '}') && i + 1 < part.size() && part[i + 1] == part[i])
          ++i;
      }
      if (!unescaped.empty())
        append(stringLiteral(l, decodeString(node, unescaped)));
    };

    uint32_t base = ts_node_start_byte(node);
    size_t position = 2;
    for (TSNode child : namedChildren(node)) {
      if (kind(child) != "interpolation")
        continue;
      literal(raw.substr(position, ts_node_start_byte(child) - base - position));
      position = ts_node_end_byte(child) - base;
      auto parts = namedChildren(child);
      std::vector<TSNode> values;
      for (TSNode part : parts)
        if (kind(part) != "interpolation_brace")
          values.push_back(part);
      if (values.size() != 1)
        fail(child, "format specifiers are not supported in interpolated strings");
      append(toStringValue(l, requiredExpr(values[0])));
    }
    literal(raw.substr(position, raw.size() - 1 - position));
    return result ? result : stringLiteral(l, "");
  }
};

} // namespace

OwningOpRef<ModuleOp> grand::importCSharp(const std::string &source, const std::string &fileName,
                                          MLIRContext &context, Diagnostics &diagnostics,
                                const ImportOptions &options) {
  CSharpImporter importer(source, fileName, context, diagnostics);
  importer.setProgramClass(options.programClass);
  return importer.run(tree_sitter_c_sharp(), "csharp");
}

SourceCheck grand::checkCSharp(const std::string &source) {
  return checkSourceText(tree_sitter_c_sharp(), source);
}
