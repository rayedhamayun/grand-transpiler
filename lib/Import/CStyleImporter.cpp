#include "grand/Import/CStyleImporter.h"

#include "grand/Core/Transpiler.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>

using namespace mlir;
using namespace grand;

static IntegerAttr int64Attr(OpBuilder &builder, int64_t value) {
  return builder.getIntegerAttr(builder.getIntegerType(64, /*isSigned=*/true), value);
}

CStyleImporter::CStyleImporter(const std::string &source, const std::string &fileName,
                               MLIRContext &context, Diagnostics &diagnostics)
    : builder(&context), context(context), source(source), diagnostics(diagnostics),
      fileName(fileName) {}

//===----------------------------------------------------------------------===//
// CST helpers
//===----------------------------------------------------------------------===//

std::string CStyleImporter::text(TSNode node) const {
  uint32_t start = ts_node_start_byte(node);
  std::string value = source.substr(start, ts_node_end_byte(node) - start);
  // C# escapes reserved words as `@name`; the name itself has no `@`.
  if (kind(node) == "identifier" && !value.empty() && value[0] == '@')
    value.erase(0, 1);
  return value;
}

std::string CStyleImporter::kind(TSNode node) { return ts_node_type(node); }

SourceCheck grand::checkSourceText(const TSLanguage *language, const std::string &source) {
  TSParser *parser = ts_parser_new();
  ts_parser_set_language(parser, language);
  TSTree *tree =
      ts_parser_parse_string(parser, nullptr, source.data(), static_cast<uint32_t>(source.size()));
  SourceCheck check;
  check.parsed = true;
  std::vector<TSNode> pending = {ts_tree_root_node(tree)};
  while (!pending.empty()) {
    TSNode node = pending.back();
    pending.pop_back();
    if (check.parsed && (ts_node_is_error(node) || ts_node_is_missing(node))) {
      TSPoint point = ts_node_start_point(node);
      check.parsed = false;
      check.line = point.row + 1;
      check.column = point.column + 1;
    }
    uint32_t count = ts_node_child_count(node);
    if (count == 0 && ts_node_is_named(node) &&
        std::string(ts_node_type(node)).find("identifier") != std::string::npos)
      check.identifiers.insert(source.substr(ts_node_start_byte(node),
                                             ts_node_end_byte(node) - ts_node_start_byte(node)));
    for (uint32_t i = 0; i < count; ++i)
      pending.push_back(ts_node_child(node, i));
  }
  ts_tree_delete(tree);
  ts_parser_delete(parser);
  return check;
}

TSNode CStyleImporter::field(TSNode node, const char *name) {
  return ts_node_child_by_field_name(node, name, static_cast<uint32_t>(std::strlen(name)));
}

std::vector<TSNode> CStyleImporter::fieldAll(TSNode node, const char *name) {
  std::vector<TSNode> out;
  // Separators such as commas also carry the field name.
  TSTreeCursor cursor = ts_tree_cursor_new(node);
  if (ts_tree_cursor_goto_first_child(&cursor)) {
    do {
      const char *current = ts_tree_cursor_current_field_name(&cursor);
      TSNode child = ts_tree_cursor_current_node(&cursor);
      if (current && std::strcmp(current, name) == 0 && ts_node_is_named(child))
        out.push_back(child);
    } while (ts_tree_cursor_goto_next_sibling(&cursor));
  }
  ts_tree_cursor_delete(&cursor);
  return out;
}

std::vector<TSNode> CStyleImporter::namedChildren(TSNode node) {
  std::vector<TSNode> out;
  uint32_t count = ts_node_named_child_count(node);
  for (uint32_t i = 0; i < count; ++i) {
    TSNode child = ts_node_named_child(node, i);
    if (!ts_node_is_extra(child))
      out.push_back(child);
  }
  return out;
}

std::vector<TSNode> CStyleImporter::valueChildren(TSNode node) {
  std::vector<TSNode> out = namedChildren(node);
  if (!out.empty())
    return out;
  uint32_t count = ts_node_child_count(node);
  for (uint32_t i = 0; i < count; ++i) {
    TSNode child = ts_node_child(node, i);
    if (kind(child) == "this")
      out.push_back(child);
  }
  return out;
}

TSNode CStyleImporter::memberObject(TSNode node) {
  TSNode object = field(node, "object");
  if (ts_node_is_null(object))
    object = field(node, "expression");
  // C# leaves `this` and `base` unnamed.
  if (ts_node_is_null(object) && ts_node_child_count(node) > 0 &&
      (kind(ts_node_child(node, 0)) == "this" || kind(ts_node_child(node, 0)) == "base"))
    object = ts_node_child(node, 0);
  return object;
}

TSNode CStyleImporter::memberName(TSNode node) {
  TSNode name = field(node, "field");
  if (ts_node_is_null(name))
    name = field(node, "property");
  if (ts_node_is_null(name))
    name = field(node, "name");
  return name;
}

bool CStyleImporter::isInstantiated(TSNode node, const std::string &name) const {
  std::string k = kind(node);
  if (k == "object_creation_expression" || k == "new_expression") {
    TSNode type = field(node, "type");
    if (ts_node_is_null(type))
      type = field(node, "constructor");
    if (!ts_node_is_null(type) && text(type) == name)
      return true;
  }
  uint32_t count = ts_node_named_child_count(node);
  for (uint32_t i = 0; i < count; ++i)
    if (isInstantiated(ts_node_named_child(node, i), name))
      return true;
  return false;
}

// The operator token: the `operator` field, or the first anonymous child.
std::string CStyleImporter::operatorOf(TSNode node) {
  TSNode op = field(node, "operator");
  if (ts_node_is_null(op)) {
    uint32_t count = ts_node_child_count(node);
    for (uint32_t i = 0; i < count; ++i) {
      TSNode child = ts_node_child(node, i);
      if (!ts_node_is_named(child)) {
        op = child;
        break;
      }
    }
  }
  return ts_node_is_null(op) ? "" : ts_node_type(op);
}

void CStyleImporter::collectIdentifiers(TSNode node, const std::string &source,
                                        std::set<std::string> &names) {
  if (kind(node) == "identifier") {
    uint32_t start = ts_node_start_byte(node);
    std::string name = source.substr(start, ts_node_end_byte(node) - start);
    names.insert(!name.empty() && name[0] == '@' ? name.substr(1) : name);
  }
  uint32_t count = ts_node_named_child_count(node);
  for (uint32_t i = 0; i < count; ++i)
    collectIdentifiers(ts_node_named_child(node, i), source, names);
}

TSNode CStyleImporter::unwrapParens(TSNode node) {
  while (kind(node) == "parenthesized_expression") {
    auto children = namedChildren(node);
    if (children.size() != 1)
      break;
    node = children[0];
  }
  return node;
}

Location CStyleImporter::loc(TSNode node) {
  TSPoint point = ts_node_start_point(node);
  return FileLineColLoc::get(&context, fileName, point.row + 1, point.column + 1);
}

void CStyleImporter::fail(TSNode node, const std::string &message) {
  TSPoint point = ts_node_start_point(node);
  diagnostics.error(message, point.row + 1, point.column + 1);
  throw ImportFailure{};
}

void CStyleImporter::unsupported(TSNode node) {
  std::string snippet = text(node);
  snippet = snippet.substr(0, snippet.find('\n'));
  if (snippet.size() > 40)
    snippet = snippet.substr(0, 40) + "...";
  fail(node, "unsupported construct '" + kind(node) + "': " + snippet);
}

void CStyleImporter::warn(TSNode node, const std::string &message) {
  TSPoint point = ts_node_start_point(node);
  diagnostics.warning(message, point.row + 1, point.column + 1);
}

Type CStyleImporter::intType() { return IntType::get(&context, 32); }
Type CStyleImporter::boolType() { return BoolType::get(&context); }
Type CStyleImporter::stringType() { return StringType::get(&context); }
Type CStyleImporter::anyType() { return AnyType::get(&context); }

bool CStyleImporter::isSelf(const std::string &object) const {
  // Inside a class with instances, `this` is the object instead.
  if (object == "this")
    return currentClass == nullptr;
  return !className.empty() && object == className;
}

//===----------------------------------------------------------------------===//
// Top level
//===----------------------------------------------------------------------===//

OwningOpRef<ModuleOp> CStyleImporter::run(const TSLanguage *language,
                                          const std::string &languageName) {
  TSParser *parser = ts_parser_new();
  ts_parser_set_language(parser, language);
  TSTree *tree =
      ts_parser_parse_string(parser, nullptr, source.data(), static_cast<uint32_t>(source.size()));
  TSNode root = ts_tree_root_node(tree);

  OwningOpRef<ModuleOp> owned = ModuleOp::create(UnknownLoc::get(&context));
  module = *owned;
  module->setAttr(kSourceLanguageAttr, builder.getStringAttr(languageName));
  builder.setInsertionPointToEnd(module.getBody());

  auto reportSyntaxError = [&](TSNode node, auto &self) -> bool {
    if (ts_node_is_error(node) || ts_node_is_missing(node)) {
      TSPoint point = ts_node_start_point(node);
      diagnostics.error("syntax error", point.row + 1, point.column + 1);
      return true;
    }
    uint32_t count = ts_node_child_count(node);
    for (uint32_t i = 0; i < count; ++i)
      if (self(ts_node_child(node, i), self))
        return true;
    return false;
  };
  reportSyntaxError(root, reportSyntaxError);

  if (!diagnostics.hasErrors()) {
    try {
      collectDeclarations(root);
    } catch (const ImportFailure &) {
    }
  }
  if (!diagnostics.hasErrors()) {
    try {
      resolveBases();
      checkHierarchy();
    } catch (const ImportFailure &) {
    }
  }
  if (!diagnostics.hasErrors()) {
    if (!className.empty())
      module->setAttr(kClassNameAttr, builder.getStringAttr(className));
    createClassOps();
    createGlobalOps();
    for (Global *global : globalOrder)
      importGlobal(*global);
    for (auto &cls : classes) {
      for (auto &global : cls->statics)
        importGlobal(*global);
      for (auto &field : cls->fields)
        importField(*field);
    }
    for (Function *function : functionOrder)
      importFunction(*function);
    for (auto &cls : classes)
      for (auto &member : cls->members)
        importFunction(*member);
    if (!diagnostics.hasErrors())
      reportUntypedNulls();
  }

  ts_tree_delete(tree);
  ts_parser_delete(parser);
  if (diagnostics.hasErrors())
    return nullptr;
  return owned;
}

CStyleImporter::Function &CStyleImporter::addFunction(std::string name) {
  auto &overloads = functions[name];
  auto function = std::make_unique<Function>();
  function->name = name;
  function->symbol =
      overloads.empty() ? name : name + "$" + std::to_string(overloads.size());
  functionOrder.push_back(function.get());
  overloads.push_back(std::move(function));
  return *overloads.back();
}

CStyleImporter::Global &CStyleImporter::addGlobal(std::string name, TSNode declaration,
                                                  Type type, TSNode initializer, bool isConst,
                                                  bool deferred) {
  auto global = std::make_unique<Global>();
  global->name = name;
  global->declaration = declaration;
  global->type = type;
  global->initializer = initializer;
  global->isConst = isConst;
  global->deferred = deferred;
  globalOrder.push_back(global.get());
  auto &slot = globals[name];
  slot = std::move(global);
  return *slot;
}

CStyleImporter::ClassInfo &CStyleImporter::addClass(const std::string &name,
                                                    TSNode declaration) {
  if (findClass(name))
    fail(declaration, "class '" + name + "' is declared twice");
  auto cls = std::make_unique<ClassInfo>();
  cls->name = name;
  cls->declaration = declaration;
  classes.push_back(std::move(cls));
  return *classes.back();
}

CStyleImporter::ClassInfo *CStyleImporter::findClass(const std::string &name) const {
  for (const auto &cls : classes)
    if (cls->name == name)
      return cls.get();
  return nullptr;
}

Type CStyleImporter::classType(const std::string &name) { return ClassType::get(&context, name); }

CStyleImporter::Field &CStyleImporter::addField(ClassInfo &cls, const std::string &name,
                                                TSNode declaration, Type type,
                                                TSNode initializer, bool isConst) {
  if (cls.findField(name) || cls.findStatic(name))
    fail(declaration, "field '" + name + "' is declared twice");
  auto field = std::make_unique<Field>();
  field->name = name;
  field->declaration = declaration;
  field->type = type;
  field->initializer = initializer;
  field->isConst = isConst;
  field->owner = &cls;
  cls.fields.push_back(std::move(field));
  return *cls.fields.back();
}

CStyleImporter::Global &CStyleImporter::addStatic(ClassInfo &cls, const std::string &name,
                                                  TSNode declaration, Type type,
                                                  TSNode initializer, bool isConst) {
  if (cls.findField(name) || cls.findStatic(name))
    fail(declaration, "field '" + name + "' is declared twice");
  auto global = std::make_unique<Global>();
  global->name = name;
  global->declaration = declaration;
  global->type = type;
  global->initializer = initializer;
  global->isConst = isConst;
  global->owner = &cls;
  cls.statics.push_back(std::move(global));
  return *cls.statics.back();
}

int CStyleImporter::chooseProgramClass(const std::vector<TSNode> &classes,
                                       const std::function<bool(TSNode)> &hasEntry,
                                       const std::function<bool(TSNode)> &isPublic,
                                       const std::function<bool(TSNode)> &isStaticOnly) {
  for (size_t i = 0; i < classes.size(); ++i)
    if (!programClassHint.empty() && text(field(classes[i], "name")) == programClassHint)
      return static_cast<int>(i);
  if (classes.size() == 1)
    return 0;
  for (const auto *test : {&hasEntry, &isPublic, &isStaticOnly}) {
    int found = -1;
    unsigned count = 0;
    for (size_t i = 0; i < classes.size(); ++i)
      if ((*test)(classes[i])) {
        found = static_cast<int>(i);
        ++count;
      }
    if (count == 1)
      return found;
  }
  return -1;
}

StringAttr CStyleImporter::visibilityAttr(const std::string &visibility) {
  return visibility.empty() ? StringAttr() : builder.getStringAttr(visibility);
}

CStyleImporter::Function &CStyleImporter::addMethod(ClassInfo &cls, const std::string &name) {
  auto method = std::make_unique<Function>();
  method->name = name;
  method->owner = &cls;
  cls.methods[name].push_back(method.get());
  cls.members.push_back(std::move(method));
  return *cls.members.back();
}

CStyleImporter::Function &CStyleImporter::addConstructor(ClassInfo &cls) {
  auto ctor = std::make_unique<Function>();
  ctor->name = cls.name;
  ctor->owner = &cls;
  ctor->isCtor = true;
  ctor->returnKnown = true;
  cls.constructors.push_back(ctor.get());
  cls.members.push_back(std::move(ctor));
  return *cls.members.back();
}

// Fields keep their names as symbols. Methods and constructors take the next
// free symbol, since Java lets a method share a field's name.
void CStyleImporter::createClassOps() {
  for (auto &cls : classes) {
    FlatSymbolRefAttr base =
        cls->base ? FlatSymbolRefAttr::get(&context, cls->base->name) : FlatSymbolRefAttr();
    cls->op = ClassOp::create(builder, loc(cls->declaration), cls->name, base, cls->isAbstract);
    cls->op.getMembers().push_back(new Block());
    OpBuilder::InsertionGuard guard(builder);
    builder.setInsertionPointToEnd(&cls->op.getMembers().front());
    std::set<std::string> taken;
    for (auto &field : cls->fields) {
      taken.insert(field->name);
      Type placeholder = field->type ? field->type : intType();
      field->op = FieldOp::create(builder, loc(field->declaration), field->name, placeholder,
                                  field->isConst, visibilityAttr(field->visibility));
    }
    for (auto &global : cls->statics) {
      taken.insert(global->name);
      Type placeholder = global->type ? global->type : intType();
      global->op = GlobalOp::create(builder, loc(global->declaration), global->name, placeholder,
                                    global->isConst, visibilityAttr(global->visibility));
    }
    for (auto &member : cls->members) {
      std::string base = member->isCtor ? "__ctor" : member->name;
      std::string symbol = base;
      for (unsigned i = 1; taken.count(symbol); ++i)
        symbol = base + "$" + std::to_string(i);
      taken.insert(symbol);
      member->symbol = symbol;
      createFuncOp(*member);
    }
  }
}

void CStyleImporter::createFuncOp(Function &function) {
  auto type = builder.getFunctionType(function.paramTypes, {});
  if (function.returnKnown && function.returnType)
    type = builder.getFunctionType(function.paramTypes, function.returnType);
  function.op = FuncOp::create(builder, loc(function.declaration), function.symbol, type,
                               ArrayAttr(), ArrayAttr(), /*entry=*/false, StringAttr(),
                               /*ctor=*/function.isCtor, /*is_static=*/function.isStatic,
                               visibilityAttr(function.visibility),
                               /*is_abstract=*/function.isAbstract);
  if (function.isEntry)
    function.op.setEntry(true);
  if (function.symbol != function.name && !function.isCtor)
    function.op.setSourceName(function.name);
  if (function.isTopLevel)
    function.op->setAttr(kTopLevelAttr, builder.getUnitAttr());
  // An abstract method's block only binds its parameters; MLIR cannot print
  // an empty one.
  if (function.isAbstract && function.paramTypes.empty())
    return;
  Block *block = new Block();
  function.op.getBody().push_back(block);
  for (Type param : function.paramTypes)
    block->addArgument(param, function.op.getLoc());
}

// Creates every op up front so module order follows source order however the
// bodies end up being imported.
void CStyleImporter::createGlobalOps() {
  for (Global *global : globalOrder) {
    Type placeholder = global->type ? global->type : intType();
    global->op = GlobalOp::create(builder, loc(global->declaration), global->name, placeholder,
                                  global->isConst && !global->deferred, StringAttr());
  }
  for (Function *function : functionOrder)
    createFuncOp(*function);
}

void CStyleImporter::importGlobal(Global &global) {
  if (global.state == Global::State::Done)
    return;
  if (global.state == Global::State::InProgress)
    fail(global.declaration, "initialiser of '" + global.name + "' refers to itself");
  global.state = Global::State::InProgress;

  OpBuilder::InsertionGuard guard(builder);
  auto savedScopes = std::move(scopes);
  Function *savedFunction = currentFunction;
  ClassInfo *savedClass = currentClass;
  bool savedStatic = staticContext;
  scopes.clear();
  scopes.emplace_back();
  currentFunction = nullptr;
  currentClass = global.owner;
  staticContext = true;

  try {
    if (!ts_node_is_null(global.initializer)) {
      Region &region = global.op.getInit();
      Block *block = new Block();
      region.push_back(block);
      builder.setInsertionPointToEnd(block);
      Value value = requiredExpr(global.initializer);
      if (global.type && !coerce(value, global.type))
        fail(global.initializer, "initialiser type does not match '" + global.name + "'");
      if (isa<NullType>(value.getType()))
        fail(global.initializer,
             "cannot infer the type of '" + global.name + "' from null; it needs an annotation");
      global.type = value.getType();
      global.op.setType(global.type);
      if (global.deferred) {
        // Only the type was needed; the entry function assigns the value.
        block->dropAllDefinedValueUses();
        region.getBlocks().clear();
      } else {
        RegionResultOp::create(builder, loc(global.initializer), value);
      }
    }
  } catch (const ImportFailure &) {
    // Reported; later uses still need some type.
    if (!global.type)
      global.type = intType();
  }

  scopes = std::move(savedScopes);
  currentFunction = savedFunction;
  currentClass = savedClass;
  staticContext = savedStatic;
  global.state = Global::State::Done;
}

void CStyleImporter::importField(Field &field) {
  if (field.state == Field::State::Done)
    return;
  if (field.state == Field::State::InProgress)
    fail(field.declaration, "initialiser of '" + field.name + "' refers to itself");
  field.state = Field::State::InProgress;

  OpBuilder::InsertionGuard guard(builder);
  auto savedScopes = std::move(scopes);
  Function *savedFunction = currentFunction;
  ClassInfo *savedClass = currentClass;
  bool savedStatic = staticContext;
  scopes.clear();
  scopes.emplace_back();
  currentFunction = nullptr;
  currentClass = field.owner;
  staticContext = false;

  try {
    if (!ts_node_is_null(field.initializer)) {
      Block *block = new Block();
      field.op.getInit().push_back(block);
      builder.setInsertionPointToEnd(block);
      Value value = requiredExpr(field.initializer);
      if (field.type && !coerce(value, field.type))
        fail(field.initializer, "initialiser type does not match '" + field.name + "'");
      if (isa<NullType>(value.getType()))
        fail(field.initializer,
             "cannot infer the type of '" + field.name + "' from null; it needs an annotation");
      field.type = value.getType();
      field.op.setType(field.type);
      RegionResultOp::create(builder, loc(field.initializer), value);
    }
  } catch (const ImportFailure &) {
    if (!field.type)
      field.type = intType();
  }

  scopes = std::move(savedScopes);
  currentFunction = savedFunction;
  currentClass = savedClass;
  staticContext = savedStatic;
  field.state = Field::State::Done;
}

void CStyleImporter::importFunction(Function &function) {
  if (function.state != Function::State::Pending)
    return;
  if (function.op.getBody().empty()) {
    function.state = Function::State::Done;
    return;
  }
  function.state = Function::State::InProgress;

  OpBuilder::InsertionGuard guard(builder);
  auto savedScopes = std::move(scopes);
  Function *savedFunction = currentFunction;
  ClassInfo *savedClass = currentClass;
  bool savedStatic = staticContext;
  scopes.clear();
  scopes.emplace_back();
  currentFunction = &function;
  currentClass = function.owner;
  staticContext = function.isStatic;

  Block &block = function.op.getBody().front();
  builder.setInsertionPointToEnd(&block);
  for (size_t i = 0; i < function.paramNames.size(); ++i) {
    Value arg = block.getArgument(i);
    auto ref = VarOp::create(builder, function.op.getLoc(), RefType::get(&context, arg.getType()),
                             function.paramNames[i], arg, /*is_const=*/false, /*is_param=*/true);
    scopes.back()[function.paramNames[i]] = {ref, arg.getType()};
  }

  try {
    if (function.isCtor && function.owner->base)
      importSuperInit(function);
    if (ts_node_is_null(function.body)) {
      for (TSNode node : function.statements)
        statement(node);
    } else if (kind(function.body) == "block" || kind(function.body) == "statement_block" ||
               kind(function.body) == "constructor_body") {
      blockContents(function.body);
    } else if (function.returnKnown && !function.returnType) {
      expr(function.body);
    } else {
      Value value = requiredExpr(function.body);
      if (function.returnKnown) {
        coerce(value, function.returnType);
      } else if (isa<NullType>(value.getType())) {
        fail(function.body, "cannot infer a return type from null; add an annotation");
      } else {
        function.returnKnown = true;
        function.returnType = value.getType();
      }
      ReturnOp::create(builder, loc(function.body), value);
    }
  } catch (const ImportFailure &) {
  }

  if (!function.returnKnown)
    function.returnKnown = true;
  auto type = function.returnType
                  ? builder.getFunctionType(function.paramTypes, function.returnType)
                  : builder.getFunctionType(function.paramTypes, {});
  function.op.setFunctionTypeAttr(TypeAttr::get(type));

  scopes = std::move(savedScopes);
  currentFunction = savedFunction;
  currentClass = savedClass;
  staticContext = savedStatic;
  function.state = Function::State::Done;
}

//===----------------------------------------------------------------------===//
// Statements
//===----------------------------------------------------------------------===//

void CStyleImporter::blockContents(TSNode node) {
  for (TSNode child : namedChildren(node))
    statement(child);
}

// A body may be a block or a single statement; either way it gets a scope.
void CStyleImporter::statementBody(TSNode node) {
  pushScope();
  if (kind(node) == "block" || kind(node) == "statement_block")
    blockContents(node);
  else
    statement(node);
  popScope();
}

void CStyleImporter::importInto(Region &region, TSNode node) {
  OpBuilder::InsertionGuard guard(builder);
  if (region.empty())
    region.push_back(new Block());
  builder.setInsertionPointToEnd(&region.front());
  statementBody(node);
}

void CStyleImporter::statement(TSNode node) {
  try {
    if (currentFunction && !ts_node_is_null(currentFunction->superCall) &&
        ts_node_eq(node, currentFunction->superCall))
      return;
    std::string k = kind(node);
    if (k == "block" || k == "statement_block") {
      statementBody(node);
    } else if (k == "expression_statement") {
      expr(namedChildren(node).at(0));
    } else if (k == "if_statement") {
      ifStatement(node);
    } else if (k == "while_statement") {
      whileStatement(node);
    } else if (k == "do_statement") {
      doStatement(node);
    } else if (k == "for_statement") {
      forStatement(node);
    } else if (k == "return_statement") {
      returnStatement(node);
    } else if (k == "break_statement") {
      BreakOp::create(builder, loc(node));
    } else if (k == "continue_statement") {
      ContinueOp::create(builder, loc(node));
    } else if (k == "global_statement") {
      statement(namedChildren(node).at(0));
    } else if (k == "empty_statement" || k == ";") {
      return;
    } else if (k == "local_variable_declaration" || k == "local_declaration_statement" ||
               k == "lexical_declaration" || k == "variable_declaration") {
      importLocalDeclaration(node);
    } else {
      unsupported(node);
    }
  } catch (const ImportFailure &) {
    // Reported; keep going to find further errors.
  }
}

void CStyleImporter::ifStatement(TSNode node) {
  Value condition = conditionExpr(field(node, "condition"));
  auto op = IfOp::create(builder, loc(node), condition);
  importInto(op.getThenRegion(), field(node, "consequence"));
  TSNode alternative = field(node, "alternative");
  if (!ts_node_is_null(alternative)) {
    if (kind(alternative) == "else_clause")
      alternative = namedChildren(alternative).at(0);
    importInto(op.getElseRegion(), alternative);
  }
}

void CStyleImporter::regionResult(Region &region, TSNode node, bool asCondition,
                                  Type *resultType) {
  OpBuilder::InsertionGuard guard(builder);
  if (region.empty())
    region.push_back(new Block());
  builder.setInsertionPointToEnd(&region.front());
  Value value = asCondition ? conditionExpr(node) : requiredExpr(node);
  if (resultType)
    *resultType = value.getType();
  RegionResultOp::create(builder, loc(node), value);
}

void CStyleImporter::whileStatement(TSNode node) {
  auto op = WhileOp::create(builder, loc(node));
  regionResult(op.getCondRegion(), field(node, "condition"), true);
  importInto(op.getBodyRegion(), field(node, "body"));
}

void CStyleImporter::doStatement(TSNode node) {
  auto op = DoWhileOp::create(builder, loc(node));
  importInto(op.getBodyRegion(), field(node, "body"));
  regionResult(op.getCondRegion(), field(node, "condition"), true);
}

// Runs one init or update clause, which may be a declaration or expressions.
void CStyleImporter::forClause(TSNode node) {
  std::string k = kind(node);
  if (k == "empty_statement")
    return;
  if (k == "expression_statement" || k == "sequence_expression") {
    for (TSNode child : namedChildren(node))
      forClause(child);
  } else if (k == "local_variable_declaration" || k == "lexical_declaration" ||
             k == "variable_declaration") {
    importLocalDeclaration(node);
  } else {
    expr(node);
  }
}

void CStyleImporter::forStatement(TSNode node) {
  auto op = ForOp::create(builder, loc(node));
  OpBuilder::InsertionGuard guard(builder);
  op.getInitRegion().push_back(new Block());
  builder.setInsertionPointToEnd(&op.getInitRegion().front());
  pushScope();

  std::vector<TSNode> init = fieldAll(node, "init");
  for (TSNode child : fieldAll(node, "initializer"))
    init.push_back(child);
  for (TSNode child : init)
    forClause(child);
  auto loop = ForLoopOp::create(builder, loc(node));

  TSNode condition = field(node, "condition");
  loop.getCondRegion().push_back(new Block());
  if (!ts_node_is_null(condition) && kind(condition) != "empty_statement") {
    if (kind(condition) == "expression_statement")
      condition = namedChildren(condition).at(0);
    regionResult(loop.getCondRegion(), condition, true);
  }

  std::vector<TSNode> step = fieldAll(node, "update");
  for (TSNode child : fieldAll(node, "increment"))
    step.push_back(child);
  {
    OpBuilder::InsertionGuard stepGuard(builder);
    loop.getStepRegion().push_back(new Block());
    builder.setInsertionPointToEnd(&loop.getStepRegion().front());
    for (TSNode child : step)
      forClause(child);
  }

  importInto(loop.getBodyRegion(), field(node, "body"));
  popScope();
}

void CStyleImporter::returnStatement(TSNode node) {
  if (!currentFunction)
    fail(node, "return outside a function");
  auto children = valueChildren(node);
  if (children.empty()) {
    if (!currentFunction->returnKnown)
      currentFunction->returnKnown = true;
    ReturnOp::create(builder, loc(node), Value());
    return;
  }
  Value value = requiredExpr(children[0]);
  if (currentFunction->returnKnown && currentFunction->returnType)
    coerce(value, currentFunction->returnType);
  if (!currentFunction->returnKnown && isa<NullType>(value.getType()))
    fail(node, "cannot infer a return type from null; add an annotation");
  if (!currentFunction->returnKnown) {
    currentFunction->returnKnown = true;
    currentFunction->returnType = value.getType();
  }
  ReturnOp::create(builder, loc(node), value);
}

void CStyleImporter::declareVariable(TSNode node, const std::string &name, Type type,
                                     TSNode initializer, bool isConst) {
  bool hasInit = !ts_node_is_null(initializer);
  // A top-level variable promoted to a global only needs its assignment here.
  if (scopes.size() == 1 && currentFunction && currentFunction->isTopLevel &&
      globals.count(name)) {
    Global &global = *globals[name];
    if (global.deferred && hasInit) {
      Value value = requiredExpr(initializer);
      Type type = global.type ? global.type : value.getType();
      coerce(value, type);
      auto ref = GlobalRefOp::create(builder, loc(node), RefType::get(&context, type),
                                     FlatSymbolRefAttr::get(&context, name));
      StoreOp::create(builder, loc(node), ref, value);
    }
    return;
  }
  Value init = hasInit ? requiredExpr(initializer) : Value();
  if (!type) {
    if (!init)
      fail(node, "cannot infer the type of '" + name + "'; it needs an annotation");
    if (isa<NullType>(init.getType()))
      fail(node, "cannot infer the type of '" + name + "' from null; it needs an annotation");
    type = init.getType();
  }
  if (init && !coerce(init, type))
    fail(node, "initialiser type does not match '" + name + "'");
  auto ref = VarOp::create(builder, loc(node), RefType::get(&context, type), name, init, isConst,
                           /*is_param=*/false);
  scopes.back()[name] = {ref, type};
}

//===----------------------------------------------------------------------===//
// Expressions
//===----------------------------------------------------------------------===//

Value CStyleImporter::requiredExpr(TSNode node) {
  Value value = expr(node);
  if (!value)
    fail(node, "expression has no value");
  return value;
}

Value CStyleImporter::expr(TSNode node) {
  std::string k = kind(node);
  if (k == "parenthesized_expression")
    return expr(namedChildren(node).at(0));
  if (k == "decimal_integer_literal" || k == "hex_integer_literal" || k == "binary_integer_literal" ||
      k == "integer_literal" || k == "number")
    return integerLiteral(node);
  if (k == "true" || k == "false")
    return BoolLitOp::create(builder, loc(node), boolType(), builder.getBoolAttr(k == "true"));
  if (k == "boolean_literal")
    return BoolLitOp::create(builder, loc(node), boolType(),
                             builder.getBoolAttr(text(node) == "true"));
  if (k == "string_literal" || k == "string" || k == "verbatim_string_literal")
    return stringLiteral(loc(node), decodeString(node, text(node)));
  if (k == "template_string" || k == "interpolated_string_expression")
    return importInterpolated(node);
  if (k == "identifier")
    return identifier(node);
  if (k == "binary_expression") {
    std::string op = operatorOf(node);
    if (op == "&&" || op == "||")
      return logical(node, /*coerce=*/false);
    if (op == "/")
      return divide(node, field(node, "left"), field(node, "right"));
    if (op == "instanceof")
      return instanceOf(node, requiredExpr(field(node, "left")), field(node, "right"));
    if (Value special = importSpecialBinary(node))
      return special;
    Value lhs = requiredExpr(field(node, "left"));
    Value rhs = requiredExpr(field(node, "right"));
    return binary(node, op, lhs, rhs);
  }
  if (k == "unary_expression" || k == "prefix_unary_expression")
    return unary(node);
  if (k == "update_expression" || k == "postfix_unary_expression")
    return update(node);
  if (k == "assignment_expression" || k == "augmented_assignment_expression")
    return assignment(node);
  if (k == "ternary_expression" || k == "conditional_expression")
    return ternary(node);
  if (k == "method_invocation" || k == "call_expression" || k == "invocation_expression")
    return importCall(node);
  if (k == "field_access" || k == "member_expression" || k == "member_access_expression")
    return member(node);
  if (k == "this")
    return thisValue(node);
  if (k == "null_literal" || k == "null")
    return NullLitOp::create(builder, loc(node), NullType::get(&context));
  if (k == "object_creation_expression" || k == "new_expression")
    return newExpression(node);
  if (k == "non_null_expression")
    return expr(namedChildren(node).at(0));
  if (k == "cast_expression")
    return castTo(node, field(node, "type"), field(node, "value"));
  if (k == "as_expression") {
    auto children = namedChildren(node);
    return castTo(node, children.at(1), children.at(0));
  }
  if (k == "instanceof_expression") {
    if (!ts_node_is_null(field(node, "name")) || !ts_node_is_null(field(node, "pattern")))
      fail(node, "instanceof patterns are not supported");
    return instanceOf(node, requiredExpr(field(node, "left")), field(node, "right"));
  }
  if (k == "super" || k == "base") {
    // A field reached through super is the object's own field.
    Value self = thisValue(node);
    if (!currentClass->base)
      fail(node, "'" + text(node) + "' needs a base class");
    coerce(self, classType(currentClass->base->name));
    return self;
  }
  return importLanguageExpr(node);
}

Value CStyleImporter::importLanguageExpr(TSNode node) { unsupported(node); }

Value CStyleImporter::integerLiteral(TSNode node) {
  std::string raw;
  for (char c : text(node))
    if (c != '_')
      raw += c;
  bool isHex = raw.rfind("0x", 0) == 0 || raw.rfind("0X", 0) == 0;
  bool isBinary = raw.rfind("0b", 0) == 0 || raw.rfind("0B", 0) == 0;
  std::string digits = isHex || isBinary ? raw.substr(2) : raw;
  char *end = nullptr;
  long long value = std::strtoll(digits.c_str(), &end, isHex ? 16 : isBinary ? 2 : 10);
  if (*end != '\0' || digits.empty())
    fail(node, "only 32-bit integer literals are supported, found '" + text(node) + "'");
  // Allow 2147483648 so it can be negated; hex literals may use all 32 bits.
  if (isHex || isBinary) {
    if (value > 0xFFFFFFFFLL)
      fail(node, "integer literal does not fit in 32 bits");
    value = static_cast<int32_t>(static_cast<uint32_t>(value));
  } else if (value > 2147483648LL) {
    fail(node, "integer literal does not fit in 32 bits");
  }
  return IntLitOp::create(builder, loc(node), intType(), int64Attr(builder, value));
}

Value CStyleImporter::stringLiteral(Location location, const std::string &value) {
  return StrLitOp::create(builder, location, stringType(), builder.getStringAttr(value));
}

static void appendUtf8(std::string &out, uint32_t cp) {
  if (cp < 0x80) {
    out += static_cast<char>(cp);
  } else if (cp < 0x800) {
    out += static_cast<char>(0xC0 | (cp >> 6));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  } else if (cp < 0x10000) {
    out += static_cast<char>(0xE0 | (cp >> 12));
    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  } else {
    out += static_cast<char>(0xF0 | (cp >> 18));
    out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (cp & 0x3F));
  }
}

// Turns a literal's source text, with or without quotes, into its value.
std::string CStyleImporter::decodeString(TSNode node, const std::string &raw) {
  std::string body = raw;
  bool verbatim = false;
  if (body.rfind("\"\"\"", 0) == 0)
    fail(node, "text blocks and raw string literals are not supported");
  if (body.rfind("@\"", 0) == 0) {
    verbatim = true;
    body = body.substr(1);
  }
  if (body.size() >= 2 && (body[0] == '"' || body[0] == '\'') && body.back() == body[0])
    body = body.substr(1, body.size() - 2);

  std::string out;
  for (size_t i = 0; i < body.size(); ++i) {
    char c = body[i];
    if (verbatim) {
      if (c == '"' && i + 1 < body.size() && body[i + 1] == '"')
        ++i;
      out += c;
      continue;
    }
    if (c != '\\' || i + 1 >= body.size()) {
      out += c;
      continue;
    }
    char e = body[++i];
    auto hex = [&](size_t count) {
      if (i + count >= body.size())
        fail(node, "malformed escape sequence");
      uint32_t value = static_cast<uint32_t>(std::strtoul(body.substr(i + 1, count).c_str(), nullptr, 16));
      i += count;
      return value;
    };
    switch (e) {
    case 'n': out += '\n'; break;
    case 't': out += '\t'; break;
    case 'r': out += '\r'; break;
    case 'b': out += '\b'; break;
    case 'f': out += '\f'; break;
    case '0': out += '\0'; break;
    case '\\': case '"': case '\'': case '`': case '$': case '{': out += e; break;
    case 'x': appendUtf8(out, hex(2)); break;
    case 'u': {
      uint32_t cp = hex(4);
      if (cp >= 0xD800 && cp < 0xDC00 && i + 2 < body.size() && body[i + 1] == '\\' &&
          body[i + 2] == 'u') {
        i += 2;
        uint32_t low = hex(4);
        cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
      }
      appendUtf8(out, cp);
      break;
    }
    default:
      fail(node, std::string("unsupported escape sequence \\") + e);
    }
  }
  return out;
}

Value CStyleImporter::importInterpolated(TSNode node) { unsupported(node); }

Value CStyleImporter::toStringValue(Location location, Value value) {
  if (isa<StringType>(value.getType()))
    return value;
  auto op = ToStringOp::create(builder, location, stringType(), value, StringAttr());
  // A dynamic value may hold a bool, so it records how the source spells one.
  if (isa<BoolType, AnyType>(value.getType()))
    op.setBoolStyle(boolStyle());
  return op;
}

Value CStyleImporter::concat(Location location, Value lhs, Value rhs) {
  lhs = toStringValue(location, lhs);
  rhs = toStringValue(location, rhs);
  return StrConcatOp::create(builder, location, stringType(), lhs, rhs);
}

void CStyleImporter::print(Location location, Value value, bool newline) {
  if (value)
    value = toStringValue(location, value);
  PrintOp::create(builder, location, value, newline);
}

Value CStyleImporter::binary(TSNode node, const std::string &op, Value lhs, Value rhs) {
  Location l = loc(node);
  Type left = lhs.getType(), right = rhs.getType();
  bool anyString = isa<StringType>(left) || isa<StringType>(right);

  if (op == "+" && anyString)
    return concat(l, lhs, rhs);
  if (isa<AnyType>(left) || isa<AnyType>(right))
    return dynamicBinary(node, op, lhs, rhs);

  if (op == "==" || op == "===" || op == "!=" || op == "!==") {
    if (left != right && (coerce(lhs, right) || coerce(rhs, left))) {
      left = lhs.getType();
      right = rhs.getType();
    }
    if (left != right) {
      if (Type base = commonBase(left, right)) {
        coerce(lhs, base);
        coerce(rhs, base);
        left = right = base;
      }
    }
    if (left != right)
      fail(node, "comparison between different types");
    if (isa<NullType>(left))
      fail(node, "comparing null with null is not supported");
    bool negate = op[0] == '!';
    if (isa<StringType>(left)) {
      Value equal = StrEqOp::create(builder, l, boolType(), lhs, rhs);
      return negate ? Value(NotOp::create(builder, l, boolType(), equal)) : equal;
    }
    return CmpOp::create(builder, l, negate ? "ne" : "eq", lhs, rhs);
  }

  if (!isa<IntType>(left) || !isa<IntType>(right))
    fail(node, "operator '" + op + "' is only supported on integers");

  if (op == "<" || op == "<=" || op == ">" || op == ">=") {
    const char *pred = op == "<" ? "lt" : op == "<=" ? "le" : op == ">" ? "gt" : "ge";
    return CmpOp::create(builder, l, pred, lhs, rhs);
  }
  if (op == "+") return AddOp::create(builder, l, lhs, rhs);
  if (op == "-") return SubOp::create(builder, l, lhs, rhs);
  if (op == "*") return MulOp::create(builder, l, lhs, rhs);
  if (op == "/") return DivOp::create(builder, l, lhs, rhs);
  if (op == "%") return RemOp::create(builder, l, lhs, rhs);
  if (op == "&") return BitAndOp::create(builder, l, lhs, rhs);
  if (op == "|") return BitOrOp::create(builder, l, lhs, rhs);
  if (op == "^") return BitXorOp::create(builder, l, lhs, rhs);
  if (op == "<<") return ShlOp::create(builder, l, lhs, rhs);
  if (op == ">>") return ShrOp::create(builder, l, lhs, rhs);
  if (op == ">>>") return UShrOp::create(builder, l, lhs, rhs);
  fail(node, "unsupported operator '" + op + "'");
}

Value CStyleImporter::dynamicBinary(TSNode node, const std::string &op, Value lhs, Value rhs) {
  static const std::map<std::string, const char *> kinds = {
      {"+", "add"}, {"-", "sub"}, {"*", "mul"}, {"/", "div"},  {"%", "rem"},  {"<", "lt"},
      {"<=", "le"}, {">", "gt"},  {">=", "ge"}, {"==", "eq"},  {"===", "eq"}, {"!=", "ne"},
      {"!==", "ne"}};
  auto found = kinds.find(op);
  if (found == kinds.end())
    fail(node, "operator '" + op + "' is not supported on dynamic values");
  coerce(lhs, anyType());
  coerce(rhs, anyType());
  std::string kind = found->second;
  bool compares = kind != "add" && kind != "sub" && kind != "mul" && kind != "div" && kind != "rem";
  return DynBinaryOp::create(builder, loc(node), compares ? boolType() : anyType(), kind, lhs,
                             rhs);
}

Value CStyleImporter::dynamicCondition(TSNode node, Value value) {
  return FromDynamicOp::create(builder, loc(node), boolType(), value);
}

Value CStyleImporter::divide(TSNode node, TSNode lhs, TSNode rhs) {
  if (divisionCanBeFractional())
    warn(node, "'/' is assumed to divide exactly; use Math.trunc for integer division");
  Value left = requiredExpr(lhs);
  Value right = requiredExpr(rhs);
  return binary(node, "/", left, right);
}

Value CStyleImporter::toBoolean(TSNode node, Value value) {
  if (!value)
    fail(node, "expression has no value");
  Location l = loc(node);
  Type type = value.getType();
  if (isa<BoolType>(type))
    return value;
  if (isa<AnyType>(type))
    return dynamicCondition(node, value);
  if (isa<IntType>(type)) {
    Value zero = IntLitOp::create(builder, l, type, int64Attr(builder, 0));
    return CmpOp::create(builder, l, "ne", value, zero);
  }
  // An object is true when it is not null.
  if (isa<ClassType>(type)) {
    Value none = NullLitOp::create(builder, l, type);
    return CmpOp::create(builder, l, "ne", value, none);
  }
  if (!isa<StringType>(type))
    fail(node, "this value cannot be used as a condition");
  Value equal = StrEqOp::create(builder, l, boolType(), value, stringLiteral(l, ""));
  return NotOp::create(builder, l, boolType(), equal);
}

// An expression in boolean position. TypeScript's truthiness only applies
// here, where its value-preserving `&&` and `||` act as plain logic.
Value CStyleImporter::conditionExpr(TSNode node) {
  node = unwrapParens(node);
  std::string k = kind(node);
  if (k == "binary_expression") {
    std::string op = operatorOf(node);
    if (op == "&&" || op == "||")
      return logical(node, /*coerce=*/true);
  }
  if ((k == "unary_expression" || k == "prefix_unary_expression") && operatorOf(node) == "!") {
    TSNode operand = field(node, "argument");
    if (ts_node_is_null(operand))
      operand = field(node, "operand");
    if (ts_node_is_null(operand))
      operand = namedChildren(node).at(0);
    Value inner = conditionExpr(operand);
    return NotOp::create(builder, loc(node), boolType(), inner);
  }
  return toBoolean(node, expr(node));
}

Value CStyleImporter::logical(TSNode node, bool coerce) {
  TSNode left = field(node, "left"), right = field(node, "right");
  Value lhs = coerce ? conditionExpr(left) : requiredExpr(left);
  // `a && b` on a dynamic `a` is `a ? b : a`, and `a || b` is `a ? a : b`. The
  // left side is read again, so it must be a plain variable or field.
  if (isa<AnyType>(lhs.getType())) {
    std::string leftKind = kind(unwrapParens(left));
    if (leftKind != "identifier" && leftKind != "member_expression" &&
        leftKind != "member_access_expression" && leftKind != "field_access")
      fail(left, "value-returning '&&' and '||' need a variable or field on the left");
    bool isAnd = operatorOf(node) == "&&";
    Value condition = toBoolean(left, lhs);
    OperationState state(loc(node), TernaryOp::getOperationName());
    state.addOperands(condition);
    Region *thenRegion = state.addRegion();
    Region *elseRegion = state.addRegion();
    for (auto [region, side] : {std::pair{thenRegion, isAnd ? right : left},
                                {elseRegion, isAnd ? left : right}}) {
      region->push_back(new Block());
      OpBuilder::InsertionGuard guard(builder);
      builder.setInsertionPointToEnd(&region->front());
      Value value = requiredExpr(side);
      this->coerce(value, anyType());
      RegionResultOp::create(builder, loc(side), value);
    }
    state.addTypes(anyType());
    return builder.create(state)->getResult(0);
  }
  if (!isa<BoolType>(lhs.getType()))
    fail(left, "value-returning '&&' and '||' on non-booleans are not supported");

  auto build = [&](auto op) {
    Region &region = op.getRhs();
    region.push_back(new Block());
    OpBuilder::InsertionGuard guard(builder);
    builder.setInsertionPointToEnd(&region.front());
    Value rhs = coerce ? conditionExpr(right) : requiredExpr(right);
    if (!isa<BoolType>(rhs.getType()))
      fail(right, "value-returning '&&' and '||' on non-booleans are not supported");
    RegionResultOp::create(builder, loc(right), rhs);
    return Value(op.getResult());
  };
  if (operatorOf(node) == "&&")
    return build(LogicalAndOp::create(builder, loc(node), boolType(), lhs));
  return build(LogicalOrOp::create(builder, loc(node), boolType(), lhs));
}

Value CStyleImporter::ternary(TSNode node) {
  Value condition = conditionExpr(field(node, "condition"));
  // The result type is only known once the first arm has been imported.
  OperationState state(loc(node), TernaryOp::getOperationName());
  state.addOperands(condition);
  Region *thenRegion = state.addRegion();
  Region *elseRegion = state.addRegion();
  Type thenType, elseType;
  regionResult(*thenRegion, field(node, "consequence"), false, &thenType);
  regionResult(*elseRegion, field(node, "alternative"), false, &elseType);
  if (thenType != elseType) {
    Value thenValue = cast<RegionResultOp>(thenRegion->front().back()).getValue();
    Value elseValue = cast<RegionResultOp>(elseRegion->front().back()).getValue();
    // Either arm may be dynamic, so the result is.
    bool unrelated = !isAssignable(thenType, elseType) && !isAssignable(elseType, thenType) &&
                     !commonBase(thenType, elseType);
    if (isa<AnyType>(thenType) || isa<AnyType>(elseType) ||
        (unrelated && mixedTernaryIsDynamic() && !isa<NullType>(thenType) &&
         !isa<NullType>(elseType))) {
      coerce(thenValue, anyType());
      coerce(elseValue, anyType());
      thenType = elseType = anyType();
    } else if (coerce(thenValue, elseType)) {
      thenType = elseType;
    } else if (coerce(elseValue, thenType)) {
      elseType = thenType;
    } else if (Type base = commonBase(thenType, elseType)) {
      coerce(thenValue, base);
      coerce(elseValue, base);
      thenType = elseType = base;
    }
  }
  if (isa<NullType>(thenType))
    fail(node, "cannot infer the type of '?:' from null");
  if (thenType != elseType)
    fail(node, "both arms of '?:' must have the same type");
  state.addTypes(thenType);
  return builder.create(state)->getResult(0);
}

Value CStyleImporter::unary(TSNode node) {
  std::string op = operatorOf(node);
  TSNode operand = field(node, "argument");
  if (ts_node_is_null(operand))
    operand = field(node, "operand");
  if (ts_node_is_null(operand))
    operand = namedChildren(node).at(0);
  Location l = loc(node);

  if (op == "++" || op == "--")
    return incDec(node, operand, op == "++", /*prefix=*/true);
  if (op == "!") {
    Value inner = requiredExpr(operand);
    if (!isa<BoolType>(inner.getType()))
      inner = toBoolean(operand, inner);
    return NotOp::create(builder, l, boolType(), inner);
  }
  Value inner = requiredExpr(operand);
  if (isa<AnyType>(inner.getType())) {
    if (op != "-")
      fail(node, "operator '" + op + "' is not supported on dynamic values");
    return DynNegOp::create(builder, l, anyType(), inner);
  }
  if (!isa<IntType>(inner.getType()))
    fail(node, "operator '" + op + "' is only supported on integers");
  if (op == "+")
    return inner;
  if (op == "~")
    return BitNotOp::create(builder, l, inner);
  if (op != "-")
    fail(node, "unsupported operator '" + op + "'");
  // Negative literals stay literals.
  if (auto literal = inner.getDefiningOp<IntLitOp>()) {
    int64_t value = -literal.getValue();
    literal.erase();
    return IntLitOp::create(builder, l, intType(), int64Attr(builder, value));
  }
  return NegOp::create(builder, l, inner);
}

Value CStyleImporter::update(TSNode node) {
  TSNode operand = field(node, "argument");
  if (ts_node_is_null(operand))
    operand = namedChildren(node).at(0);
  std::string op = operatorOf(node);
  // Java's update_expression covers both forms, so position decides.
  bool prefix = ts_node_start_byte(operand) != ts_node_start_byte(node);
  return incDec(node, operand, op == "++", prefix);
}

Value CStyleImporter::incDec(TSNode node, TSNode operand, bool increment, bool prefix) {
  Value ref = refOf(operand);
  // A dynamic variable stays dynamic; it must hold an integer.
  Type type = isa<AnyType>(cast<RefType>(ref.getType()).getPointee()) ? anyType() : intType();
  return IncDecOp::create(builder, loc(node), type, ref,
                          builder.getSI32IntegerAttr(increment ? 1 : -1),
                          prefix ? builder.getUnitAttr() : UnitAttr());
}

Value CStyleImporter::assignment(TSNode node) {
  Location l = loc(node);
  TSNode left = field(node, "left"), right = field(node, "right");
  std::string op = operatorOf(node);
  Value ref = refOf(left);
  Value value = requiredExpr(right);
  Type target = cast<RefType>(ref.getType()).getPointee();
  if (op == "=") {
    if (!coerce(value, target))
      fail(node, "assignment changes the variable's type");
    return StoreOp::create(builder, l, ref, value);
  }

  std::string base = op.substr(0, op.size() - 1);
  if (base == "/" && divisionCanBeFractional())
    warn(node, "'/=' is assumed to divide exactly");
  if (isa<StringType>(target) && base == "+") {
    value = toStringValue(l, value);
    return CompoundAssignOp::create(builder, l, target, "concat", ref, value);
  }
  if (isa<AnyType>(target)) {
    static const std::map<std::string, const char *> dynamicKinds = {
        {"+", "add"}, {"-", "sub"}, {"*", "mul"}, {"/", "div"}, {"%", "rem"}};
    auto found = dynamicKinds.find(base);
    if (found == dynamicKinds.end())
      fail(node, "operator '" + op + "' is not supported on dynamic values");
    coerce(value, target);
    return CompoundAssignOp::create(builder, l, target, found->second, ref, value);
  }
  if (isa<AnyType>(value.getType()) && isa<IntType>(target))
    coerce(value, target);
  if (!isa<IntType>(target) || !isa<IntType>(value.getType()))
    fail(node, "operator '" + op + "' is only supported on integers");
  static const std::map<std::string, const char *> kinds = {
      {"+", "add"},     {"-", "sub"},    {"*", "mul"},     {"/", "div"},
      {"%", "rem"},     {"&", "bit_and"}, {"|", "bit_or"}, {"^", "bit_xor"},
      {"<<", "shl"},    {">>", "shr"},   {">>>", "ushr"}};
  auto found = kinds.find(base);
  if (found == kinds.end())
    fail(node, "unsupported operator '" + op + "'");
  return CompoundAssignOp::create(builder, l, target, found->second, ref, value);
}

Value CStyleImporter::lookupRef(TSNode node, const std::string &name) {
  for (auto scope = scopes.rbegin(); scope != scopes.rend(); ++scope) {
    auto found = scope->find(name);
    if (found != scope->end())
      return found->second.ref;
  }
  if (currentClass && implicitThis()) {
    if (lookupField(currentClass, name)) {
      if (staticContext)
        fail(node, "instance field '" + name + "' cannot be used in a static method");
      return fieldRef(node, thisValue(node), name);
    }
    if (lookupStatic(currentClass, name))
      return staticRef(node, *currentClass, name);
  }
  auto global = globals.find(name);
  if (global == globals.end())
    fail(node, "unknown identifier '" + name + "'");
  importGlobal(*global->second);
  return GlobalRefOp::create(builder, loc(node), RefType::get(&context, global->second->type),
                             FlatSymbolRefAttr::get(&context, name));
}

void CStyleImporter::promoteDependencies(const std::vector<TSNode> &initializers,
                                         std::set<std::string> &used,
                                         const std::function<std::string(size_t)> &nameOf) {
  bool changed = true;
  while (changed) {
    changed = false;
    for (size_t i = 0; i < initializers.size(); ++i) {
      if (!used.count(nameOf(i)) || ts_node_is_null(initializers[i]))
        continue;
      size_t before = used.size();
      collectIdentifiers(initializers[i], used);
      changed = changed || used.size() != before;
    }
  }
}

Value CStyleImporter::identifier(TSNode node) {
  Value ref = lookupRef(node, text(node));
  Type type = cast<RefType>(ref.getType()).getPointee();
  return LoadOp::create(builder, loc(node), type, ref);
}

Value CStyleImporter::refOf(TSNode node) {
  node = unwrapParens(node);
  std::string k = kind(node);
  if (k == "identifier")
    return lookupRef(node, text(node));
  if (k == "field_access" || k == "member_expression" || k == "member_access_expression") {
    TSNode object = memberObject(node);
    TSNode name = memberName(node);
    if (!ts_node_is_null(object) && !ts_node_is_null(name)) {
      if (isSelf(text(object)) && isGlobal(text(name)))
        return lookupRef(name, text(name));
      if (ClassInfo *cls = classNamed(object))
        return staticRef(node, *cls, text(name));
      Value value = requiredExpr(object);
      if (isa<ClassType>(value.getType()))
        return fieldRef(node, value, text(name));
      if (isa<AnyType>(value.getType()))
        return DynFieldRefOp::create(builder, loc(node), RefType::get(&context, anyType()), value,
                                     text(name));
    }
  }
  unsupported(node);
}

Value CStyleImporter::member(TSNode node) {
  TSNode object = memberObject(node);
  TSNode name = memberName(node);
  if (ts_node_is_null(object) || ts_node_is_null(name))
    unsupported(node);
  std::string property = text(name);

  if (isSelf(text(object)) && isGlobal(property)) {
    Value ref = lookupRef(name, property);
    return LoadOp::create(builder, loc(node), cast<RefType>(ref.getType()).getPointee(), ref);
  }
  if (ClassInfo *cls = classNamed(object)) {
    Value ref = staticRef(node, *cls, property);
    return LoadOp::create(builder, loc(node), cast<RefType>(ref.getType()).getPointee(), ref);
  }
  Value value = requiredExpr(object);
  if (isa<ClassType>(value.getType())) {
    Value ref = fieldRef(node, value, property);
    return LoadOp::create(builder, loc(node), cast<RefType>(ref.getType()).getPointee(), ref);
  }
  if (isa<AnyType>(value.getType())) {
    Value ref = DynFieldRefOp::create(builder, loc(node), RefType::get(&context, anyType()), value,
                                      property);
    return LoadOp::create(builder, loc(node), anyType(), ref);
  }
  if ((property == "length" || property == "Length") && isa<StringType>(value.getType()))
    return StrLenOp::create(builder, loc(node), intType(), value);
  unsupported(node);
}

std::vector<TSNode> CStyleImporter::argumentNodes(TSNode argumentList) {
  std::vector<TSNode> out;
  for (TSNode child : namedChildren(argumentList)) {
    if (kind(child) == "argument") {
      if (!ts_node_is_null(field(child, "name")))
        fail(child, "named arguments are not supported");
      auto inner = valueChildren(child);
      if (inner.size() != 1)
        fail(child, "ref, out and in arguments are not supported");
      out.push_back(inner[0]);
    } else {
      out.push_back(child);
    }
  }
  return out;
}

bool CStyleImporter::coerce(Value &value, Type target) {
  if (value.getType() == target)
    return true;
  if (isa<NullType>(value.getType()) && isa<ClassType, AnyType>(target)) {
    value.setType(target);
    return true;
  }
  if (!isAssignable(value.getType(), target))
    return false;
  // An upcast goes just before the value's one use, if it has one, so values
  // already placed in a region can be converted too.
  OpBuilder::InsertionGuard guard(builder);
  Operation *user = value.hasOneUse() ? *value.getUsers().begin() : nullptr;
  if (user)
    builder.setInsertionPoint(user);
  Value cast;
  if (isa<AnyType>(target))
    cast = ToDynamicOp::create(builder, value.getLoc(), target, value);
  else if (isa<AnyType>(value.getType()))
    cast = FromDynamicOp::create(builder, value.getLoc(), target, value);
  else
    cast = UpcastOp::create(builder, value.getLoc(), target, value);
  if (user)
    user->replaceUsesOfWith(value, cast);
  value = cast;
  return true;
}

CStyleImporter::ClassInfo *CStyleImporter::classOfType(Type type) const {
  auto cls = dyn_cast<ClassType>(type);
  return cls ? findClass(cls.getClassName().str()) : nullptr;
}

bool CStyleImporter::isAssignable(Type from, Type to) const {
  if (from == to)
    return true;
  // Anything converts to a dynamic value, and a dynamic value converts to
  // anything, checked at run time.
  if (isa<AnyType>(to))
    return true;
  if (isa<AnyType>(from))
    return isConcreteType(to);
  if (isa<NullType>(from))
    return isa<ClassType>(to);
  ClassInfo *derived = classOfType(from), *base = classOfType(to);
  if (!derived || !base)
    return false;
  for (ClassInfo *cls = derived; cls; cls = cls->base)
    if (cls == base)
      return true;
  return false;
}

Type CStyleImporter::commonBase(Type a, Type b) const {
  ClassInfo *left = classOfType(a);
  if (!left || !classOfType(b))
    return nullptr;
  for (ClassInfo *cls = left; cls; cls = cls->base)
    if (isAssignable(b, ClassType::get(&context, cls->name)))
      return ClassType::get(&context, cls->name);
  return nullptr;
}

CStyleImporter::Field *CStyleImporter::lookupField(ClassInfo *cls, const std::string &name,
                                                   ClassInfo **owner) const {
  for (; cls; cls = cls->base)
    if (Field *found = cls->findField(name)) {
      if (owner)
        *owner = cls;
      return found;
    }
  return nullptr;
}

CStyleImporter::Global *CStyleImporter::lookupStatic(ClassInfo *cls,
                                                     const std::string &name) const {
  for (; cls; cls = cls->base)
    if (Global *found = cls->findStatic(name))
      return found;
  return nullptr;
}

// Nearest first, so an override hides the method it overrides.
std::vector<CStyleImporter::Function *>
CStyleImporter::lookupMethods(ClassInfo *cls, const std::string &name) const {
  std::vector<Function *> out;
  for (; cls; cls = cls->base) {
    auto found = cls->methods.find(name);
    if (found == cls->methods.end())
      continue;
    for (Function *candidate : found->second) {
      bool hidden = false;
      for (Function *nearer : out)
        hidden = hidden || nearer->paramTypes == candidate->paramTypes;
      if (!hidden)
        out.push_back(candidate);
    }
  }
  return out;
}

CStyleImporter::Function *CStyleImporter::resolveOverload(const std::vector<Function *> &candidates,
                                                          std::vector<Value> &values) {
  // An exact match wins over one that needs nulls typed or objects upcast.
  for (bool exact : {true, false}) {
    for (Function *candidate : candidates) {
      if (candidate->paramTypes.size() != values.size())
        continue;
      bool matches = true;
      for (size_t i = 0; i < values.size(); ++i) {
        Type have = values[i].getType(), want = candidate->paramTypes[i];
        matches = matches && (exact ? have == want : isAssignable(have, want));
      }
      if (matches) {
        for (size_t i = 0; i < values.size(); ++i)
          coerce(values[i], candidate->paramTypes[i]);
        return candidate;
      }
    }
  }
  return nullptr;
}

Type CStyleImporter::returnTypeOf(TSNode node, Function &target) {
  if (!target.returnKnown) {
    if (target.state == Function::State::InProgress)
      fail(node, "recursive function '" + target.name + "' needs a return type annotation");
    importFunction(target);
  }
  return target.returnType;
}

Value CStyleImporter::callFunction(TSNode node, const std::string &name,
                                   std::vector<TSNode> arguments) {
  // In Java and C#, a bare call inside a class may be a method of the class.
  if (currentClass && implicitThis() && !lookupMethods(currentClass, name).empty())
    return callMember(node, *currentClass, Value(), name, arguments, /*bare=*/true);

  auto found = functions.find(name);
  if (found == functions.end())
    fail(node, "unknown function '" + name + "'");

  std::vector<Value> values;
  for (TSNode argument : arguments)
    values.push_back(requiredExpr(argument));

  std::vector<Function *> candidates;
  for (auto &candidate : found->second)
    candidates.push_back(candidate.get());
  Function *target = resolveOverload(candidates, values);
  if (!target)
    fail(node, "no function '" + name + "' accepts these arguments");

  Type result = returnTypeOf(node, *target);
  auto call = CallOp::create(builder, loc(node), result ? TypeRange(result) : TypeRange(),
                             FlatSymbolRefAttr::get(&context, target->symbol), ValueRange(values));
  return result ? call.getResult() : Value();
}

//===----------------------------------------------------------------------===//
// Objects
//===----------------------------------------------------------------------===//

Value CStyleImporter::thisValue(TSNode node) {
  if (!currentClass)
    fail(node, "'this' is only supported inside a class with instances");
  if (staticContext)
    fail(node, "'this' cannot be used in a static method or static field initialiser");
  return ThisOp::create(builder, loc(node), classType(currentClass->name));
}

Value CStyleImporter::fieldRef(TSNode node, Value object, const std::string &name) {
  std::string owner = cast<ClassType>(object.getType()).getClassName().str();
  ClassInfo *declaring = nullptr;
  Field *found = lookupField(findClass(owner), name, &declaring);
  if (!found)
    fail(node, "class '" + owner + "' has no field '" + name + "'");
  // Only an inferred type needs the initialiser imported first.
  if (!found->type)
    importField(*found);
  coerce(object, classType(declaring->name));
  return FieldRefOp::create(builder, loc(node), RefType::get(&context, found->type), object,
                            name);
}

Value CStyleImporter::dynamicCall(TSNode node, Value receiver, const std::string &name,
                                  std::vector<TSNode> arguments) {
  std::vector<Value> values;
  for (TSNode argument : arguments) {
    Value value = requiredExpr(argument);
    coerce(value, anyType());
    values.push_back(value);
  }
  return DynCallOp::create(builder, loc(node), anyType(), receiver, name, ValueRange(values));
}

Value CStyleImporter::methodCall(TSNode node, Value receiver, const std::string &name,
                                 std::vector<TSNode> arguments) {
  std::string owner = cast<ClassType>(receiver.getType()).getClassName().str();
  ClassInfo *cls = findClass(owner);
  if (!cls)
    fail(node, "unknown class '" + owner + "'");
  return callMember(node, *cls, receiver, name, std::move(arguments), /*bare=*/false);
}

Value CStyleImporter::callMember(TSNode node, ClassInfo &cls, Value receiver,
                                 const std::string &name, std::vector<TSNode> arguments,
                                 bool bare) {
  std::vector<Function *> candidates = lookupMethods(&cls, name);
  if (candidates.empty())
    fail(node, "class '" + cls.name + "' has no method '" + name + "'");

  std::vector<Value> values;
  for (TSNode argument : arguments)
    values.push_back(requiredExpr(argument));
  Function *target = resolveOverload(candidates, values);
  if (!target)
    fail(node, "no method '" + cls.name + "." + name + "' accepts these arguments");
  Type result = returnTypeOf(node, *target);
  SmallVector<Type, 1> results;
  if (result)
    results.push_back(result);

  if (target->isStatic) {
    if (receiver)
      fail(node, "static method '" + cls.name + "." + name + "' must be called through its class");
    auto callee = SymbolRefAttr::get(&context, target->owner->name,
                                     {FlatSymbolRefAttr::get(&context, target->symbol)});
    auto call = CallOp::create(builder, loc(node), results, callee, ValueRange(values));
    return result ? call.getResult() : Value();
  }
  if (!receiver) {
    if (!bare)
      fail(node, "'" + cls.name + "." + name + "' is not static; call it on an object");
    if (staticContext)
      fail(node, "instance method '" + name + "' cannot be called from a static method");
    receiver = thisValue(node);
  }
  coerce(receiver, classType(target->owner->name));
  auto call = MethodCallOp::create(builder, loc(node), results, receiver, target->symbol,
                                   ValueRange(values));
  return result ? call.getResult() : Value();
}

CStyleImporter::ClassInfo *CStyleImporter::classNamed(TSNode node) {
  std::string k = kind(node);
  if (k != "identifier" && k != "type_identifier")
    return nullptr;
  std::string name = text(node);
  // A variable of the same name hides the class.
  for (const auto &scope : scopes)
    if (scope.count(name))
      return nullptr;
  return findClass(name);
}

bool CStyleImporter::tryClassCall(TSNode node, TSNode object, const std::string &method,
                                  std::vector<TSNode> arguments, Value &result) {
  ClassInfo *cls = classNamed(object);
  if (!cls)
    return false;
  result = callMember(node, *cls, Value(), method, std::move(arguments), /*bare=*/false);
  return true;
}

Value CStyleImporter::staticRef(TSNode node, ClassInfo &cls, const std::string &name) {
  Global *global = lookupStatic(&cls, name);
  if (!global) {
    if (lookupField(&cls, name))
      fail(node, "'" + cls.name + "." + name + "' is not static; use it on an object");
    fail(node, "class '" + cls.name + "' has no static field '" + name + "'");
  }
  importGlobal(*global);
  auto ref = SymbolRefAttr::get(&context, global->owner->name,
                                {FlatSymbolRefAttr::get(&context, name)});
  return GlobalRefOp::create(builder, loc(node), RefType::get(&context, global->type), ref);
}

Value CStyleImporter::newObject(TSNode node, const std::string &name,
                                std::vector<TSNode> arguments) {
  ClassInfo *cls = findClass(name);
  if (!cls)
    fail(node, "unknown class '" + name + "'");
  if (cls->isAbstract)
    fail(node, "cannot create an object of abstract class '" + name + "'");
  std::vector<Value> values;
  for (TSNode argument : arguments)
    values.push_back(requiredExpr(argument));

  Type type = classType(name);
  if (cls->constructors.empty()) {
    if (!values.empty())
      fail(node, "class '" + name + "' has no constructor that takes arguments");
    return NewOp::create(builder, loc(node), type, FlatSymbolRefAttr(), ValueRange());
  }
  Function *target = resolveOverload(cls->constructors, values);
  if (!target)
    fail(node, "no constructor of '" + name + "' accepts these arguments");
  return NewOp::create(builder, loc(node), type, FlatSymbolRefAttr::get(&context, target->symbol),
                       ValueRange(values));
}

Value CStyleImporter::newExpression(TSNode node) {
  TSNode type = field(node, "type");
  if (ts_node_is_null(type))
    type = field(node, "constructor");
  if (ts_node_is_null(type))
    unsupported(node);
  for (TSNode child : namedChildren(node)) {
    std::string k = kind(child);
    if (k == "class_body")
      fail(node, "anonymous classes are not supported");
    if (k == "initializer_expression")
      fail(node, "object initialisers are not supported");
    if (k == "type_arguments")
      fail(node, "generic classes are not supported");
  }
  if (kind(type) == "generic_type" || kind(type) == "generic_name")
    fail(node, "generic classes are not supported");
  TSNode args = field(node, "arguments");
  return newObject(node, text(type),
                   ts_node_is_null(args) ? std::vector<TSNode>{} : argumentNodes(args));
}

// A null whose class nothing determined, such as an argument to print.
void CStyleImporter::reportUntypedNulls() {
  module.walk([&](NullLitOp op) {
    if (isa<ClassType, AnyType>(op.getType()))
      return;
    unsigned line = 0, column = 0;
    if (auto location = dyn_cast<FileLineColLoc>(op.getLoc())) {
      line = location.getLine();
      column = location.getColumn();
    }
    diagnostics.error("the class of this null cannot be determined", line, column);
  });
}

//===----------------------------------------------------------------------===//
// Inheritance
//===----------------------------------------------------------------------===//

void CStyleImporter::resolveBases() {
  for (auto &cls : classes) {
    if (ts_node_is_null(cls->baseName))
      continue;
    std::string name = text(cls->baseName);
    cls->base = findClass(name);
    if (!cls->base)
      fail(cls->baseName, "unknown base class '" + name + "'");
  }
  for (auto &cls : classes) {
    ClassInfo *walk = cls->base;
    for (size_t depth = 0; walk; walk = walk->base, ++depth)
      if (walk == cls.get() || depth > classes.size())
        fail(cls->baseName, "inheritance cycle through '" + cls->name + "'");
  }
}

// Rules that only hold across classes, checked once all members are known.
void CStyleImporter::checkHierarchy() {
  for (auto &cls : classes) {
    if (!cls->base)
      continue;
    // A derived class without a constructor gets one that calls the base
    // constructor without arguments. TypeScript instead inherits the base's.
    if (cls->constructors.empty()) {
      ClassInfo *ancestor = cls->base;
      while (ancestor && ancestor->constructors.empty())
        ancestor = ancestor->base;
      bool hasDefault = !ancestor;
      if (ancestor)
        for (Function *ctor : ancestor->constructors)
          hasDefault = hasDefault || ctor->paramTypes.empty();
      if (!hasDefault)
        fail(cls->declaration, "'" + cls->name + "' needs a constructor, since '" +
                                   ancestor->name + "' has none without parameters");
    }
    for (auto &field : cls->fields)
      if (lookupField(cls->base, field->name) || lookupStatic(cls->base, field->name))
        fail(field->declaration, "field '" + field->name + "' hides a field of a base class, "
                                 "which is not supported");
    for (auto &member : cls->members) {
      if (member->isCtor || member->isStatic)
        continue;
      Function *overridden = nullptr;
      for (Function *candidate : lookupMethods(cls->base, member->name))
        if (!candidate->isStatic && candidate->paramTypes == member->paramTypes)
          overridden = candidate;
      if (!overridden || !overridesAreExplicit())
        continue;
      // C# hides a base method unless both sides opt in to overriding.
      if (!member->isOverride)
        fail(member->declaration, "'" + member->name + "' hides a method of '" +
                                      overridden->owner->name +
                                      "'; hiding is not supported, so mark it override");
      if (!overridden->isVirtual && !overridden->isAbstract && !overridden->isOverride)
        fail(member->declaration, "'" + member->name + "' overrides a method of '" +
                                      overridden->owner->name + "' that is not virtual");
    }
    if (!cls->isAbstract)
      for (ClassInfo *ancestor = cls->base; ancestor; ancestor = ancestor->base)
        for (auto &member : ancestor->members) {
          if (!member->isAbstract)
            continue;
          bool implemented = false;
          for (Function *candidate : lookupMethods(cls.get(), member->name))
            implemented = implemented || (!candidate->isAbstract &&
                                          candidate->paramTypes == member->paramTypes);
          if (!implemented)
            fail(cls->declaration, "'" + cls->name + "' does not implement abstract method '" +
                                       member->name + "'");
        }
  }
}

// Every constructor of a derived class starts by running a base constructor:
// the one it names, or the base's constructor without parameters.
void CStyleImporter::importSuperInit(Function &ctor) {
  ClassInfo &base = *ctor.owner->base;
  TSNode at = ts_node_is_null(ctor.superCall) ? ctor.declaration : ctor.superCall;
  std::vector<Value> values;
  for (TSNode argument : ctor.superArguments)
    values.push_back(requiredExpr(argument));
  if (base.constructors.empty()) {
    if (!values.empty())
      fail(at, "class '" + base.name + "' has no constructor that takes arguments");
    SuperInitOp::create(builder, loc(at), FlatSymbolRefAttr(), ValueRange());
    return;
  }
  Function *target = resolveOverload(base.constructors, values);
  if (!target)
    fail(at, "no constructor of '" + base.name + "' accepts these arguments");
  SuperInitOp::create(builder, loc(at), FlatSymbolRefAttr::get(&context, target->symbol),
                      ValueRange(values));
}

Value CStyleImporter::superCall(TSNode node, const std::string &name,
                                std::vector<TSNode> arguments) {
  if (!currentClass || staticContext)
    fail(node, "super calls are only possible in methods and constructors");
  if (!currentClass->base)
    fail(node, "'" + currentClass->name + "' has no base class");
  std::vector<Function *> candidates = lookupMethods(currentClass->base, name);
  if (candidates.empty())
    fail(node, "no base class of '" + currentClass->name + "' has a method '" + name + "'");
  std::vector<Value> values;
  for (TSNode argument : arguments)
    values.push_back(requiredExpr(argument));
  Function *target = resolveOverload(candidates, values);
  if (!target)
    fail(node, "no method '" + name + "' of a base class accepts these arguments");
  if (target->isStatic)
    fail(node, "static method '" + name + "' must be called through its class");
  if (target->isAbstract)
    fail(node, "abstract method '" + name + "' has no body to call");
  Type result = returnTypeOf(node, *target);
  SmallVector<Type, 1> results;
  if (result)
    results.push_back(result);
  auto callee = SymbolRefAttr::get(&context, target->owner->name,
                                   {FlatSymbolRefAttr::get(&context, target->symbol)});
  auto call = SuperCallOp::create(builder, loc(node), results, callee, ValueRange(values));
  return result ? call.getResult() : Value();
}

Value CStyleImporter::typeTest(TSNode node, Value value, Type type) {
  Location l = loc(node);
  if (isa<AnyType>(value.getType()))
    return DynIsOp::create(builder, l, boolType(), value, TypeAttr::get(type));
  // A value whose type is known: only a null object fails the test.
  if (value.getType() == type) {
    if (isa<ClassType>(type))
      return binary(node, "!=", value, NullLitOp::create(builder, l, NullType::get(&context)));
    return BoolLitOp::create(builder, l, boolType(), builder.getBoolAttr(true));
  }
  if (!isa<ClassType>(value.getType()) || !isa<ClassType>(type))
    fail(node, "this value can never hold that type");
  return InstanceOfOp::create(builder, l, boolType(), value,
                              cast<ClassType>(type).getClassName());
}

Value CStyleImporter::instanceOf(TSNode node, Value value, TSNode typeNode) {
  if (isa<AnyType>(value.getType())) {
    if (findClass(text(typeNode)))
      return typeTest(node, value, classType(text(typeNode)));
    if (Type type = boxedType(text(typeNode)))
      return typeTest(node, value, type);
    fail(typeNode, "unknown class '" + text(typeNode) + "'");
  }
  ClassInfo *from = classOfType(value.getType());
  ClassInfo *to = findClass(text(typeNode));
  if (!from)
    fail(node, "only objects can be tested with instanceof");
  if (!to)
    fail(typeNode, "unknown class '" + text(typeNode) + "'");
  Type target = classType(to->name);
  // A test against a base class only checks for null.
  if (isAssignable(value.getType(), target))
    coerce(value, target);
  else if (!isAssignable(target, value.getType()))
    fail(node, "'" + from->name + "' and '" + to->name + "' are unrelated classes");
  return InstanceOfOp::create(builder, loc(node), boolType(), value, to->name);
}

Value CStyleImporter::castTo(TSNode node, TSNode typeNode, TSNode valueNode) {
  // `(Object) x` and `(object) x` make a value dynamic, as `x as any` does.
  std::string typeName = text(typeNode);
  if (typeName == "dynamic" || typeName == "any" || typeName == "Object" || typeName == "object") {
    Value value = requiredExpr(valueNode);
    coerce(value, anyType());
    return value;
  }
  ClassInfo *to = findClass(text(typeNode));
  // `(Integer) x`, `(int) x`: a checked conversion of a dynamic value.
  if (!to) {
    Type type = boxedType(text(typeNode));
    if (!type)
      unsupported(node);
    Value value = requiredExpr(valueNode);
    if (value.getType() == type)
      return value;
    if (!isa<AnyType>(value.getType()))
      fail(node, "only a dynamic value can be cast to '" + text(typeNode) + "'");
    coerce(value, type);
    return value;
  }
  Value value = requiredExpr(valueNode);
  Type target = classType(to->name);
  if (coerce(value, target))
    return value;
  if (!isAssignable(target, value.getType()))
    fail(node, "cannot convert '" + text(valueNode) + "' to unrelated class '" + to->name + "'");
  return DowncastOp::create(builder, loc(node), target, value);
}
