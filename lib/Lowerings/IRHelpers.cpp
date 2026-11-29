#include "grand/Lowerings/IRHelpers.h"

#include "mlir/IR/BuiltinAttributes.h"

using namespace mlir;
using namespace grand;

namespace {

bool blockAlwaysExits(Region &region) {
  if (region.empty())
    return false;
  for (Operation &op : region.front())
    if (alwaysExits(&op))
      return true;
  return false;
}

bool containsBreak(Region &region) {
  bool found = false;
  region.walk<WalkOrder::PreOrder>([&](Operation *op) {
    if (isa<WhileOp, DoWhileOp, ForOp>(op))
      return WalkResult::skip();
    if (isa<BreakOp>(op)) {
      found = true;
      return WalkResult::interrupt();
    }
    return WalkResult::advance();
  });
  return found;
}

bool isLiteralTrue(Region &region) {
  if (region.empty() || region.front().empty())
    return false;
  auto result = dyn_cast<RegionResultOp>(region.front().back());
  if (!result)
    return false;
  auto literal = result.getValue().getDefiningOp<BoolLitOp>();
  return literal && literal.getValue();
}

} // namespace

bool grand::alwaysExits(Operation *op) {
  if (isa<ReturnOp, BreakOp, ContinueOp>(op))
    return true;
  if (auto ifOp = dyn_cast<IfOp>(op))
    return blockAlwaysExits(ifOp.getThenRegion()) && blockAlwaysExits(ifOp.getElseRegion());
  if (auto loop = dyn_cast<WhileOp>(op))
    return isLiteralTrue(loop.getCondRegion()) && !containsBreak(loop.getBodyRegion());
  if (auto forOp = dyn_cast<ForOp>(op)) {
    ForLoopOp loop = forOp.getLoop();
    bool forever = loop.getCondRegion().empty() || loop.getCondRegion().front().empty() ||
                   isLiteralTrue(loop.getCondRegion());
    return forever && !containsBreak(loop.getBodyRegion());
  }
  return false;
}

bool grand::isDiscardable(Operation *op) {
  return isa<AddOp, SubOp, MulOp, DivOp, RemOp, NegOp, BitAndOp, BitOrOp, BitXorOp, BitNotOp,
             ShlOp, ShrOp, UShrOp, CmpOp, NotOp, IntLitOp, BoolLitOp, StrLitOp, StrConcatOp,
             StrLenOp, StrEqOp, ToStringOp, LoadOp, GlobalRefOp, ThisOp, NullLitOp, FieldRefOp,
             UpcastOp, InstanceOfOp, ToDynamicOp, DynTruthyOp, DynIsOp, UnionWrapOp, UnionWidenOp, UnionIsOp, UnionGetOp>(op);
}

std::string grand::sourceNameOf(FuncOp func) {
  return func.getSourceName() ? func.getSourceName()->str() : func.getSymName().str();
}

bool grand::isPrivate(Operation *op) {
  auto access = op->getAttrOfType<StringAttr>("access");
  return access && access.getValue() == "private";
}

FuncOp grand::overriddenMethod(ClassOp cls, FuncOp func) {
  if (func.getCtor() || func.getIsStatic() || isPrivate(func))
    return nullptr;
  for (ClassOp base = cls.getBaseClass(); base; base = base.getBaseClass())
    for (FuncOp candidate : base.getOps<FuncOp>())
      if (!candidate.getCtor() && !candidate.getIsStatic() && !isPrivate(candidate) &&
          sourceNameOf(candidate) == sourceNameOf(func) &&
          candidate.getArgumentTypes() == func.getArgumentTypes())
        return candidate;
  return nullptr;
}

ClassOp grand::classNamed(ModuleOp module, Type type) {
  auto cls = dyn_cast<ClassType>(type);
  if (!cls)
    return nullptr;
  return dyn_cast_or_null<ClassOp>(SymbolTable::lookupSymbolIn(
      module, StringAttr::get(module.getContext(), cls.getClassName())));
}

std::string grand::uniqueName(const std::string &base, const std::set<std::string> &taken) {
  if (!taken.count(base))
    return base;
  for (unsigned i = 2;; ++i) {
    std::string candidate = base + "_" + std::to_string(i);
    if (!taken.count(candidate))
      return candidate;
  }
}

std::string grand::typeSuffix(Type type) {
  if (isa<IntType>(type))
    return "Int";
  if (isa<BoolType>(type))
    return "Bool";
  if (auto cls = dyn_cast<ClassType>(type))
    return cls.getClassName().str();
  return "String";
}

void grand::lineAndColumn(Location location, unsigned &line, unsigned &column) {
  line = column = 0;
  if (auto position = dyn_cast<FileLineColLoc>(location)) {
    line = position.getLine();
    column = position.getColumn();
  }
}

Value grand::intLiteral(OpBuilder &builder, Location location, int64_t value) {
  auto attr = builder.getIntegerAttr(builder.getIntegerType(64, /*isSigned=*/true), value);
  return IntLitOp::create(builder, location, builder.getType<IntType>(32), attr);
}

Value grand::buildTruthiness(OpBuilder &builder, Location location, Value value) {
  Type type = value.getType();
  Type boolType = builder.getType<BoolType>();
  if (isa<BoolType>(type))
    return value;
  if (isa<IntType>(type)) {
    Value zero = intLiteral(builder, location, 0);
    return CmpOp::create(builder, location, "ne", value, zero);
  }
  if (isa<ClassType>(type)) {
    Value none = NullLitOp::create(builder, location, type);
    return CmpOp::create(builder, location, "ne", value, none);
  }
  Value empty = StrLitOp::create(builder, location, builder.getType<StringType>(),
                                 builder.getStringAttr(""));
  Value equal = StrEqOp::create(builder, location, boolType, value, empty);
  return NotOp::create(builder, location, boolType, equal);
}
