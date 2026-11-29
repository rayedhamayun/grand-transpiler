#include "grand/Dialect/GrandDialect.h"

#include "mlir/IR/Builders.h"
#include "mlir/IR/BuiltinOps.h"
#include "mlir/IR/DialectImplementation.h"
#include "mlir/Interfaces/FunctionImplementation.h"
#include "llvm/ADT/SmallPtrSet.h"
#include "llvm/ADT/StringSet.h"

#include <functional>
#include "llvm/ADT/TypeSwitch.h"

using namespace mlir;
using namespace grand;

#include "grand/Dialect/GrandDialect.cpp.inc"

#define GET_TYPEDEF_CLASSES
#include "grand/Dialect/GrandTypes.cpp.inc"

#define GET_OP_CLASSES
#include "grand/Dialect/GrandOps.cpp.inc"

void GrandDialect::initialize() {
  addTypes<
#define GET_TYPEDEF_LIST
#include "grand/Dialect/GrandTypes.cpp.inc"
      >();
  addOperations<
#define GET_OP_LIST
#include "grand/Dialect/GrandOps.cpp.inc"
      >();
}

// Checks that a value-producing region ends in region_result of `type`.
static LogicalResult verifyResultRegion(Operation *op, Region &region, Type type,
                                        StringRef name) {
  auto result = dyn_cast_or_null<RegionResultOp>(
      region.empty() || region.front().empty() ? nullptr : &region.front().back());
  if (!result)
    return op->emitOpError() << name << " region must end in region_result";
  if (result.getValue().getType() != type)
    return op->emitOpError() << name << " region must produce " << type;
  return success();
}

static bool isInsideLoop(Operation *op) {
  // The cond, init and step regions cannot hold statements in any source
  // language, so any enclosing loop region qualifies.
  return op->getParentOfType<WhileOp>() || op->getParentOfType<DoWhileOp>() ||
         op->getParentOfType<ForOp>();
}

static LogicalResult verifyRefStores(Operation *op, Value ref, Type valueType) {
  if (cast<RefType>(ref.getType()).getPointee() != valueType)
    return op->emitOpError("value type does not match reference type");
  return success();
}

ParseResult FuncOp::parse(OpAsmParser &parser, OperationState &result) {
  auto buildFuncType = [](Builder &builder, ArrayRef<Type> argTypes,
                          ArrayRef<Type> results, function_interface_impl::VariadicFlag,
                          std::string &) {
    return builder.getFunctionType(argTypes, results);
  };
  return function_interface_impl::parseFunctionOp(
      parser, result, /*allowVariadic=*/false,
      getFunctionTypeAttrName(result.name), buildFuncType,
      getArgAttrsAttrName(result.name), getResAttrsAttrName(result.name));
}

void FuncOp::print(OpAsmPrinter &printer) {
  function_interface_impl::printFunctionOp(
      printer, *this, /*isVariadic=*/false, getFunctionTypeAttrName(),
      getArgAttrsAttrName(), getResAttrsAttrName());
}

// Access and static only mean something for members of a class.
static LogicalResult verifyMember(Operation *op, std::optional<StringRef> access) {
  if (!access)
    return success();
  if (*access != "private" && *access != "protected")
    return op->emitOpError("access must be private or protected");
  if (!isa<ClassOp>(op->getParentOp()))
    return op->emitOpError("only class members have an access level");
  return success();
}

LogicalResult FuncOp::verify() {
  if (getFunctionType().getNumResults() > 1)
    return emitOpError("may return at most one value");
  if (failed(verifyMember(*this, getAccess())))
    return failure();
  if (getIsStatic() && (getCtor() || !isa<ClassOp>((*this)->getParentOp())))
    return emitOpError("only a method of a class can be static");
  if (getIsAbstract()) {
    auto cls = dyn_cast<ClassOp>((*this)->getParentOp());
    if (!cls || !cls.getIsAbstract() || getCtor() || getIsStatic())
      return emitOpError("only an instance method of an abstract class can be abstract");
    if (!getBody().empty())
      for (Operation &op : getBody().front())
        if (!isa<VarOp>(op))
          return emitOpError("an abstract method has no body");
  }
  if (getCtor()) {
    if (!isa<ClassOp>((*this)->getParentOp()))
      return emitOpError("constructor must be inside a class");
    if (getFunctionType().getNumResults() != 0)
      return emitOpError("constructor cannot return a value");
    if (getEntry())
      return emitOpError("constructor cannot be the entry point");
  }
  if (getEntry() && isa<ClassOp>((*this)->getParentOp()))
    return emitOpError("a method cannot be the entry point");
  return success();
}

//===----------------------------------------------------------------------===//
// Classes and objects
//===----------------------------------------------------------------------===//

// Classes live at module level, so references are resolved from there rather
// than from the nearest symbol table, which may be a class.
static ClassOp lookupClass(Operation *from, StringRef name) {
  auto module = from->getParentOfType<ModuleOp>();
  if (!module)
    return nullptr;
  return dyn_cast_or_null<ClassOp>(
      SymbolTable::lookupSymbolIn(module, StringAttr::get(from->getContext(), name)));
}

static ClassOp lookupClass(Operation *op, Type type) {
  auto classType = dyn_cast<ClassType>(type);
  return classType ? lookupClass(op, classType.getClassName()) : nullptr;
}

static LogicalResult verifyCallTypes(Operation *op, FuncOp callee, ValueRange args,
                                     TypeRange results) {
  FunctionType type = callee.getFunctionType();
  if (TypeRange(args) != TypeRange(type.getInputs()))
    return op->emitOpError("argument types do not match '") << callee.getSymName() << "'";
  if (results != TypeRange(type.getResults()))
    return op->emitOpError("result type does not match '") << callee.getSymName() << "'";
  return success();
}

ClassOp ClassOp::getBaseClass() {
  if (!getBase())
    return nullptr;
  return lookupClass(*this, *getBase());
}

bool ClassOp::isSubclassOf(ClassOp other) {
  // Bounded, so a cycle that the verifier has yet to reject cannot loop.
  ClassOp cls = *this;
  for (unsigned depth = 0; cls && depth < 1000; ++depth, cls = cls.getBaseClass())
    if (cls == other)
      return true;
  return false;
}

llvm::SmallVector<ClassOp> grand::classesBaseFirst(ModuleOp module) {
  llvm::SmallVector<ClassOp> out;
  llvm::SmallPtrSet<Operation *, 8> placed;
  llvm::SmallPtrSet<Operation *, 8> placing;
  std::function<void(ClassOp, unsigned)> place = [&](ClassOp cls, unsigned depth) {
    if (!cls || placed.contains(cls) || !placing.insert(cls).second || depth > 1000)
      return;
    place(cls.getBaseClass(), depth + 1);
    // Classes that the initialisers of static fields use: they run when the
    // class is defined in TypeScript.
    for (GlobalOp global : cls.getMembers().front().getOps<GlobalOp>())
      global.walk([&](Operation *op) {
        if (auto made = dyn_cast<NewOp>(op))
          place(lookupClass(cls, made.getType()), depth + 1);
        else if (auto call = dyn_cast<CallOp>(op); call && !call.getCallee().getNestedReferences().empty())
          place(dyn_cast_or_null<ClassOp>(
                    SymbolTable::lookupSymbolIn(module, call.getCallee().getRootReference())),
                depth + 1);
      });
    if (placed.insert(cls).second)
      out.push_back(cls);
  };
  for (ClassOp cls : module.getOps<ClassOp>())
    place(cls, 0);
  return out;
}

LogicalResult ClassOp::verify() {
  if (!getBase())
    return success();
  ClassOp base = getBaseClass();
  if (!base)
    return emitOpError("unknown base class '") << *getBase() << "'";
  if (base.isSubclassOf(*this))
    return emitOpError("inheritance cycle through '") << *getBase() << "'";
  return success();
}

// The class of a class-typed value, or null.
static ClassOp classOf(Operation *op, Value value) { return lookupClass(op, value.getType()); }

LogicalResult UpcastOp::verify() {
  ClassOp from = classOf(*this, getValue()), to = classOf(*this, getResult());
  if (!from || !to || from == to || !from.isSubclassOf(to))
    return emitOpError("result must be a base class of the operand");
  return success();
}

LogicalResult DowncastOp::verify() {
  ClassOp from = classOf(*this, getValue()), to = classOf(*this, getResult());
  if (!from || !to || from == to || !to.isSubclassOf(from))
    return emitOpError("result must derive from the operand's class");
  return success();
}

LogicalResult InstanceOfOp::verify() {
  ClassOp from = classOf(*this, getValue());
  ClassOp to = lookupClass(*this, getCls());
  if (!from || !to || !to.isSubclassOf(from))
    return emitOpError("tested class must derive from the operand's class");
  return success();
}

LogicalResult SuperInitOp::verify() {
  auto func = dyn_cast<FuncOp>((*this)->getParentOp());
  auto cls = func ? dyn_cast<ClassOp>(func->getParentOp()) : nullptr;
  if (!cls || !func.getCtor() || !cls.getBaseClass())
    return emitOpError("must be in a constructor of a derived class");
  ClassOp base = cls.getBaseClass();
  if (!getCtor()) {
    for (auto other : base.getOps<FuncOp>())
      if (other.getCtor())
        return emitOpError("must name one of the base class's constructors");
    if (!getArgs().empty())
      return emitOpError("base class without a constructor takes no arguments");
    return success();
  }
  auto ctor = dyn_cast_or_null<FuncOp>(SymbolTable::lookupSymbolIn(base, *getCtor()));
  if (!ctor || !ctor.getCtor())
    return emitOpError("'") << *getCtor() << "' is not a constructor of " << base.getSymName();
  return verifyCallTypes(*this, ctor, getArgs(), {});
}

LogicalResult SuperCallOp::verify() {
  auto func = dyn_cast<FuncOp>((*this)->getParentOp());
  auto cls = func ? dyn_cast<ClassOp>(func->getParentOp()) : nullptr;
  while (func && !cls) {
    func = func->getParentOfType<FuncOp>();
    cls = func ? dyn_cast<ClassOp>(func->getParentOp()) : nullptr;
  }
  if (!cls || func.getIsStatic() || !cls.getBaseClass())
    return emitOpError("must be in a method or constructor of a derived class");
  ClassOp owner = lookupClass(*this, getMethod().getRootReference());
  if (!owner || !cls.getBaseClass().isSubclassOf(owner))
    return emitOpError("must call a method of a base class");
  auto method =
      dyn_cast_or_null<FuncOp>(SymbolTable::lookupSymbolIn(owner, getMethod().getLeafReference()));
  if (!method || method.getCtor() || method.getIsStatic() || method.getIsAbstract())
    return emitOpError("'") << getMethod() << "' is not a method with a body";
  return verifyCallTypes(*this, method, getArgs(), (*this)->getResultTypes());
}

LogicalResult FieldOp::verify() {
  if (failed(verifyMember(*this, getAccess())))
    return failure();
  if (getInit().empty())
    return success();
  return verifyResultRegion(*this, getInit(), getType(), "init");
}

LogicalResult ThisOp::verify() {
  // The receiver exists in methods, constructors and field initialisers.
  Operation *owner = (*this)->getParentOp();
  while (owner && !isa<FuncOp, FieldOp, GlobalOp, ClassOp, ModuleOp>(owner))
    owner = owner->getParentOp();
  auto cls = owner ? dyn_cast_or_null<ClassOp>(owner->getParentOp()) : nullptr;
  auto func = dyn_cast_or_null<FuncOp>(owner);
  if (!cls || !isa<FuncOp, FieldOp>(owner) || (func && func.getIsStatic()))
    return emitOpError("must be inside a method, constructor or field initialiser");
  if (cls.getInstanceType() != getType())
    return emitOpError("type must be the enclosing class ") << cls.getInstanceType();
  return success();
}

LogicalResult NewOp::verify() {
  ClassOp cls = lookupClass(*this, getType());
  if (!cls)
    return emitOpError("unknown class ") << getType();
  if (cls.getIsAbstract())
    return emitOpError("cannot create an object of abstract class ") << cls.getSymName();
  if (!getCtor()) {
    for (auto func : cls.getOps<FuncOp>())
      if (func.getCtor())
        return emitOpError("must name one of the class's constructors");
    if (!getArgs().empty())
      return emitOpError("class without a constructor takes no arguments");
    return success();
  }
  auto ctor = dyn_cast_or_null<FuncOp>(SymbolTable::lookupSymbolIn(cls, *getCtor()));
  if (!ctor || !ctor.getCtor())
    return emitOpError("'") << *getCtor() << "' is not a constructor of " << cls.getSymName();
  return verifyCallTypes(*this, ctor, getArgs(), {});
}

LogicalResult FieldRefOp::verify() {
  ClassOp cls = lookupClass(*this, getObject().getType());
  if (!cls)
    return emitOpError("unknown class ") << getObject().getType();
  auto field = dyn_cast_or_null<FieldOp>(SymbolTable::lookupSymbolIn(cls, getFieldAttr()));
  if (!field)
    return emitOpError("class ") << cls.getSymName() << " has no field '" << getField() << "'";
  if (getRef().getType().getPointee() != field.getType())
    return emitOpError("reference type does not match the field's type");
  return success();
}

LogicalResult MethodCallOp::verify() {
  ClassOp cls = lookupClass(*this, getReceiver().getType());
  if (!cls)
    return emitOpError("unknown class ") << getReceiver().getType();
  auto method = dyn_cast_or_null<FuncOp>(SymbolTable::lookupSymbolIn(cls, getMethodAttr()));
  if (!method || method.getCtor())
    return emitOpError("class ") << cls.getSymName() << " has no method '" << getMethod() << "'";
  return verifyCallTypes(*this, method, getArgs(), (*this)->getResultTypes());
}

LogicalResult NullLitOp::verify() {
  if (auto unionType = dyn_cast<UnionType>(getType()))
    return unionType.contains(NullType::get(getContext()))
               ? success()
               : emitOpError("the union has no null alternative");
  if (!isa<ClassType, AnyType>(getType()))
    return emitOpError("the class of this null was never determined");
  return success();
}

LogicalResult GlobalOp::verify() {
  if (failed(verifyMember(*this, getAccess())))
    return failure();
  if (getInit().empty())
    return success();
  return verifyResultRegion(*this, getInit(), getType(), "init");
}

LogicalResult ReturnOp::verify() {
  auto func = (*this)->getParentOfType<FuncOp>();
  if (!func)
    return emitOpError("must be inside a function");
  auto expected = func.getFunctionType().getResults();
  if (expected.empty() != !getValue())
    return emitOpError("value does not match the function's return type");
  if (getValue() && getValue().getType() != expected.front())
    return emitOpError("returns ") << getValue().getType() << ", expected " << expected.front();
  return success();
}

LogicalResult VarOp::verify() {
  Type pointee = getRef().getType().getPointee();
  if (getInit() && getInit().getType() != pointee)
    return emitOpError("initialiser type does not match variable type");
  if (getIsParam() && !isa_and_nonnull<BlockArgument>(getInit()))
    return emitOpError("parameter must be initialised from a block argument");
  return success();
}

LogicalResult LoadOp::verify() {
  return verifyRefStores(*this, getRef(), getResult().getType());
}

LogicalResult StoreOp::verify() {
  return verifyRefStores(*this, getRef(), getValue().getType());
}

LogicalResult CompoundAssignOp::verify() {
  static const llvm::StringSet<> kinds = {"add", "sub",    "mul",    "div", "rem",
                                          "bit_and", "bit_or", "bit_xor", "shl", "shr",
                                          "ushr", "concat"};
  if (!kinds.contains(getKind()))
    return emitOpError("unknown kind '") << getKind() << "'";
  return verifyRefStores(*this, getRef(), getValue().getType());
}

LogicalResult IncDecOp::verify() {
  if (getDelta() != 1 && getDelta() != -1)
    return emitOpError("delta must be 1 or -1");
  if (cast<RefType>(getRef().getType()).getPointee() != getResult().getType())
    return emitOpError("result type must match the reference type");
  return success();
}

LogicalResult CmpOp::verify() {
  static const llvm::StringSet<> preds = {"eq", "ne", "lt", "le", "gt", "ge"};
  if (!preds.contains(getPred()))
    return emitOpError("unknown predicate '") << getPred() << "'";
  if (!isConcreteType(getLhs().getType()))
    return emitOpError("dynamic values and unions are compared with dyn_binary");
  if (isa<StringType>(getLhs().getType()))
    return emitOpError("strings are compared with str_eq");
  if (isa<BoolType>(getLhs().getType()) && getPred() != "eq" && getPred() != "ne")
    return emitOpError("booleans support only eq and ne");
  if (isa<ClassType>(getLhs().getType()) && getPred() != "eq" && getPred() != "ne")
    return emitOpError("objects support only eq and ne, which compare references");
  return success();
}

template <typename OpT>
static LogicalResult verifyLogical(OpT op) {
  return verifyResultRegion(op, op.getRhs(), op.getResult().getType(), "rhs");
}

LogicalResult LogicalAndOp::verify() { return verifyLogical(*this); }
LogicalResult LogicalOrOp::verify() { return verifyLogical(*this); }

LogicalResult TernaryOp::verify() {
  Type type = getResult().getType();
  if (failed(verifyResultRegion(*this, getThenRegion(), type, "then")))
    return failure();
  return verifyResultRegion(*this, getElseRegion(), type, "else");
}

LogicalResult WhileOp::verify() {
  return verifyResultRegion(*this, getCondRegion(), BoolType::get(getContext()), "cond");
}

LogicalResult DoWhileOp::verify() {
  return verifyResultRegion(*this, getCondRegion(), BoolType::get(getContext()), "cond");
}

ForLoopOp ForOp::getLoop() { return dyn_cast<ForLoopOp>(getInitRegion().front().back()); }

LogicalResult ForOp::verify() {
  if (getInitRegion().front().empty() || !getLoop())
    return emitOpError("region must end in for_loop");
  return success();
}

LogicalResult ForLoopOp::verify() {
  if (getCondRegion().empty() || getCondRegion().front().empty())
    return success();
  return verifyResultRegion(*this, getCondRegion(), BoolType::get(getContext()), "cond");
}

LogicalResult BreakOp::verify() {
  return isInsideLoop(*this) ? success() : emitOpError("must be inside a loop");
}

LogicalResult ContinueOp::verify() {
  return isInsideLoop(*this) ? success() : emitOpError("must be inside a loop");
}

LogicalResult ToStringOp::verify() {
  if (isa<ClassType>(getValue().getType()))
    return emitOpError("objects have no portable string form");
  if (isa<UnionType>(getValue().getType()))
    return emitOpError("a union is converted one alternative at a time");
  auto style = getBoolStyle();
  // A dynamic value may hold a bool, so it records how the source prints one.
  if (isa<AnyType>(getValue().getType())) {
    if (style && *style != "lower" && *style != "pascal")
      return emitOpError("bool_style must be `lower` or `pascal`");
  } else if (isa<BoolType>(getValue().getType())) {
    if (!style || (*style != "lower" && *style != "pascal"))
      return emitOpError("bool operand requires bool_style `lower` or `pascal`");
  } else if (style) {
    return emitOpError("bool_style is only valid on bool operands");
  }
  return success();
}

//===----------------------------------------------------------------------===//
// Dynamic values and unions
//===----------------------------------------------------------------------===//

bool grand::isConcreteType(Type type) {
  return isa<IntType, BoolType, StringType, ClassType>(type);
}

// null, int, bool, string, then classes by name. Null comes first so code that
// branches on a union tests for it first.
static std::pair<unsigned, StringRef> unionOrderKey(Type type) {
  if (isa<NullType>(type))
    return {0, ""};
  if (isa<IntType>(type))
    return {1, ""};
  if (isa<BoolType>(type))
    return {2, ""};
  if (isa<StringType>(type))
    return {3, ""};
  if (auto cls = dyn_cast<ClassType>(type))
    return {4, cls.getClassName()};
  return {5, ""};
}

SmallVector<Type> grand::canonicalUnionAlternatives(ArrayRef<Type> types) {
  SmallVector<Type> out(types.begin(), types.end());
  llvm::stable_sort(out, [](Type a, Type b) { return unionOrderKey(a) < unionOrderKey(b); });
  out.erase(std::unique(out.begin(), out.end()), out.end());
  return out;
}

LogicalResult UnionType::verify(function_ref<InFlightDiagnostic()> emitError,
                                ArrayRef<Type> alternatives) {
  bool onlyNull = alternatives.size() == 1 && isa<NullType>(alternatives.front());
  if (alternatives.size() < 2 && !onlyNull)
    return emitError() << "a union needs at least two alternatives, or only null";
  for (Type type : alternatives)
    if (!isConcreteType(type) && !isa<NullType>(type))
      return emitError() << "union alternative " << type
                         << " is not null, int, bool, string or a class";
  if (SmallVector<Type>(alternatives.begin(), alternatives.end()) !=
      canonicalUnionAlternatives(alternatives))
    return emitError() << "union alternatives must be sorted and distinct";
  return success();
}

LogicalResult ToDynamicOp::verify() {
  if (!isConcreteType(getValue().getType()))
    return emitOpError("operand must be int, bool, string or an object");
  return success();
}

LogicalResult FromDynamicOp::verify() {
  if (!isConcreteType(getType()))
    return emitOpError("result must be int, bool, string or an object");
  return success();
}

LogicalResult DynBinaryOp::verify() {
  static const llvm::StringSet<> arithmetic = {"add", "sub", "mul", "div", "rem"};
  static const llvm::StringSet<> comparisons = {"lt", "le", "gt", "ge", "eq", "ne"};
  bool compares = comparisons.contains(getKind());
  if (!compares && !arithmetic.contains(getKind()))
    return emitOpError("unknown kind '") << getKind() << "'";
  if (compares != isa<BoolType>(getType()))
    return emitOpError("comparisons produce bool, other kinds a dynamic value");
  return success();
}

LogicalResult DynIsOp::verify() {
  if (!isConcreteType(getTested()))
    return emitOpError("can only test for int, bool, string or a class");
  if (isa<ClassType>(getTested()) && !lookupClass(*this, getTested()))
    return emitOpError("unknown class ") << getTested();
  return success();
}

LogicalResult DynFieldRefOp::verify() {
  if (!isa<AnyType>(getRef().getType().getPointee()))
    return emitOpError("a field found by name holds a dynamic value");
  return success();
}

LogicalResult UnionWrapOp::verify() {
  if (!getType().contains(getValue().getType()))
    return emitOpError("operand type is not an alternative of ") << getType();
  return success();
}

LogicalResult UnionWidenOp::verify() {
  SmallVector<Type> expected(getValue().getType().getAlternatives());
  expected.push_back(NullType::get(getContext()));
  if (getValue().getType().contains(NullType::get(getContext())) ||
      getType() != UnionType::get(getContext(), expected))
    return emitOpError("result must be the operand's union with null added");
  return success();
}

LogicalResult UnionIsOp::verify() {
  if (!getValue().getType().contains(getAlternative()))
    return emitOpError("tested type is not an alternative of ") << getValue().getType();
  return success();
}

LogicalResult UnionGetOp::verify() {
  if (!getValue().getType().contains(getType()))
    return emitOpError("result type is not an alternative of ") << getValue().getType();
  return success();
}
