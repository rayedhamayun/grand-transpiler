// Removes dynamic values by working out, from how a program uses them, which
// types each one can hold. A variable that only ever holds numbers becomes an
// int; one that holds numbers and strings becomes union<int, string>, which
// union-to-tagged-class turns into a class where the target has no unions.
//
// 1. Every variable, parameter, field, global and function result of type any
//    is a slot. Starting from the values converted to any, types flow through
//    stores, calls, returns and dynamic operators until nothing changes.
// 2. Each slot gets the type of what it holds: the one type, the nearest
//    common base class, or a union.
// 3. Dynamic operators become typed ones. An operator on a union branches on
//    the alternative the union holds.
//
// A type test narrows: inside `if (typeof x === "number") { ... }` (or the
// arm of a ternary, or the rhs of &&), reads of x hold a number. x is a local,
// a global or a field of `this`.
//
// A slot nothing is ever stored in, such as a parameter of a function no code
// in the file calls, takes its type from how it is used instead: methods and
// fields used on it pick the class that has them all, passing it where a
// typed value is expected gives it that type, and arithmetic other than `+`
// makes it an int.

#include "llvm/ADT/ScopeExit.h"
#include "grand/Core/Transpiler.h"
#include "grand/Lowerings/IRHelpers.h"
#include "grand/Lowerings/Lowerings.h"

#include "mlir/IR/IRMapping.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/DenseSet.h"
#include "llvm/ADT/SmallPtrSet.h"
#include "llvm/ADT/TypeSwitch.h"

#include <functional>

using namespace mlir;
using namespace grand;

namespace {

// The types a dynamic value may hold at run time.
struct TypeSet {
  SmallVector<Type, 4> types;
  bool null = false;

  bool insert(Type type) {
    // A union adds what it may hold.
    if (auto unionType = dyn_cast<UnionType>(type)) {
      bool changed = false;
      for (Type alternative : unionType.getAlternatives())
        changed |= insert(alternative);
      return changed;
    }
    if (isa<NullType>(type)) {
      bool changed = !null;
      null = true;
      return changed;
    }
    if (!isConcreteType(type) || llvm::is_contained(types, type))
      return false;
    types.push_back(type);
    types = canonicalUnionAlternatives(types);
    return true;
  }
  bool merge(const TypeSet &other) {
    bool changed = false;
    for (Type type : other.types)
      changed |= insert(type);
    if (other.null && !null)
      changed = null = true;
    return changed;
  }
  bool has(Type type) const { return llvm::is_contained(types, type); }
  bool empty() const { return types.empty() && !null; }
};

bool isArithmetic(StringRef kind) {
  return kind == "add" || kind == "sub" || kind == "mul" || kind == "div" || kind == "rem";
}

class DynamicTypeInference {
public:
  DynamicTypeInference(ModuleOp module, const LoweringContext &lowering, Diagnostics &diagnostics)
      : module(module), diagnostics(diagnostics), context(module.getContext()),
        builder(module.getContext()) {
    // Typed code keeps the meaning the source language gave dynamic values.
    if (lowering.source) {
      boolStyle = lowering.source->boolTextStyle;
      nullText = lowering.source->nullText;
      nullIsZero = lowering.source->nullIsZero;
    }
  }

  LogicalResult run() {
    collectParameters();
    // Sets only grow and are bounded by the program's types, so this ends.
    // A type inferred from uses can make other slots' types known, so flow
    // runs again after each round of them.
    do {
      do {
        changed = false;
        // Narrowing may depend on sets that are still growing.
        narrowed.clear();
        module.walk([&](Operation *op) { transfer(op); });
        unifyOverrides();
      } while (changed);
    } while (inferFromUses());

    if (failed(chooseTypes()))
      return failure();
    collectDynamicOps();
    retype();
    SmallVector<LoadOp> loads;
    module.walk([&](LoadOp load) { loads.push_back(load); });
    for (LoadOp load : loads)
      applyNarrowing(load);
    if (failed(replaceDynamicOps()) || failed(convertAtUses()))
      return failure();
    removePlaceholderNulls();
    foldLiteralLogic();
    return success(!errors);
  }

  // `x && true` and `x || false` are `x`: a test that folded to a constant
  // leaves nothing to check.
  void foldLiteralLogic() {
    SmallVector<Operation *> ops;
    module.walk([&](Operation *op) {
      if (isa<LogicalAndOp, LogicalOrOp>(op))
        ops.push_back(op);
    });
    for (Operation *op : ops) {
      std::optional<bool> rhs = literalOf(op->getRegion(0));
      if (rhs && *rhs == isa<LogicalAndOp>(op)) {
        op->getResult(0).replaceAllUsesWith(op->getOperand(0));
        op->erase();
      }
    }

    // A dynamic `a && b` became `a ? b : a`; for a bool `a` it is `a && b`
    // again, and `a ? a : b` is `a || b`.
    SmallVector<TernaryOp> ternaries;
    module.walk([&](TernaryOp op) {
      if (isa<BoolType>(op.getType()))
        ternaries.push_back(op);
    });
    auto readsAgain = [](Region &region, LoadOp first) {
      Block &block = region.front();
      if (block.getOperations().size() != 2)
        return false;
      auto load = dyn_cast<LoadOp>(block.front());
      return load && sameLocation(load.getRef(), first.getRef()) &&
             cast<RegionResultOp>(block.back()).getValue() == load.getResult();
    };
    for (TernaryOp op : ternaries) {
      auto first = op.getCond().getDefiningOp<LoadOp>();
      if (!first)
        continue;
      OpBuilder builder(op);
      Operation *logical = nullptr;
      if (readsAgain(op.getElseRegion(), first)) {
        logical = LogicalAndOp::create(builder, op.getLoc(), op.getType(), op.getCond());
        logical->getRegion(0).takeBody(op.getThenRegion());
      } else if (readsAgain(op.getThenRegion(), first)) {
        logical = LogicalOrOp::create(builder, op.getLoc(), op.getType(), op.getCond());
        logical->getRegion(0).takeBody(op.getElseRegion());
      }
      if (logical) {
        op.getResult().replaceAllUsesWith(logical->getResult(0));
        op.erase();
      }
    }
  }

private:
  //===--------------------------------------------------------------------===//
  // Analysis
  //===--------------------------------------------------------------------===//

  // The slot a reference names: a var, field or global op.
  Operation *slotOf(Value ref) {
    Operation *def = ref.getDefiningOp();
    if (!def)
      return nullptr;
    if (isa<VarOp>(def))
      return def;
    if (auto global = dyn_cast<GlobalRefOp>(def))
      return SymbolTable::lookupSymbolIn(module, global.getGlobal());
    if (auto field = dyn_cast<FieldRefOp>(def))
      if (ClassOp cls = classNamed(module, field.getObject().getType()))
        return SymbolTable::lookupSymbolIn(cls, field.getFieldAttr());
    return nullptr;
  }

  static Type declaredType(Operation *slot) {
    if (auto var = dyn_cast<VarOp>(slot))
      return var.getRef().getType().getPointee();
    if (auto field = dyn_cast<FieldOp>(slot))
      return field.getType();
    return cast<GlobalOp>(slot).getType();
  }

  TypeSet setOfSlot(Operation *slot) {
    if (!slot)
      return {};
    Type declared = declaredType(slot);
    if (isa<AnyType>(declared))
      return slots[slot];
    TypeSet set;
    set.insert(declared);
    return set;
  }

  TypeSet setOf(Value value) {
    if (isa<AnyType>(value.getType()))
      return values[value];
    TypeSet set;
    set.insert(value.getType());
    return set;
  }

  void addTo(TypeSet &into, const TypeSet &from) { changed |= into.merge(from); }

  void flowIntoSlot(Operation *slot, const TypeSet &set) {
    if (slot && isa<AnyType>(declaredType(slot)))
      addTo(slots[slot], set);
  }

  void flowIntoValue(Value value, const TypeSet &set) {
    if (isa<AnyType>(value.getType()))
      addTo(values[value], set);
  }

  // The fields a dynamic field reference may mean, one per class the object
  // may be.
  SmallVector<FieldOp> dynamicFields(DynFieldRefOp ref) {
    SmallVector<FieldOp> out;
    for (Type type : setOf(ref.getObject()).types)
      for (ClassOp cls = classNamed(module, type); cls; cls = cls.getBaseClass())
        if (auto field = dyn_cast_or_null<FieldOp>(SymbolTable::lookupSymbolIn(
                cls, StringAttr::get(context, ref.getField())))) {
          out.push_back(field);
          break;
        }
    return out;
  }

  static bool isStringLength(DynFieldRefOp ref) {
    return ref.getField() == "length" || ref.getField() == "Length";
  }

  TypeSet loadSet(Value ref) {
    if (auto dynamic = ref.getDefiningOp<DynFieldRefOp>()) {
      TypeSet set;
      for (FieldOp field : dynamicFields(dynamic))
        set.merge(setOfSlot(field));
      if (isStringLength(dynamic) && setOf(dynamic.getObject()).has(StringType::get(context)))
        set.insert(IntType::get(context, 32));
      return set;
    }
    return setOfSlot(slotOf(ref));
  }

  void storeInto(Value ref, const TypeSet &set) {
    if (auto dynamic = ref.getDefiningOp<DynFieldRefOp>()) {
      for (FieldOp field : dynamicFields(dynamic))
        flowIntoSlot(field, set);
      return;
    }
    flowIntoSlot(slotOf(ref), set);
  }

  // The result of an arithmetic operator for every pair of operand types.
  // Null counts as 0 where the source says so (TypeScript), and otherwise
  // makes the result null (C#).
  TypeSet arithmeticSet(StringRef kind, const TypeSet &lhs, const TypeSet &rhs) {
    TypeSet set;
    Type intType = IntType::get(context, 32), stringType = StringType::get(context);
    Type nullType = NullType::get(context);
    auto withNull = [&](const TypeSet &from) {
      SmallVector<Type, 4> types(from.types.begin(), from.types.end());
      if (from.null)
        types.push_back(nullType);
      return types;
    };
    for (Type a : withNull(lhs))
      for (Type b : withNull(rhs)) {
        if (kind == "add" && (isa<StringType>(a) || isa<StringType>(b)))
          set.insert(stringType);
        else if (isa<NullType>(a) || isa<NullType>(b))
          set.insert(nullIsZero ? intType : nullType);
        else if (isa<IntType>(a) && isa<IntType>(b))
          set.insert(intType);
      }
    return set;
  }

  TypeSet resultSet(FuncOp func) {
    TypeSet set;
    if (func.getResultTypes().empty())
      return set;
    if (isa<AnyType>(func.getResultTypes().front()))
      return results[func];
    set.insert(func.getResultTypes().front());
    return set;
  }

  void flowCall(FuncOp callee, ValueRange args, Operation *call) {
    if (!callee)
      return;
    if (!callee.getBody().empty()) {
      Block &body = callee.getBody().front();
      for (auto [index, arg] : llvm::enumerate(args))
        if (index < body.getNumArguments())
          flowIntoValue(body.getArgument(index), setOf(arg));
    }
    if (call && call->getNumResults() == 1)
      flowIntoValue(call->getResult(0), resultSet(callee));
  }

  // A method and every method that overrides it, since a call may reach any.
  SmallVector<FuncOp> dispatchTargets(FuncOp method) {
    SmallVector<FuncOp> out = {method};
    auto owner = dyn_cast<ClassOp>(method->getParentOp());
    if (!owner || method.getIsStatic() || method.getCtor())
      return out;
    for (ClassOp cls : module.getOps<ClassOp>())
      if (cls != owner && cls.isSubclassOf(owner))
        for (FuncOp func : cls.getOps<FuncOp>())
          if (!func.getCtor() && !func.getIsStatic() &&
              sourceNameOf(func) == sourceNameOf(method) &&
              func.getArgumentTypes() == method.getArgumentTypes())
            out.push_back(func);
    return out;
  }

  // The method `name` of a class or its bases that takes `arity` arguments.
  FuncOp findMethod(ClassOp cls, StringRef name, unsigned arity) {
    for (; cls; cls = cls.getBaseClass())
      for (FuncOp func : cls.getOps<FuncOp>())
        if (!func.getCtor() && !func.getIsStatic() && sourceNameOf(func) == name &&
            func.getNumArguments() == arity)
          return func;
    return nullptr;
  }

  FuncOp lookupFunc(Operation *scope, Attribute symbol) {
    if (!scope)
      return nullptr;
    if (auto ref = dyn_cast<SymbolRefAttr>(symbol))
      return dyn_cast_or_null<FuncOp>(SymbolTable::lookupSymbolIn(scope, ref));
    return nullptr;
  }

  void transfer(Operation *op) {
    llvm::TypeSwitch<Operation *>(op)
        .Case<ToDynamicOp>([&](ToDynamicOp o) {
          TypeSet set;
          set.insert(o.getValue().getType());
          flowIntoValue(o.getResult(), set);
        })
        .Case<NullLitOp>([&](NullLitOp o) {
          TypeSet set;
          set.null = true;
          flowIntoValue(o.getResult(), set);
        })
        .Case<LoadOp>([&](LoadOp o) {
          TypeSet set = loadSet(o.getRef());
          Narrowing narrowing = narrowedType(o);
          if (narrowing)
            set = narrow(set, narrowing);
          flowIntoValue(o.getResult(), set);
        })
        .Case<StoreOp>([&](StoreOp o) {
          TypeSet set = setOf(o.getValue());
          storeInto(o.getRef(), set);
          flowIntoValue(o.getResult(), set);
        })
        .Case<CompoundAssignOp>([&](CompoundAssignOp o) {
          if (!isa<AnyType>(o.getRef().getType().getPointee()))
            return;
          TypeSet current = loadSet(o.getRef());
          Narrowing narrowing = narrowingAt(o, o.getRef());
          if (narrowing)
            current = narrow(current, narrowing);
          TypeSet set = arithmeticSet(o.getKind(), current, setOf(o.getValue()));
          storeInto(o.getRef(), set);
          flowIntoValue(o.getResult(), set);
        })
        .Case<IncDecOp>([&](IncDecOp o) {
          TypeSet set;
          set.insert(IntType::get(context, 32));
          if (isa<AnyType>(o.getRef().getType().getPointee()))
            storeInto(o.getRef(), set);
          flowIntoValue(o.getResult(), set);
        })
        .Case<VarOp>([&](VarOp o) {
          if (o.getInit())
            flowIntoSlot(o, setOf(o.getInit()));
        })
        .Case<RegionResultOp>([&](RegionResultOp o) {
          Operation *parent = o->getParentOp();
          if (isa<FieldOp, GlobalOp>(parent))
            flowIntoSlot(parent, setOf(o.getValue()));
          else if (isa<TernaryOp>(parent))
            flowIntoValue(parent->getResult(0), setOf(o.getValue()));
        })
        .Case<ReturnOp>([&](ReturnOp o) {
          auto func = o->getParentOfType<FuncOp>();
          if (o.getValue() && !func.getResultTypes().empty() &&
              isa<AnyType>(func.getResultTypes().front()))
            addTo(results[func], setOf(o.getValue()));
        })
        .Case<CallOp>([&](CallOp o) { flowCall(lookupFunc(module, o.getCallee()), o.getArgs(), o); })
        .Case<SuperCallOp>([&](SuperCallOp o) {
          flowCall(lookupFunc(module, o.getMethod()), o.getArgs(), o);
        })
        .Case<NewOp>([&](NewOp o) {
          if (o.getCtor())
            flowCall(lookupFunc(classNamed(module, o.getType()), o.getCtorAttr()), o.getArgs(),
                     nullptr);
        })
        .Case<SuperInitOp>([&](SuperInitOp o) {
          auto cls = o->getParentOfType<ClassOp>();
          if (o.getCtor() && cls && cls.getBaseClass())
            flowCall(lookupFunc(cls.getBaseClass(), o.getCtorAttr()), o.getArgs(), nullptr);
        })
        .Case<MethodCallOp>([&](MethodCallOp o) {
          ClassOp cls = classNamed(module, o.getReceiver().getType());
          if (FuncOp method = lookupFunc(cls, o.getMethodAttr()))
            for (FuncOp target : dispatchTargets(method))
              flowCall(target, o.getArgs(), o);
        })
        .Case<DynBinaryOp>([&](DynBinaryOp o) {
          if (isArithmetic(o.getKind()))
            flowIntoValue(o.getResult(),
                          arithmeticSet(o.getKind(), setOf(o.getLhs()), setOf(o.getRhs())));
        })
        .Case<DynNegOp>([&](DynNegOp o) {
          TypeSet operand = setOf(o.getValue()), set;
          if (operand.has(IntType::get(context, 32)) || (operand.null && nullIsZero))
            set.insert(IntType::get(context, 32));
          if (operand.null && !nullIsZero)
            set.null = true;
          flowIntoValue(o.getResult(), set);
        })
        .Case<DynCallOp>([&](DynCallOp o) {
          for (Type type : setOf(o.getReceiver()).types)
            if (FuncOp method = findMethod(classNamed(module, type), o.getMethod(),
                                           o.getArgs().size()))
              for (FuncOp target : dispatchTargets(method))
                flowCall(target, o.getArgs(), o);
        });
  }

  //===--------------------------------------------------------------------===//
  // Narrowing by type tests
  //===--------------------------------------------------------------------===//

  // What type tests proved about a read: that the value holds `holds`, or
  // that it holds none of `excluded`.
  struct Narrowing {
    Type holds;
    SmallVector<Type, 2> excluded;
    explicit operator bool() const { return holds || !excluded.empty(); }
  };

  // True if two references name the same location: one local, one global, or
  // one field of `this`. Only those can be narrowed.
  // Two objects that are the same where both are read: `this`, or reads of
  // the same narrowable location.
  static bool sameObject(Value a, Value b) {
    if (a.getDefiningOp<ThisOp>() && b.getDefiningOp<ThisOp>())
      return true;
    auto loadA = a.getDefiningOp<LoadOp>(), loadB = b.getDefiningOp<LoadOp>();
    return loadA && loadB && narrowable(loadA.getRef()) &&
           sameLocation(loadA.getRef(), loadB.getRef());
  }

  static bool sameLocation(Value a, Value b) {
    if (a == b)
      return true;
    auto globalA = a.getDefiningOp<GlobalRefOp>(), globalB = b.getDefiningOp<GlobalRefOp>();
    if (globalA && globalB)
      return globalA.getGlobal() == globalB.getGlobal();
    auto fieldA = a.getDefiningOp<FieldRefOp>(), fieldB = b.getDefiningOp<FieldRefOp>();
    return fieldA && fieldB && fieldA.getField() == fieldB.getField() &&
           sameObject(fieldA.getObject(), fieldB.getObject());
  }

  // Locations a type test can narrow: locals, globals, and fields reached
  // from `this` or from such a location, as TypeScript narrows `s.value`.
  static bool narrowable(Value ref) {
    if (ref.getDefiningOp<VarOp>() || ref.getDefiningOp<GlobalRefOp>())
      return true;
    auto field = ref.getDefiningOp<FieldRefOp>();
    if (!field)
      return false;
    if (field.getObject().getDefiningOp<ThisOp>())
      return true;
    auto load = field.getObject().getDefiningOp<LoadOp>();
    return load && narrowable(load.getRef());
  }

  // True if `op` assigns `ref`, or the object a field location is read from.
  static bool assignsTo(Operation *op, Value ref) {
    if (isa<StoreOp, CompoundAssignOp, IncDecOp>(op) && sameLocation(op->getOperand(0), ref))
      return true;
    if (auto field = ref.getDefiningOp<FieldRefOp>())
      if (auto load = field.getObject().getDefiningOp<LoadOp>())
        return assignsTo(op, load.getRef());
    return false;
  }

  // True if anything in `region` other than `except` assigns the location
  // `ref` names. A compound assignment reads before it writes, so its own
  // write does not end what was proved about its read.
  static bool assignsIn(Region &region, Value ref, Operation *except = nullptr) {
    return region
        .walk([&](Operation *op) {
          return op != except && assignsTo(op, ref) ? WalkResult::interrupt()
                                                    : WalkResult::advance();
        })
        .wasInterrupted();
  }

  static bool assigns(Operation *op, Value ref) {
    bool found = assignsTo(op, ref);
    for (Region &region : op->getRegions())
      found = found || assignsIn(region, ref);
    return found;
  }

  // The test `condition` makes of the variable `ref`, looking through `!`:
  // the type, and whether the condition is true when the value holds it.
  static std::optional<std::pair<Type, bool>> testOf(Value condition, Value ref) {
    bool holds = true;
    while (auto negation = condition.getDefiningOp<NotOp>()) {
      condition = negation.getValue();
      holds = !holds;
    }
    auto is = condition.getDefiningOp<DynIsOp>();
    auto tested = is ? is.getValue().getDefiningOp<LoadOp>() : nullptr;
    if (!tested || !sameLocation(tested.getRef(), ref))
      return std::nullopt;
    return std::make_pair(is.getTested(), holds);
  }

  static bool regionExits(Region &region) {
    if (region.empty())
      return false;
    for (Operation &op : region.front())
      if (alwaysExits(&op))
        return true;
    return false;
  }

  static void addTest(Narrowing &result, Type type, bool holds) {
    if (holds) {
      // A type an enclosing test ruled out cannot be held here: the code is
      // unreachable, and only what the tests proved applies.
      if (!result.holds && !llvm::is_contained(result.excluded, type))
        result.holds = type;
    } else if (!llvm::is_contained(result.excluded, type)) {
      result.excluded.push_back(type);
    }
  }

  static Value regionValue(Region &region) {
    if (region.empty() || region.front().empty())
      return Value();
    auto result = dyn_cast<RegionResultOp>(region.front().back());
    return result ? result.getValue() : Value();
  }

  // Records what `condition` being `whenTrue` proves about the location `ref`:
  // through `!`, both sides of a true `&&`, and both sides of a false `||`.
  static void collectTests(Value condition, Value ref, bool whenTrue, Narrowing &result) {
    if (!condition)
      return;
    while (auto negation = condition.getDefiningOp<NotOp>()) {
      condition = negation.getValue();
      whenTrue = !whenTrue;
    }
    if (auto is = condition.getDefiningOp<DynIsOp>()) {
      auto tested = is.getValue().getDefiningOp<LoadOp>();
      if (tested && sameLocation(tested.getRef(), ref))
        addTest(result, is.getTested(), whenTrue);
    } else if (auto compare = condition.getDefiningOp<DynBinaryOp>();
               compare && (compare.getKind() == "eq" || compare.getKind() == "ne")) {
      // `x !== null` true, or `x === null` false, rules out null.
      auto isNull = [](Value value) { return bool(value.getDefiningOp<NullLitOp>()); };
      Value other = isNull(compare.getRhs()) ? compare.getLhs()
                    : isNull(compare.getLhs()) ? compare.getRhs()
                                               : Value();
      auto tested = other ? other.getDefiningOp<LoadOp>() : nullptr;
      bool equal = compare.getKind() == "eq";
      if (tested && sameLocation(tested.getRef(), ref) && equal != whenTrue)
        addTest(result, NullType::get(compare.getContext()), false);
    } else if (auto both = condition.getDefiningOp<LogicalAndOp>(); both && whenTrue) {
      collectTests(both.getLhs(), ref, true, result);
      collectTests(regionValue(both.getRhs()), ref, true, result);
    } else if (auto either = condition.getDefiningOp<LogicalOrOp>(); either && !whenTrue) {
      collectTests(either.getLhs(), ref, false, result);
      collectTests(regionValue(either.getRhs()), ref, false, result);
    }
  }

  static bool containsBreakOp(Region &region) {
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

  // The type a value stored by `op` has, if it is one known type.
  Type storedType(Value value) {
    TypeSet stored = setOf(value);
    return stored.types.size() == 1 && !stored.null ? stored.types.front() : Type();
  }

  Narrowing narrowedType(LoadOp load) { return narrowingAt(load, load.getRef()); }

  // The type of the value a region stores into `ref` last, if that store is
  // at the top of the region and the value has one known type.
  Type lastStoredType(Region &region, Value ref) {
    if (region.empty())
      return Type();
    for (Operation &op : llvm::reverse(region.front())) {
      if (!assigns(&op, ref))
        continue;
      auto store = dyn_cast<StoreOp>(op);
      return store && sameLocation(store.getRef(), ref) ? storedType(store.getValue()) : Type();
    }
    return Type();
  }

  // What the code before `at` proves about the location `ref`, walking out
  // from `at`:
  //  - a branch guarded by a type test (if, ?:, && and || sides, while body);
  //  - an earlier `if (test)` whose branch leaves, for the code after it;
  //  - an earlier `while (test)` without break, for the code after it;
  //  - the value stored just before, in straight-line code.
  // An assignment before `at`, or anywhere in a loop around it, ends the walk.
  // Computed before the tests are rewritten, and remembered.
  Narrowing narrowingAt(Operation *at, Value ref) {
    auto found = narrowed.find(at);
    if (found != narrowed.end())
      return found->second;
    Narrowing result;
    if (narrowable(ref)) {
      bool stop = false;
      for (Operation *op = at; op && !result.holds && !stop;) {
        for (Operation *before = op->getPrevNode(); before && !result.holds;
             before = before->getPrevNode()) {
          if (auto ifOp = dyn_cast<IfOp>(before)) {
            if (regionExits(ifOp.getThenRegion()) && !assignsIn(ifOp.getElseRegion(), ref)) {
              collectTests(ifOp.getCond(), ref, false, result);
              continue;
            }
            if (regionExits(ifOp.getElseRegion()) && !assignsIn(ifOp.getThenRegion(), ref)) {
              collectTests(ifOp.getCond(), ref, true, result);
              continue;
            }
            // `if (x === null) { x = 10; }`: either the test failed, or the
            // branch stored a value, so what both rule out is ruled out.
            if (!assignsIn(ifOp.getElseRegion(), ref))
              if (Type stored = lastStoredType(ifOp.getThenRegion(), ref)) {
                Narrowing failed;
                collectTests(ifOp.getCond(), ref, false, failed);
                for (Type excluded : failed.excluded)
                  if (!passes(stored, excluded))
                    addTest(result, excluded, false);
                stop = true;
                break;
              }
          }
          if (auto loop = dyn_cast<WhileOp>(before); loop && !containsBreakOp(loop.getBodyRegion())) {
            // The loop ends when its condition is false.
            collectTests(regionValue(loop.getCondRegion()), ref, false, result);
            if (assignsIn(loop.getBodyRegion(), ref)) {
              stop = true;
              break;
            }
            continue;
          }
          if (auto store = dyn_cast<StoreOp>(before); store && sameLocation(store.getRef(), ref)) {
            if (Type type = storedType(store.getValue()))
              addTest(result, type, true);
            stop = true;
            break;
          }
          if (auto var = dyn_cast<VarOp>(before); var && var.getRef() == ref) {
            if (var.getInit() && !var.getIsParam())
              if (Type type = storedType(var.getInit()))
                addTest(result, type, true);
            stop = true;
            break;
          }
          if (assigns(before, ref)) {
            stop = true;
            break;
          }
        }
        if (result.holds || stop)
          break;

        Region *region = op->getParentRegion();
        Operation *parent = region ? region->getParentOp() : nullptr;
        if (!parent || isa<FuncOp>(parent))
          break;
        // The region the read is in runs when `condition` is `whenTrue`.
        Value condition;
        bool whenTrue = true;
        bool loop = false;
        if (auto ifOp = dyn_cast<IfOp>(parent)) {
          condition = ifOp.getCond();
          whenTrue = region == &ifOp.getThenRegion();
        } else if (auto ternary = dyn_cast<TernaryOp>(parent)) {
          condition = ternary.getCond();
          whenTrue = region == &ternary.getThenRegion();
        } else if (auto both = dyn_cast<LogicalAndOp>(parent)) {
          condition = both.getLhs();
        } else if (auto either = dyn_cast<LogicalOrOp>(parent)) {
          condition = either.getLhs();
          whenTrue = false;
        } else if (auto whileOp = dyn_cast<WhileOp>(parent)) {
          loop = true;
          // The condition is tested again before every pass of the body.
          if (region == &whileOp.getBodyRegion())
            condition = regionValue(whileOp.getCondRegion());
        } else if (isa<DoWhileOp, ForLoopOp, ForOp>(parent)) {
          loop = true;
        }
        // A loop's condition and body run again after the body: what holds
        // before the loop no longer does once anything in it assigns.
        if (loop && assigns(parent, ref)) {
          // The while condition is tested before every pass, so it still
          // guards the body.
          if (auto whileOp = dyn_cast<WhileOp>(parent); whileOp && region == &whileOp.getBodyRegion())
            collectTests(condition, ref, whenTrue, result);
          break;
        }
        collectTests(condition, ref, whenTrue, result);
        op = parent;
      }
    }
    narrowed[at] = result;
    return result;
  }

  // True if a value of `type` passes a test for `tested`.
  bool passes(Type type, Type tested) {
    ClassOp cls = classNamed(module, type), wanted = classNamed(module, tested);
    return type == tested || (cls && wanted && cls.isSubclassOf(wanted));
  }

  // True if failed tests for `excluded` rule out a value of `type`: it
  // passes one of them, or it is an abstract class whose every concrete
  // subclass does.
  bool ruledOut(Type type, ArrayRef<Type> excluded) {
    if (llvm::any_of(excluded, [&](Type tested) { return passes(type, tested); }))
      return true;
    ClassOp cls = classNamed(module, type);
    if (!cls || !cls.getIsAbstract())
      return false;
    bool any = false;
    for (ClassOp other : module.getOps<ClassOp>()) {
      if (other == cls || other.getIsAbstract() || !other.isSubclassOf(cls))
        continue;
      any = true;
      if (llvm::none_of(excluded, [&](Type tested) { return passes(other.getInstanceType(), tested); }))
        return false;
    }
    return any;
  }

  // What a value in `set` can be once the tests of `narrowing` are known.
  TypeSet narrow(const TypeSet &set, const Narrowing &narrowing) {
    TypeSet out;
    if (narrowing.holds) {
      ClassOp wanted = classNamed(module, narrowing.holds);
      for (Type type : set.types) {
        ClassOp cls = classNamed(module, type);
        if (passes(type, narrowing.holds))
          out.insert(type);
        else if (cls && wanted && wanted.isSubclassOf(cls))
          out.insert(narrowing.holds);
      }
      return out;
    }
    for (Type type : set.types)
      if (!ruledOut(type, narrowing.excluded))
        out.insert(type);
    // A value that fails a type test may still be null, unless a test for
    // null failed.
    out.null = set.null && !llvm::is_contained(narrowing.excluded, Type(NullType::get(context)));
    return out;
  }

  // True if a use of `value` needs a member, or a conversion, that `base`
  // lacks, so a narrowed read must be downcast for it.
  bool needsDerived(Value value, ClassOp base) {
    for (Operation *user : value.getUsers()) {
      if (auto call = dyn_cast<DynCallOp>(user); call && call.getReceiver() == value) {
        if (!findMethod(base, call.getMethod(), call.getArgs().size()))
          return true;
      } else if (auto field = dyn_cast<DynFieldRefOp>(user); field && field.getObject() == value) {
        FieldOp found;
        for (ClassOp owner = base; owner && !found; owner = owner.getBaseClass())
          found = dyn_cast_or_null<FieldOp>(SymbolTable::lookupSymbolIn(owner, field.getFieldAttr()));
        if (!found)
          return true;
      } else if (auto convert = dyn_cast<FromDynamicOp>(user)) {
        if (classNamed(module, convert.getType()) != base)
          return true;
      } else if (!isa<DynBinaryOp, DynTruthyOp, DynIsOp, ToStringOp>(user)) {
        return true;
      }
    }
    return false;
  }

  // Gives a narrowed read the type its tests proved: an alternative of a
  // union, or a derived class of an object. A union with several alternatives
  // left keeps its type, and branches on it skip the ruled-out ones.
  void applyNarrowing(LoadOp load) {
    Narrowing narrowing = narrowedType(load);
    Type type = load.getType();
    if (!narrowing)
      return;
    Type target;
    if (auto unionType = dyn_cast<UnionType>(type)) {
      if (narrowing.holds) {
        if (unionType.contains(narrowing.holds)) {
          target = narrowing.holds;
        } else if (ClassOp wanted = classNamed(module, narrowing.holds)) {
          // A Dog in a union that holds an Animal: get the Animal, then the Dog.
          for (Type alternative : unionType.getAlternatives())
            if (ClassOp cls = classNamed(module, alternative); cls && wanted.isSubclassOf(cls)) {
              OpBuilder::InsertionGuard guard(builder);
              builder.setInsertionPointAfter(load);
              Value held = UnionGetOp::create(builder, load.getLoc(), alternative, load);
              bool derived = needsDerived(load.getResult(), cls);
              Value value = derived ? Value(DowncastOp::create(builder, load.getLoc(),
                                                               narrowing.holds, held))
                                    : held;
              load.getResult().replaceAllUsesExcept(value, held.getDefiningOp());
              return;
            }
        }
      } else {
        SmallVector<Type> rest;
        for (Type alternative : unionType.getAlternatives())
          if (!ruledOut(alternative, narrowing.excluded))
            rest.push_back(alternative);
        if (rest.size() == 1)
          target = rest.front();
        else if (rest.size() < unionType.getAlternatives().size())
          possible[load.getResult()] = rest;
      }
    } else if (narrowing.holds) {
      ClassOp from = classNamed(module, type), to = classNamed(module, narrowing.holds);
      if (from && to && from != to && to.isSubclassOf(from) && needsDerived(load.getResult(), from))
        target = narrowing.holds;
    }
    if (!target || target == type)
      return;
    OpBuilder::InsertionGuard guard(builder);
    builder.setInsertionPointAfter(load);
    Value value = isa<UnionType>(type)
                      ? Value(UnionGetOp::create(builder, load.getLoc(), target, load))
                      : Value(DowncastOp::create(builder, load.getLoc(), target, load));
    load.getResult().replaceAllUsesExcept(value, value.getDefiningOp());
  }

  //===--------------------------------------------------------------------===//
  // Types from uses
  //===--------------------------------------------------------------------===//

  // The loads of a slot.
  SmallVector<Operation *> slotLoads(Operation *slot) {
    SmallVector<Operation *> loads;
    auto collect = [&](Value ref) {
      for (Operation *user : ref.getUsers())
        if (isa<LoadOp>(user))
          loads.push_back(user);
    };
    if (auto var = dyn_cast<VarOp>(slot)) {
      collect(var.getRef());
    } else {
      module.walk([&](Operation *op) {
        if (isa<GlobalRefOp, FieldRefOp>(op) && slotOf(op->getResult(0)) == slot)
          collect(op->getResult(0));
      });
    }
    return loads;
  }

  // The ops that read a slot's value or update it in place.
  SmallVector<Operation *> slotUses(Operation *slot) {
    SmallVector<Value> refs;
    if (auto var = dyn_cast<VarOp>(slot)) {
      refs.push_back(var.getRef());
    } else {
      module.walk([&](Operation *op) {
        if (isa<GlobalRefOp, FieldRefOp>(op) && slotOf(op->getResult(0)) == slot)
          refs.push_back(op->getResult(0));
      });
    }
    SmallVector<Operation *> uses;
    for (Value ref : refs)
      for (Operation *user : ref.getUsers()) {
        if (auto load = dyn_cast<LoadOp>(user))
          uses.append(load->getUsers().begin(), load->getUsers().end());
        else
          uses.push_back(user);
      }
    return uses;
  }

  // The topmost class that has every member in `methods` and `fields`, or null
  // if no class has them all, or several unrelated classes do.
  Type classWithMembers(const std::vector<std::pair<std::string, unsigned>> &methods,
                        const std::set<std::string> &fields, Operation *slot) {
    SmallVector<ClassOp> candidates;
    for (ClassOp cls : module.getOps<ClassOp>()) {
      bool all = true;
      for (auto &[name, arity] : methods)
        all = all && findMethod(cls, name, arity);
      for (const std::string &name : fields) {
        bool found = false;
        for (ClassOp owner = cls; owner && !found; owner = owner.getBaseClass())
          found = SymbolTable::lookupSymbolIn(owner, StringAttr::get(context, name)) &&
                  isa<FieldOp>(SymbolTable::lookupSymbolIn(owner, StringAttr::get(context, name)));
        all = all && found;
      }
      // The class must also support what is done with the results, along
      // chains such as `x.child().value`.
      if (all)
        for (Operation *use : slotLoads(slot))
          all = all && supportsUses(cls.getInstanceType(), use->getResult(0));
      if (all)
        candidates.push_back(cls);
    }
    for (ClassOp top : candidates)
      if (llvm::all_of(candidates, [&](ClassOp other) { return other.isSubclassOf(top); }))
        return top.getInstanceType();
    return nullptr;
  }

  // True if a value of class `type` supports every member used on `value`,
  // following chains such as `x.child().child().value`.
  bool supportsUses(Type type, Value value, unsigned depth = 0) {
    if (depth > 8)
      return true;
    ClassOp cls = classNamed(module, type);
    for (Operation *user : value.getUsers()) {
      if (auto call = dyn_cast<DynCallOp>(user); call && call.getReceiver() == value) {
        FuncOp method = cls ? findMethod(cls, call.getMethod(), call.getArgs().size()) : nullptr;
        if (!method)
          return false;
        if (!method.getResultTypes().empty() &&
            !supportsUses(method.getResultTypes().front(), call.getResult(), depth + 1))
          return false;
      } else if (auto field = dyn_cast<DynFieldRefOp>(user); field && field.getObject() == value) {
        FieldOp found;
        for (ClassOp owner = cls; owner && !found; owner = owner.getBaseClass())
          found = dyn_cast_or_null<FieldOp>(SymbolTable::lookupSymbolIn(owner, field.getFieldAttr()));
        if (!found)
          return false;
        for (Operation *fieldUser : field->getUsers())
          if (auto load = dyn_cast<LoadOp>(fieldUser))
            if (!supportsUses(found.getType(), load.getResult(), depth + 1))
              return false;
      }
    }
    return true;
  }

  // The type the uses of `slot` imply, or null if they imply none or several.
  Type typeFromUses(Operation *slot) {
    std::vector<std::pair<std::string, unsigned>> methods;
    std::set<std::string> fields;
    SmallVector<Type> hints;
    Type intType = IntType::get(context, 32);
    for (Operation *use : slotUses(slot)) {
      if (auto call = dyn_cast<DynCallOp>(use))
        methods.push_back({call.getMethod().str(), unsigned(call.getArgs().size())});
      else if (auto field = dyn_cast<DynFieldRefOp>(use))
        fields.insert(field.getField().str());
      else if (auto convert = dyn_cast<FromDynamicOp>(use))
        hints.push_back(convert.getType());
      else if (auto store = dyn_cast<StoreOp>(use)) {
        // Stored somewhere typed: the field or variable's type. A field of an
        // object whose class is itself inferred is found on a later round.
        Value target = store.getRef();
        if (auto field = target.getDefiningOp<DynFieldRefOp>()) {
          for (FieldOp candidate : dynamicFields(field))
            if (isConcreteType(candidate.getType()))
              hints.push_back(candidate.getType());
        } else if (isConcreteType(cast<RefType>(target.getType()).getPointee())) {
          hints.push_back(cast<RefType>(target.getType()).getPointee());
        }
      }
      else if (auto binary = dyn_cast<DynBinaryOp>(use)) {
        StringRef kind = binary.getKind();
        if (kind != "add" && kind != "eq" && kind != "ne")
          hints.push_back(intType);
      } else if (isa<DynNegOp, IncDecOp>(use)) {
        hints.push_back(intType);
      } else if (auto assign = dyn_cast<CompoundAssignOp>(use)) {
        if (assign.getKind() != "add")
          hints.push_back(intType);
      }
    }
    if (!methods.empty() || !fields.empty()) {
      Type cls = classWithMembers(methods, fields, slot);
      if (!cls)
        return nullptr;
      hints.push_back(cls);
    }
    if (hints.empty())
      return nullptr;
    for (Type hint : hints)
      if (hint != hints.front())
        return nullptr;
    return hints.front();
  }

  // Gives each slot that nothing is stored in the type its uses imply. True if
  // any slot got one.
  bool inferFromUses() {
    bool any = false;
    module.walk([&](Operation *op) {
      if (!isa<VarOp, FieldOp, GlobalOp>(op) || !isa<AnyType>(declaredType(op)) ||
          !slots[op].empty() || inferredFromUses.count(op))
        return;
      if (Type type = typeFromUses(op)) {
        slots[op].insert(type);
        inferredFromUses.insert(op);
        any = true;
      }
    });
    return any;
  }

  // The parameter variable of each function argument.
  void collectParameters() {
    module.walk([&](FuncOp func) {
      if (func.getBody().empty())
        return;
      for (Operation &op : func.getBody().front())
        if (auto var = dyn_cast<VarOp>(op))
          if (var.getIsParam())
            parameters[{func, cast<BlockArgument>(var.getInit()).getArgNumber()}] = var;
    });
  }

  VarOp parameter(FuncOp func, unsigned index) { return parameters.lookup({func, index}); }

  // A method and the one it overrides must keep identical signatures, so they
  // share what their parameters and results may hold.
  void unifyOverrides() {
    for (ClassOp cls : module.getOps<ClassOp>())
      for (FuncOp func : cls.getOps<FuncOp>()) {
        FuncOp base = overriddenMethod(cls, func);
        if (!base)
          continue;
        for (unsigned i = 0; i < func.getNumArguments(); ++i) {
          VarOp mine = parameter(func, i), theirs = parameter(base, i);
          if (mine && theirs && isa<AnyType>(mine.getRef().getType().getPointee())) {
            addTo(slots[mine], slots[theirs]);
            addTo(slots[theirs], slots[mine]);
          }
          if (!func.getBody().empty() && !base.getBody().empty()) {
            Value a = func.getBody().front().getArgument(i);
            Value b = base.getBody().front().getArgument(i);
            if (isa<AnyType>(a.getType())) {
              addTo(values[a], values[b]);
              addTo(values[b], values[a]);
            }
          }
        }
        if (!func.getResultTypes().empty() && isa<AnyType>(func.getResultTypes().front())) {
          addTo(results[func], results[base]);
          addTo(results[base], results[func]);
        }
      }
  }

  //===--------------------------------------------------------------------===//
  // Choosing types
  //===--------------------------------------------------------------------===//

  void error(Operation *op, const std::string &message) {
    unsigned line = 0, column = 0;
    if (op)
      lineAndColumn(op->getLoc(), line, column);
    diagnostics.error(message, line, column);
    errors = true;
  }

  // The nearest class every class in `types` derives from, or null.
  Type commonBase(ArrayRef<Type> types) {
    for (ClassOp candidate = classNamed(module, types.front()); candidate;
         candidate = candidate.getBaseClass()) {
      bool all = true;
      for (Type type : types) {
        ClassOp cls = classNamed(module, type);
        all = all && cls && cls.isSubclassOf(candidate);
      }
      if (all)
        return candidate.getInstanceType();
    }
    return nullptr;
  }

  // The type for a set: its one type, a common base class, or a union. A class
  // already holds null; with other types null becomes an alternative of the
  // union, and a slot that only ever holds null is union<[null]>. Null when
  // nothing is ever stored, with `problem` saying why.
  Type typeFor(const TypeSet &set, std::string &problem) {
    if (set.empty()) {
      problem = "is never given a value";
      return nullptr;
    }
    // Classes with a common base class are that base class: a Dog or a Cat
    // or a number is an Animal or a number.
    SmallVector<Type, 4> types(set.types.begin(), set.types.end());
    for (bool merged = true; merged;) {
      merged = false;
      for (size_t i = 0; i < types.size() && !merged; ++i)
        for (size_t j = i + 1; j < types.size() && !merged; ++j)
          if (isa<ClassType>(types[i]) && isa<ClassType>(types[j]))
            if (Type base = commonBase({types[i], types[j]})) {
              types[i] = base;
              types.erase(types.begin() + j);
              merged = true;
            }
    }
    bool allClasses = llvm::all_of(types, [](Type t) { return isa<ClassType>(t); });
    if (types.size() == 1 && (!set.null || allClasses))
      return types.front();
    SmallVector<Type, 4> alternatives(types.begin(), types.end());
    if (set.null)
      alternatives.push_back(NullType::get(context));
    return UnionType::get(context, alternatives);
  }

  static std::string describe(Type type) {
    if (isa<NullType>(type))
      return "null";
    if (auto cls = dyn_cast<ClassType>(type))
      return cls.getClassName().str();
    if (auto unionType = dyn_cast<UnionType>(type)) {
      std::string out;
      for (Type alternative : unionType.getAlternatives())
        out += (out.empty() ? "" : " or ") + describe(alternative);
      return out;
    }
    if (isa<IntType>(type))
      return "int";
    return isa<BoolType>(type) ? "bool" : "string";
  }

  std::string slotName(Operation *slot) {
    if (auto var = dyn_cast<VarOp>(slot)) {
      auto func = var->getParentOfType<FuncOp>();
      std::string where = func && !func.getEntry() ? " of '" + sourceNameOf(func) + "'" : "";
      return (var.getIsParam() ? "parameter '" : "variable '") + var.getName().str() + "'" +
             where;
    }
    std::string owner;
    if (auto cls = dyn_cast<ClassOp>(slot->getParentOp()))
      owner = cls.getSymName().str() + ".";
    std::string name = cast<SymbolOpInterface>(slot).getName().str();
    return (isa<FieldOp>(slot) ? "field '" : "global '") + owner + name + "'";
  }

  Type chooseSlot(Operation *slot, const TypeSet &set, const std::string &name) {
    std::string problem;
    Type type = typeFor(set, problem);
    if (!type) {
      error(slot, "cannot infer a type for " + name + ", declared dynamic: it " + problem);
      return nullptr;
    }
    diagnostics.warning(name + " is declared dynamic and translated as " + describe(type) +
                        (inferredFromUses.count(slot)
                             ? ", inferred from how it is used, since nothing is stored in it"
                         : isa<FuncOp>(slot) ? ", inferred from the values it returns"
                                             : ", inferred from the values stored in it"));
    return type;
  }

  LogicalResult chooseTypes() {
    module.walk([&](Operation *op) {
      if (isa<VarOp, FieldOp, GlobalOp>(op) && isa<AnyType>(declaredType(op)))
        if (Type type = chooseSlot(op, slots[op], slotName(op)))
          slotTypes[op] = type;
      if (auto func = dyn_cast<FuncOp>(op))
        if (!func.getResultTypes().empty() && isa<AnyType>(func.getResultTypes().front()))
          if (Type type = chooseSlot(func, results[func],
                                     "the result of '" + sourceNameOf(func) + "'"))
            resultTypes[func] = type;
      // Other dynamic values only need a type if something uses them.
      for (Value result : op->getResults()) {
        if (!isa<AnyType>(result.getType()) || isa<LoadOp>(op))
          continue;
        // A value that is always null, such as a null literal, takes the type
        // of wherever it is used.
        const TypeSet &set = values[result];
        if (set.types.empty() && set.null && !isa<LoadOp, CallOp, MethodCallOp>(op)) {
          valueTypes[result] = NullType::get(context);
          continue;
        }
        std::string problem;
        if (Type type = typeFor(set, problem))
          valueTypes[result] = type;
        else if (!result.use_empty())
          error(op, "cannot infer the type of this dynamic value: it " + problem);
      }
    });
    widenClassUnions();
    return success(!errors);
  }

  // Unions of classes whose classes another such union also holds become
  // that union: an expression tree's fields, parameters and results then
  // share one type, as a hand-written base class would give them, instead of
  // each holding the exact classes that flow into it and converting between
  // them. Other unions keep their types: a wider one could hold a value that
  // an operation on them does not support.
  void widenClassUnions() {
    auto objectsOf = [](UnionType unionType) {
      SmallVector<Type> objects;
      for (Type alternative : unionType.getAlternatives())
        if (!isa<NullType>(alternative))
          objects.push_back(alternative);
      return objects;
    };
    auto classOnly = [&](Type type) -> UnionType {
      auto unionType = dyn_cast_or_null<UnionType>(type);
      if (!unionType)
        return nullptr;
      for (Type alternative : objectsOf(unionType))
        if (!isa<ClassType>(alternative))
          return nullptr;
      return unionType;
    };
    SmallVector<UnionType> unions;
    auto collect = [&](Type type) {
      if (UnionType unionType = classOnly(type))
        unions.push_back(unionType);
    };
    for (auto &entry : slotTypes)
      collect(entry.second);
    for (auto &entry : resultTypes)
      collect(entry.second);
    for (auto &entry : valueTypes)
      collect(entry.second);
    auto widen = [&](Type type) -> Type {
      UnionType unionType = classOnly(type);
      if (!unionType)
        return type;
      SmallVector<Type> held = objectsOf(unionType), best = held;
      for (UnionType other : unions) {
        SmallVector<Type> objects = objectsOf(other);
        if (objects.size() > best.size() &&
            llvm::all_of(held, [&](Type t) { return llvm::is_contained(objects, t); }))
          best = objects;
      }
      if (best.size() == held.size())
        return type;
      if (unionType.contains(NullType::get(context)))
        best.push_back(NullType::get(context));
      return UnionType::get(context, best);
    };
    for (auto &entry : slotTypes)
      entry.second = widen(entry.second);
    for (auto &entry : resultTypes)
      entry.second = widen(entry.second);
    for (auto &entry : valueTypes)
      entry.second = widen(entry.second);
  }

  //===--------------------------------------------------------------------===//
  // Rewriting
  //===--------------------------------------------------------------------===//

  // Gives slots, references and the values that only move data their types.
  void retype() {
    for (auto &[slot, type] : slotTypes) {
      if (auto var = dyn_cast<VarOp>(slot))
        var.getRef().setType(RefType::get(context, type));
      else if (auto field = dyn_cast<FieldOp>(slot))
        field.setType(type);
      else
        cast<GlobalOp>(slot).setType(type);
    }
    module.walk([&](FuncOp func) {
      SmallVector<Type> inputs(func.getArgumentTypes());
      for (unsigned i = 0; i < inputs.size(); ++i) {
        if (!isa<AnyType>(inputs[i]))
          continue;
        VarOp param = parameter(func, i);
        if (param)
          inputs[i] = param.getRef().getType().getPointee();
        if (!func.getBody().empty())
          func.getBody().front().getArgument(i).setType(inputs[i]);
      }
      SmallVector<Type> outputs(func.getResultTypes());
      if (!outputs.empty() && resultTypes.count(func))
        outputs[0] = resultTypes[func];
      func.setFunctionTypeAttr(TypeAttr::get(FunctionType::get(context, inputs, outputs)));
    });
    module.walk([&](Operation *op) {
      llvm::TypeSwitch<Operation *>(op)
          .Case<GlobalRefOp, FieldRefOp>([&](Operation *ref) {
            if (Operation *slot = slotOf(ref->getResult(0)))
              ref->getResult(0).setType(RefType::get(context, declaredType(slot)));
          })
          .Case<LoadOp>([&](LoadOp load) {
            if (!load.getRef().getDefiningOp<DynFieldRefOp>())
              load.getResult().setType(load.getRef().getType().getPointee());
          })
          .Case<StoreOp, CompoundAssignOp, IncDecOp>([&](Operation *assign) {
            assign->getResult(0).setType(
                cast<RefType>(assign->getOperand(0).getType()).getPointee());
          })
          .Case<CallOp, SuperCallOp, MethodCallOp>([&](Operation *call) {
            if (call->getNumResults() == 0 || !isa<AnyType>(call->getResult(0).getType()))
              return;
            FuncOp callee;
            if (auto c = dyn_cast<CallOp>(call))
              callee = lookupFunc(module, c.getCallee());
            else if (auto c = dyn_cast<SuperCallOp>(call))
              callee = lookupFunc(module, c.getMethod());
            else if (auto c = dyn_cast<MethodCallOp>(call))
              callee = lookupFunc(classNamed(module, c.getReceiver().getType()), c.getMethodAttr());
            if (callee)
              call->getResult(0).setType(callee.getResultTypes().front());
          })
          .Case<TernaryOp>([&](TernaryOp ternary) {
            if (Type type = valueTypes.lookup(ternary.getResult()))
              ternary.getResult().setType(type);
          });
    });
  }

  // Whether `value` can be computed again cheaply and without effects, so it
  // can be used more than once.
  static bool recomputable(Value value) {
    Operation *def = value.getDefiningOp();
    if (!def)
      return false;
    if (isa<ThisOp, IntLitOp, BoolLitOp, StrLitOp, NullLitOp, GlobalRefOp>(def))
      return true;
    if (auto load = dyn_cast<LoadOp>(def))
      return load.getRef().getDefiningOp<VarOp>() || recomputable(load.getRef());
    if (auto field = dyn_cast<FieldRefOp>(def))
      return recomputable(field.getObject());
    // The alternative a union holds, taken again inside a nested branch.
    if (auto get = dyn_cast<UnionGetOp>(def))
      return recomputable(get.getValue());
    return false;
  }

  Value recompute(Value value) {
    Operation *def = value.getDefiningOp();
    if (auto load = dyn_cast<LoadOp>(def)) {
      Value ref = load.getRef().getDefiningOp<VarOp>() ? load.getRef() : recompute(load.getRef());
      return LoadOp::create(builder, load.getLoc(), load.getType(), ref);
    }
    // Operands first, so the copy comes after what it uses.
    IRMapping mapping;
    for (Value operand : def->getOperands())
      mapping.map(operand, recompute(operand));
    return builder.clone(*def, mapping)->getResult(0);
  }

  // A block whose ops the emitters print as statements.
  static bool isStatementBlock(Block *block) {
    // A block of an op still being built is an expression's arm.
    Operation *parent = block->getParentOp();
    if (!parent)
      return false;
    if (isa<FuncOp, IfOp>(parent))
      return true;
    Region *region = block->getParent();
    if (auto loop = dyn_cast<WhileOp>(parent))
      return region == &loop.getBodyRegion();
    if (auto loop = dyn_cast<DoWhileOp>(parent))
      return region == &loop.getBodyRegion();
    if (auto loop = dyn_cast<ForLoopOp>(parent))
      return region == &loop.getBodyRegion();
    return false;
  }

  // Returns something that produces `value` again at the builder's position,
  // as often as needed: the value itself the first time, then copies of it,
  // or loads of a temporary variable it is stored in. Null after an error.
  std::function<Value()> reusable(Value value, Operation *at) {
    if (recomputable(value)) {
      auto first = std::make_shared<bool>(true);
      return [this, value, first]() {
        if (*first) {
          *first = false;
          return value;
        }
        return recompute(value);
      };
    }
    Operation *def = value.getDefiningOp();
    if (!def || !isStatementBlock(def->getBlock())) {
      error(at, "this dynamic value may have several types and cannot be used more than once "
                "here; assign it to a variable first");
      return nullptr;
    }
    OpBuilder::InsertionGuard guard(builder);
    builder.setInsertionPointAfter(def);
    auto temp = VarOp::create(builder, def->getLoc(), RefType::get(context, value.getType()),
                              "temp", value, /*is_const=*/true, /*is_param=*/false);
    Value ref = temp.getRef();
    return [this, ref]() {
      return LoadOp::create(builder, ref.getLoc(), cast<RefType>(ref.getType()).getPointee(), ref);
    };
  }

  Type boolType() { return BoolType::get(context); }
  Type stringType() { return StringType::get(context); }

  Value toText(Location location, Value value) {
    if (isa<StringType>(value.getType()))
      return value;
    auto op = ToStringOp::create(builder, location, stringType(), value, StringAttr());
    if (isa<BoolType>(value.getType()))
      op.setBoolStyle(boolStyle);
    return op;
  }

  // A null whose type is decided by its use. Those that end up unused are
  // removed at the end.
  Value nullValue(Location location) {
    return NullLitOp::create(builder, location, NullType::get(context));
  }

  void removePlaceholderNulls() {
    SmallVector<NullLitOp> nulls;
    module.walk([&](NullLitOp op) {
      if (isa<NullType>(op.getType()))
        nulls.push_back(op);
    });
    for (NullLitOp op : nulls) {
      if (op->use_empty())
        op.erase();
      else if (!errors)
        error(op, "a dynamic value that is always null is used where no type can hold null");
    }
  }

  Value boolLiteral(Location location, bool value) {
    return BoolLitOp::create(builder, location, boolType(), builder.getBoolAttr(value));
  }

  // `value` as type `to`, or null if that is impossible.
  Value convert(Location location, Value value, Type to) {
    Type from = value.getType();
    if (from == to)
      return value;
    // A null literal is null of any type that can hold null.
    if (auto none = value.getDefiningOp<NullLitOp>(); none && value.hasOneUse()) {
      auto target = dyn_cast<UnionType>(to);
      if (isa<ClassType>(to) || (target && target.contains(NullType::get(context)))) {
        value.setType(to);
        return value;
      }
    }
    // A union-valued ternary used only here: each arm converts its own value,
    // rather than building one union and converting it again.
    if (auto ternary = value.getDefiningOp<TernaryOp>();
        ternary && isa<UnionType>(from) && isa<UnionType>(to) && value.hasOneUse()) {
      for (Region *region : {&ternary.getThenRegion(), &ternary.getElseRegion()}) {
        auto result = cast<RegionResultOp>(region->front().back());
        OpBuilder::InsertionGuard guard(builder);
        builder.setInsertionPoint(result);
        Value arm = result.getValue();
        // A union arm built for the ternary is unwrapped first.
        if (auto wrap = arm.getDefiningOp<UnionWrapOp>(); wrap && arm.hasOneUse()) {
          Value inner = wrap.getValue();
          result->setOperand(0, inner);
          wrap.erase();
          arm = inner;
        }
        Value converted = convert(location, arm, to);
        if (!converted)
          return nullptr;
        result->setOperand(0, converted);
      }
      value.setType(to);
      return value;
    }
    if (isa<NullType>(from)) {
      auto target = dyn_cast<UnionType>(to);
      if (!isa<ClassType>(to) && !(target && target.contains(from)))
        return nullptr;
      value.setType(to);
      return value;
    }
    ClassOp fromClass = classNamed(module, from), toClass = classNamed(module, to);
    if (fromClass && toClass) {
      if (fromClass.isSubclassOf(toClass))
        return UpcastOp::create(builder, location, to, value);
      if (toClass.isSubclassOf(fromClass))
        return DowncastOp::create(builder, location, to, value);
      return nullptr;
    }
    if (auto target = dyn_cast<UnionType>(to)) {
      if (target.contains(from))
        return UnionWrapOp::create(builder, location, to, value);
      if (fromClass)
        for (Type alternative : target.getAlternatives())
          if (ClassOp cls = classNamed(module, alternative); cls && fromClass.isSubclassOf(cls))
            return UnionWrapOp::create(builder, location, to,
                                       UpcastOp::create(builder, location, alternative, value));
      if (auto source = dyn_cast<UnionType>(from)) {
        SmallVector<Type> withNull(source.getAlternatives());
        withNull.push_back(NullType::get(context));
        if (!source.contains(NullType::get(context)) && UnionType::get(context, withNull) == target)
          return UnionWidenOp::create(builder, location, to, value);
      }
      if (auto source = dyn_cast<UnionType>(from))
        return branch(location, value, to, value.getDefiningOp() ? value.getDefiningOp() : nullptr,
                      [&](Type, Value alternative) { return convert(location, alternative, to); });
      return nullptr;
    }
    if (auto source = dyn_cast<UnionType>(from)) {
      if (source.contains(to)) {
        warnUnchecked(location);
        return UnionGetOp::create(builder, location, to, value);
      }
      // A union of classes, all derived from `to`, as `to`.
      SmallVector<Type> alternatives = possibleFor(value);
      bool allDerive = llvm::all_of(alternatives, [&](Type alternative) {
        ClassOp cls = classNamed(module, alternative);
        return cls && toClass && cls.isSubclassOf(toClass);
      });
      if (!allDerive)
        return nullptr;
      if (alternatives.size() == 1)
        return convert(location, UnionGetOp::create(builder, location, alternatives[0], value), to);
      return branch(location, value, to, value.getDefiningOp(),
                    [&](Type, Value held) { return convert(location, held, to); });
    }
    return nullptr;
  }

  void warnUnchecked(Location location) {
    if (warnedUnchecked)
      return;
    warnedUnchecked = true;
    unsigned line, column;
    lineAndColumn(location, line, column);
    diagnostics.warning("a dynamic value is used as one of the types it may hold; if it holds "
                        "another, the translation does not detect it",
                        line, column);
  }

  // A ternary chain over the alternatives of the union `value`, with `arm`
  // computing each case from the value as that alternative. Null after an
  // error.
  Value branch(Location location, Value value, Type resultType, Operation *at,
               const std::function<Value(Type, Value)> &arm) {
    // Tests that guard this read may have ruled some alternatives out.
    SmallVector<Type> alternatives(cast<UnionType>(value.getType()).getAlternatives());
    auto narrowedTo = possible.find(value);
    if (narrowedTo != possible.end())
      alternatives = narrowedTo->second;
    auto again = reusable(value, at ? at : value.getDefiningOp() ? value.getDefiningOp()
                                                                   : module.getOperation());
    if (!again)
      return nullptr;
    std::function<Value(size_t)> build = [&](size_t index) -> Value {
      Type alternative = alternatives[index];
      auto armValue = [&]() -> Value {
        // The null alternative holds nothing to get; the arm sees a null.
        Value held = isa<NullType>(alternative)
                         ? Value(nullValue(location))
                         : Value(UnionGetOp::create(builder, location, alternative, again()));
        Value result = arm(alternative, held);
        return result ? convert(location, result, resultType) : nullptr;
      };
      if (index + 1 == alternatives.size())
        return armValue();
      Value test = UnionIsOp::create(builder, location, boolType(), again(),
                                     TypeAttr::get(alternative));
      OperationState state(location, TernaryOp::getOperationName());
      state.addOperands(test);
      Region *thenRegion = state.addRegion();
      Region *elseRegion = state.addRegion();
      state.addTypes(resultType);
      for (auto [region, isThen] : {std::pair{thenRegion, true}, {elseRegion, false}}) {
        region->push_back(new Block());
        OpBuilder::InsertionGuard guard(builder);
        builder.setInsertionPointToEnd(&region->front());
        Value result = isThen ? armValue() : build(index + 1);
        if (!result)
          return nullptr;
        RegionResultOp::create(builder, location, result);
      }
      if (Value simpler = simplifyCondition(location, test, *thenRegion, *elseRegion))
        return simpler;
      // `test ? null : null` is null.
      if (onlyNull(*thenRegion) && onlyNull(*elseRegion)) {
        test.getDefiningOp()->erase();
        return NullLitOp::create(builder, location, resultType);
      }
      return builder.create(state)->getResult(0);
    };
    return build(0);
  }

  // The literal a region computes, if it computes nothing else that matters:
  // other ops in it must be unused and without effects. An arm's union_get
  // cannot fail, since the branch has tested the alternative.
  static std::optional<bool> literalOf(Region &region) {
    Block &block = region.front();
    auto result = dyn_cast<RegionResultOp>(block.back());
    auto literal = result ? result.getValue().getDefiningOp<BoolLitOp>() : nullptr;
    if (!literal)
      return std::nullopt;
    // Backwards, so an op is dead once every user of it is.
    llvm::SmallPtrSet<Operation *, 8> dead;
    for (Operation &op : llvm::reverse(block)) {
      if (&op == result || &op == literal)
        continue;
      bool unused = llvm::all_of(op.getUsers(), [&](Operation *user) { return dead.contains(user); });
      if (!unused || !(isDiscardable(&op) || isa<UnionGetOp>(op)))
        return std::nullopt;
      dead.insert(&op);
    }
    return literal.getValue();
  }

  // True if a region computes null and nothing else that matters.
  static bool onlyNull(Region &region) {
    Block &block = region.front();
    auto result = dyn_cast<RegionResultOp>(block.back());
    if (!result || !result.getValue().getDefiningOp<NullLitOp>())
      return false;
    llvm::SmallPtrSet<Operation *, 8> dead;
    for (Operation &op : llvm::reverse(block)) {
      if (&op == result || &op == result.getValue().getDefiningOp())
        continue;
      bool unused = llvm::all_of(op.getUsers(), [&](Operation *user) { return dead.contains(user); });
      if (!unused || !(isDiscardable(&op) || isa<UnionGetOp>(op)))
        return false;
      dead.insert(&op);
    }
    return true;
  }

  // `!test`, flipping a comparison rather than wrapping it.
  Value negate(Location location, Value test) {
    if (auto cmp = test.getDefiningOp<CmpOp>(); cmp && test.hasOneUse() &&
                                                (cmp.getPred() == "eq" || cmp.getPred() == "ne")) {
      Value flipped = CmpOp::create(builder, location, cmp.getPred() == "eq" ? "ne" : "eq",
                                    cmp.getLhs(), cmp.getRhs());
      test.replaceAllUsesWith(flipped);
      cmp.erase();
      return flipped;
    }
    return NotOp::create(builder, location, boolType(), test);
  }

  // A bool `test ? a : b` where an arm is a literal, written with && and ||:
  // `test ? true : false` is `test`, `test ? true : b` is `test || b`, and
  // `test ? false : b` is `!test && b`. Null if neither arm is a literal.
  Value simplifyCondition(Location location, Value test, Region &thenRegion,
                          Region &elseRegion) {
    if (!isa<BoolType>(test.getType()))
      return nullptr;
    std::optional<bool> thenLiteral = literalOf(thenRegion);
    std::optional<bool> elseLiteral = literalOf(elseRegion);
    if (thenLiteral && elseLiteral) {
      if (*thenLiteral == *elseLiteral)
        return boolLiteral(location, *thenLiteral);
      return *thenLiteral ? test : negate(location, test);
    }
    // The other arm becomes the rhs of && or ||, which also ends in
    // region_result.
    auto logical = [&](bool isOr, Value lhs, Region &rhs) -> Value {
      Operation *op = isOr ? LogicalOrOp::create(builder, location, boolType(), lhs).getOperation()
                           : LogicalAndOp::create(builder, location, boolType(), lhs).getOperation();
      op->getRegion(0).takeBody(rhs);
      return op->getResult(0);
    };
    if (thenLiteral)
      return *thenLiteral ? logical(true, test, elseRegion)
                          : logical(false, negate(location, test), elseRegion);
    if (elseLiteral)
      return *elseLiteral ? logical(true, negate(location, test), thenRegion)
                          : logical(false, test, thenRegion);
    return nullptr;
  }

  // Whether dyn_binary's `kind` is defined on values of types `a` and `b`.
  static bool supportsBinary(StringRef kind, Type a, Type b) {
    if (kind == "eq" || kind == "ne")
      return true;
    if (kind == "add" && (isa<StringType>(a) || isa<StringType>(b)))
      return true;
    // Null takes part in arithmetic as a number: 0 in TypeScript, null in C#.
    auto numeric = [](Type type) { return isa<IntType>(type) || isa<NullType>(type); };
    return numeric(a) && numeric(b);
  }

  // The alternatives of a union operand that the operator is defined on, with
  // `other` as the other operand's alternatives. When only some are, the
  // operator assumes the value holds one of them, as TypeScript and C# would
  // fail on the others, and warns. Returns the previous narrowing to restore.
  std::optional<SmallVector<Type>> assumeSupported(Location location, StringRef kind, Value value,
                                                   ArrayRef<Type> other, bool isLeft) {
    SmallVector<Type> alternatives = possibleFor(value), supported;
    for (Type alternative : alternatives)
      if (llvm::any_of(other, [&](Type held) {
            return isLeft ? supportsBinary(kind, alternative, held)
                          : supportsBinary(kind, held, alternative);
          }))
        supported.push_back(alternative);
    if (supported.empty() || supported.size() == alternatives.size())
      return std::nullopt;
    auto found = possible.find(value);
    std::optional<SmallVector<Type>> previous;
    if (found != possible.end())
      previous = found->second;
    else
      previous = SmallVector<Type>();
    warnUnchecked(location);
    possible[value] = supported;
    return previous;
  }

  void restorePossible(Value value, const std::optional<SmallVector<Type>> &previous) {
    if (!previous)
      return;
    if (previous->empty())
      possible.erase(value);
    else
      possible[value] = *previous;
  }

  SmallVector<Type> alternativesOf(Value value) {
    if (isa<UnionType>(value.getType()))
      return possibleFor(value);
    return {value.getType()};
  }

  // An operator on two values of known types, as dyn_binary defines it.
  Value typedBinary(Operation *op, StringRef kind, Value lhs, Value rhs) {
    Location location = op->getLoc();
    Type left = lhs.getType(), right = rhs.getType();
    if (isa<UnionType>(left) || isa<UnionType>(right)) {
      Type resultType = isArithmetic(kind) ? valueTypes.lookup(op->getResult(0)) : boolType();
      if (!resultType)
        return nullptr;
      // A union that may hold null holds it only as itself, never as a null
      // object, so comparing with null is its null test.
      bool isEquality = kind == "eq" || kind == "ne";
      Value unionSide = isa<UnionType>(left) ? lhs : rhs;
      Type otherType = isa<UnionType>(left) ? right : left;
      if (isEquality && isa<NullType>(otherType) &&
          cast<UnionType>(unionSide.getType()).contains(NullType::get(context))) {
        Value test = UnionIsOp::create(builder, location, boolType(), unionSide,
                                       TypeAttr::get(NullType::get(context)));
        return kind == "eq" ? test : Value(NotOp::create(builder, location, boolType(), test));
      }
      Value narrowed = isa<UnionType>(left) ? lhs : rhs;
      auto previous = assumeSupported(location, kind, narrowed,
                                      alternativesOf(isa<UnionType>(left) ? rhs : lhs),
                                      isa<UnionType>(left));
      auto restore = llvm::make_scope_exit([&] { restorePossible(narrowed, previous); });
      // Branch on the left first; each arm then branches on the right.
      if (isa<UnionType>(left)) {
        auto otherAgain = reusable(rhs, op);
        if (!otherAgain)
          return nullptr;
        return branch(location, lhs, resultType, op, [&](Type, Value held) {
          return typedBinary(op, kind, held, otherAgain());
        });
      }
      auto otherAgain = reusable(lhs, op);
      if (!otherAgain)
        return nullptr;
      return branch(location, rhs, resultType, op, [&](Type, Value held) {
        return typedBinary(op, kind, otherAgain(), held);
      });
    }
    if (kind == "add" && (isa<StringType>(left) || isa<StringType>(right))) {
      Value leftText = text(op, lhs), rightText = text(op, rhs);
      if (!leftText || !rightText)
        return nullptr;
      return StrConcatOp::create(builder, location, stringType(), leftText, rightText);
    }
    bool isEquality = kind == "eq" || kind == "ne";
    if (isEquality && isa<NullType>(left) && isa<NullType>(right))
      return boolLiteral(location, kind == "eq");
    // Arithmetic and ordering with null: as 0 in TypeScript; in C#, a null
    // result and false.
    if (!isEquality && (isa<NullType>(left) || isa<NullType>(right))) {
      if (!nullIsZero)
        return isArithmetic(kind) ? nullValue(location) : boolLiteral(location, false);
      // `null + x` is `x`.
      if (kind == "add" && isa<NullType>(left) && isa<IntType>(right))
        return rhs;
      if (kind == "add" && isa<NullType>(right) && isa<IntType>(left))
        return lhs;
      if (isa<NullType>(left))
        lhs = intLiteral(builder, location, 0);
      if (isa<NullType>(right))
        rhs = intLiteral(builder, location, 0);
      return typedBinary(op, kind, lhs, rhs);
    }
    bool ints = isa<IntType>(left) && isa<IntType>(right);
    if (isEquality) {
      bool negate = kind == "ne";
      if (isa<NullType>(left) && isa<ClassType>(right))
        lhs.setType(left = right);
      if (isa<NullType>(right) && isa<ClassType>(left))
        rhs.setType(right = left);
      if (left != right && isa<ClassType>(left) && isa<ClassType>(right))
        if (Type base = commonBase({left, right})) {
          lhs = convert(location, lhs, base);
          rhs = convert(location, rhs, base);
          left = right = base;
        }
      // Values of different types are never equal.
      if (left != right)
        return boolLiteral(location, negate);
      if (isa<StringType>(left)) {
        Value equal = StrEqOp::create(builder, location, boolType(), lhs, rhs);
        return negate ? Value(NotOp::create(builder, location, boolType(), equal)) : equal;
      }
      return CmpOp::create(builder, location, negate ? "ne" : "eq", lhs, rhs);
    }
    if (!ints) {
      error(op, "operator '" + kind.str() + "' on a dynamic value that may hold " +
                    describe(isa<IntType>(left) ? right : left) + " is not supported");
      return nullptr;
    }
    if (kind == "add") return AddOp::create(builder, location, lhs, rhs);
    if (kind == "sub") return SubOp::create(builder, location, lhs, rhs);
    if (kind == "mul") return MulOp::create(builder, location, lhs, rhs);
    if (kind == "div") return DivOp::create(builder, location, lhs, rhs);
    if (kind == "rem") return RemOp::create(builder, location, lhs, rhs);
    const char *pred = kind == "lt" ? "lt" : kind == "le" ? "le" : kind == "gt" ? "gt" : "ge";
    return CmpOp::create(builder, location, pred, lhs, rhs);
  }

  // Whether `value` holds a `tested`, as dyn_is defines it.
  Value typeTest(Operation *op, Value value, Type tested) {
    Location location = op->getLoc();
    Type type = value.getType();
    if (auto unionType = dyn_cast<UnionType>(type)) {
      // A test for exactly one alternative, which no other alternative passes,
      // is the union's own test.
      bool only = llvm::count_if(unionType.getAlternatives(),
                                 [&](Type alternative) { return passes(alternative, tested); }) == 1;
      // A union that may be null is tested for null first, as its test
      // is a method of it.
      bool mayBeNull = llvm::is_contained(possibleFor(value), Type(NullType::get(context)));
      if (only && unionType.contains(tested) && !mayBeNull)
        return UnionIsOp::create(builder, location, boolType(), value, TypeAttr::get(tested));
      return branch(location, value, boolType(), op,
                    [&](Type, Value held) { return typeTest(op, held, tested); });
    }
    if (isa<NullType>(type))
      return boolLiteral(location, false);
    ClassOp held = classNamed(module, type), wanted = classNamed(module, tested);
    if (held && wanted) {
      // An object of the class or one derived from it passes unless null.
      if (held.isSubclassOf(wanted)) {
        Value none = NullLitOp::create(builder, location, type);
        return CmpOp::create(builder, location, "ne", value, none);
      }
      if (wanted.isSubclassOf(held))
        return InstanceOfOp::create(builder, location, boolType(), value,
                                    wanted.getSymName());
      return boolLiteral(location, false);
    }
    return boolLiteral(location, type == tested);
  }

  Value truthiness(Operation *op, Value value) {
    if (isa<UnionType>(value.getType()))
      return branch(op->getLoc(), value, boolType(), op,
                    [&](Type, Value held) { return truthiness(op, held); });
    if (isa<NullType>(value.getType()))
      return boolLiteral(op->getLoc(), false);
    return buildTruthiness(builder, op->getLoc(), value);
  }

  Value text(Operation *op, Value value) {
    if (isa<UnionType>(value.getType()))
      return branch(op->getLoc(), value, stringType(), op,
                    [&](Type, Value held) { return text(op, held); });
    // Null prints as the source language prints it.
    if (isa<NullType>(value.getType()))
      return StrLitOp::create(builder, op->getLoc(), stringType(),
                              builder.getStringAttr(nullText));
    if (isa<ClassType>(value.getType())) {
      error(op, "a dynamic value that holds an object is converted to text; objects have no "
                "portable string form");
      return nullptr;
    }
    return toText(op->getLoc(), value);
  }

  // A union whose alternatives are all classes, or null after reporting why
  // `member` cannot be used on it.
  // The alternatives a union value can still hold where it is used.
  SmallVector<Type> possibleFor(Value value) {
    auto found = possible.find(value);
    if (found != possible.end())
      return found->second;
    auto alternatives = cast<UnionType>(value.getType()).getAlternatives();
    return SmallVector<Type>(alternatives.begin(), alternatives.end());
  }

  UnionType unionOfClasses(Operation *op, Value receiver, StringRef member) {
    auto unionType = cast<UnionType>(receiver.getType());
    SmallVector<Type> objects;
    bool others = false;
    for (Type alternative : possibleFor(receiver)) {
      // Using a member of null fails in every language, so the value is not
      // null here; nor is it a number or string, which have no members but a
      // string's length.
      if (isa<ClassType>(alternative))
        objects.push_back(alternative);
      else if (!isa<NullType>(alternative))
        others = true;
    }
    bool stringMember = member == "length" || member == "Length";
    if (objects.empty() || (others && stringMember)) {
      error(op, "'" + member.str() + "' is used on a dynamic value that may hold " +
                    describe(unionType) + "; it is only supported on objects");
      return nullptr;
    }
    if (others)
      warnUnchecked(op->getLoc());
    possible[receiver] = objects;
    return unionType;
  }

  // The method a class alternative of a union calls, or null after an error.
  FuncOp methodOf(Operation *op, Type alternative, StringRef name, unsigned arity) {
    ClassOp cls = classNamed(module, alternative);
    if (FuncOp method = findMethod(cls, name, arity))
      return method;
    error(op, "class '" + cls.getSymName().str() + "' has no method '" + name.str() +
                  "' that takes " + std::to_string(arity) + " arguments");
    return nullptr;
  }

  // `x.m(args)` where x may hold objects of unrelated classes: a ternary over
  // the classes with a value, an if chain without one.
  LogicalResult callOnUnion(DynCallOp o) {
    Location location = o.getLoc();
    StringRef name = o.getMethod();
    unsigned arity = o.getArgs().size();
    UnionType unionType = unionOfClasses(o, o.getReceiver(), name);
    if (!unionType)
      return failure();
    keepClassesWith(o, o.getReceiver(),
                    [&](ClassOp cls) { return bool(findMethod(cls, name, arity)); });
    std::vector<std::function<Value()>> args;
    for (Value arg : o.getArgs()) {
      auto again = reusable(arg, o);
      if (!again)
        return failure();
      args.push_back(again);
    }
    auto call = [&](Type alternative, Value held) -> Operation * {
      FuncOp method = methodOf(o, alternative, name, arity);
      if (!method)
        return nullptr;
      auto owner = cast<ClassOp>(method->getParentOp());
      SmallVector<Value> values;
      for (auto &again : args)
        values.push_back(again());
      return MethodCallOp::create(builder, location, method.getResultTypes(),
                                  convert(location, held, owner.getInstanceType()),
                                  method.getSymName(), values);
    };

    Type resultType = valueTypes.lookup(o.getResult());
    if (resultType && !o.getResult().use_empty())
      return replace(o, branch(location, o.getReceiver(), resultType, o,
                               [&](Type alternative, Value held) -> Value {
                                 Operation *made = call(alternative, held);
                                 return made && made->getNumResults() ? made->getResult(0)
                                                                      : nullptr;
                               }));

    // As a statement: if (x is A) x.m(); else if (x is B) x.m(); ...
    if (!o.getResult().use_empty()) {
      error(o, "the result of '" + name.str() + "', which returns nothing, is used");
      return failure();
    }
    auto again = reusable(o.getReceiver(), o);
    if (!again)
      return failure();
    SmallVector<Type> alternatives = possibleFor(o.getReceiver());
    std::function<bool(size_t)> chain = [&](size_t index) -> bool {
      Type alternative = alternatives[index];
      auto body = [&]() {
        Value held = UnionGetOp::create(builder, location, alternative, again());
        return call(alternative, held) != nullptr;
      };
      if (index + 1 == alternatives.size())
        return body();
      Value test = UnionIsOp::create(builder, location, boolType(), again(),
                                     TypeAttr::get(alternative));
      auto ifOp = IfOp::create(builder, location, test);
      ifOp.getThenRegion().push_back(new Block());
      ifOp.getElseRegion().push_back(new Block());
      OpBuilder::InsertionGuard guard(builder);
      builder.setInsertionPointToEnd(&ifOp.getThenRegion().front());
      if (!body())
        return false;
      builder.setInsertionPointToEnd(&ifOp.getElseRegion().front());
      return chain(index + 1);
    };
    if (!chain(0))
      return failure();
    o.erase();
    return success();
  }

  // The field `name` declared in `cls` or a base of it, and the class that
  // declares it.
  std::pair<FieldOp, ClassOp> fieldIn(ClassOp cls, StringAttr name) {
    for (ClassOp owner = cls; owner; owner = owner.getBaseClass())
      if (auto field = dyn_cast_or_null<FieldOp>(SymbolTable::lookupSymbolIn(owner, name)))
        return {field, owner};
    return {};
  }

  // Keeps the class alternatives of `receiver` that have the member: using
  // it on another class fails in the source, so the value is assumed to hold
  // one of them, with a warning. False if none has it.
  bool keepClassesWith(Operation *op, Value receiver, function_ref<bool(ClassOp)> has) {
    SmallVector<Type> alternatives = possibleFor(receiver), kept;
    for (Type alternative : alternatives)
      if (has(classNamed(module, alternative)))
        kept.push_back(alternative);
    if (kept.empty())
      return false;
    if (kept.size() < alternatives.size()) {
      warnUnchecked(op->getLoc());
      possible[receiver] = kept;
    }
    return true;
  }

  // Reads of `x.f` where x may hold objects of unrelated classes.
  LogicalResult fieldOfUnion(DynFieldRefOp o) {
    UnionType unionType = unionOfClasses(o, o.getObject(), o.getField());
    if (!unionType)
      return failure();
    keepClassesWith(o, o.getObject(),
                    [&](ClassOp cls) { return bool(fieldIn(cls, o.getFieldAttr()).first); });
    // Classes that share the class declaring the field: one field, which
    // can also be assigned.
    SmallVector<Type> held = possibleFor(o.getObject());
    ClassOp owner = fieldIn(classNamed(module, held.front()), o.getFieldAttr()).second;
    if (owner && llvm::all_of(held, [&](Type alternative) {
          return fieldIn(classNamed(module, alternative), o.getFieldAttr()).second == owner;
        })) {
      Value object = held.size() == 1
                         ? Value(UnionGetOp::create(builder, o.getLoc(), held.front(), o.getObject()))
                         : convert(o.getLoc(), o.getObject(), owner.getInstanceType());
      if (!object)
        return failure();
      object = convert(o.getLoc(), object, owner.getInstanceType());
      FieldOp field = fieldIn(owner, o.getFieldAttr()).first;
      auto ref = FieldRefOp::create(builder, o.getLoc(), RefType::get(context, field.getType()),
                                    object, o.getField());
      for (Operation *user : o->getUsers())
        if (isa<LoadOp, CompoundAssignOp, IncDecOp>(user))
          user->getResult(0).setType(field.getType());
      return replace(o, ref);
    }
    for (Operation *user : llvm::make_early_inc_range(o->getUsers())) {
      auto load = dyn_cast<LoadOp>(user);
      if (!load) {
        error(user, "'" + o.getField().str() + "' is assigned on a dynamic value that may "
                    "hold objects of several classes; only reading it is supported");
        return failure();
      }
      // The field's type in each class the value may hold.
      TypeSet set;
      for (Type alternative : possibleFor(o.getObject()))
        for (ClassOp owner = classNamed(module, alternative); owner;
             owner = owner.getBaseClass())
          if (auto field = dyn_cast_or_null<FieldOp>(
                  SymbolTable::lookupSymbolIn(owner, o.getFieldAttr()))) {
            set.insert(field.getType());
            break;
          }
      std::string problem;
      Type resultType = typeFor(set, problem);
      if (!resultType) {
        error(load, "the fields '" + o.getField().str() + "' of the classes this value may hold "
                    "have no common type");
        return failure();
      }
      builder.setInsertionPoint(load);
      Value value = branch(load.getLoc(), o.getObject(), resultType, load,
                           [&](Type alternative, Value held) -> Value {
                             ClassOp cls = classNamed(module, alternative);
                             for (ClassOp owner = cls; owner; owner = owner.getBaseClass())
                               if (auto field = dyn_cast_or_null<FieldOp>(
                                       SymbolTable::lookupSymbolIn(owner, o.getFieldAttr()))) {
                                 Value object =
                                     convert(load.getLoc(), held, owner.getInstanceType());
                                 Value ref = FieldRefOp::create(
                                     builder, load.getLoc(),
                                     RefType::get(context, field.getType()), object, o.getField());
                                 return LoadOp::create(builder, load.getLoc(), field.getType(), ref);
                               }
                             error(load, "class '" + cls.getSymName().str() + "' has no field '" +
                                             o.getField().str() + "'");
                             return nullptr;
                           });
      if (failed(replace(load, value)))
        return failure();
    }
    o.erase();
    return success();
  }

  // The class of a receiver, or null after reporting why there is none.
  ClassOp receiverClass(Operation *op, Value receiver, StringRef member) {
    if (ClassOp cls = classNamed(module, receiver.getType()))
      return cls;
    error(op, "'" + member.str() + "' is used on a dynamic value that may hold " +
                  describe(receiver.getType()) + "; only one class, or classes with a common "
                  "base class, are supported");
    return nullptr;
  }

  LogicalResult replace(Operation *op, Value replacement) {
    if (!replacement)
      return failure();
    op->getResult(0).replaceAllUsesWith(replacement);
    op->erase();
    return success();
  }

  LogicalResult replaceOne(Operation *op) {
    builder.setInsertionPoint(op);
    Location location = op->getLoc();
    return llvm::TypeSwitch<Operation *, LogicalResult>(op)
        .Case<ToDynamicOp>([&](ToDynamicOp o) { return replace(o, o.getValue()); })
        .Case<NullLitOp>([&](NullLitOp o) {
          if (isa<AnyType>(o.getType()))
            o.getResult().setType(NullType::get(context));
          return success();
        })
        .Case<FromDynamicOp>([&](FromDynamicOp o) {
          Value value = convert(location, o.getValue(), o.getType());
          if (!value) {
            error(o, "a dynamic value that holds " + describe(o.getValue().getType()) +
                         " is used as " + describe(o.getType()));
            return failure();
          }
          return replace(o, value);
        })
        .Case<DynBinaryOp>([&](DynBinaryOp o) {
          return replace(o, typedBinary(o, o.getKind(), o.getLhs(), o.getRhs()));
        })
        .Case<DynNegOp>([&](DynNegOp o) {
          if (isa<NullType>(o.getValue().getType()))
            return replace(o, nullIsZero ? intLiteral(builder, location, 0) : nullValue(location));
          // A union with an int: negating assumes it holds the int.
          if (auto unionType = dyn_cast<UnionType>(o.getValue().getType());
              unionType && llvm::is_contained(possibleFor(o.getValue()), IntType::get(context, 32))) {
            warnUnchecked(location);
            Value held = UnionGetOp::create(builder, location, IntType::get(context, 32), o.getValue());
            return replace(o, NegOp::create(builder, location, held));
          }
          if (!isa<IntType>(o.getValue().getType())) {
            error(o, "'-' on a dynamic value that may hold " +
                         describe(o.getValue().getType()) + " is not supported");
            return failure();
          }
          return replace(o, NegOp::create(builder, location, o.getValue()));
        })
        .Case<DynTruthyOp>([&](DynTruthyOp o) { return replace(o, truthiness(o, o.getValue())); })
        .Case<DynIsOp>([&](DynIsOp o) { return replace(o, typeTest(o, o.getValue(), o.getTested())); })
        .Case<ToStringOp>([&](ToStringOp o) -> LogicalResult {
          Type type = o.getValue().getType();
          if (isa<BoolType>(type))
            return success();
          if (isConcreteType(type) && !isa<ClassType>(type)) {
            o.removeBoolStyleAttr();
            if (isa<StringType>(type))
              return replace(o, o.getValue());
            return success();
          }
          return replace(o, text(o, o.getValue()));
        })
        .Case<DynFieldRefOp>([&](DynFieldRefOp o) -> LogicalResult {
          Value object = o.getObject();
          if (isa<StringType>(object.getType()) && isStringLength(o)) {
            for (Operation *user : llvm::make_early_inc_range(o->getUsers())) {
              if (!isa<LoadOp>(user)) {
                error(user, "the length of a string cannot be assigned");
                return failure();
              }
              builder.setInsertionPoint(user);
              (void)replace(user, StrLenOp::create(builder, user->getLoc(), IntType::get(context, 32),
                                             object));
            }
            o.erase();
            return success();
          }
          if (isa<UnionType>(object.getType()))
            return fieldOfUnion(o);
          ClassOp cls = receiverClass(o, object, o.getField());
          if (!cls)
            return failure();
          for (ClassOp owner = cls; owner; owner = owner.getBaseClass())
            if (auto field = dyn_cast_or_null<FieldOp>(
                    SymbolTable::lookupSymbolIn(owner, o.getFieldAttr()))) {
              Value receiver = convert(location, object, owner.getInstanceType());
              auto ref = FieldRefOp::create(builder, location, RefType::get(context, field.getType()),
                                            receiver, o.getField());
              for (Operation *user : o->getUsers())
                if (isa<LoadOp, CompoundAssignOp, IncDecOp>(user))
                  user->getResult(0).setType(field.getType());
              return replace(o, ref);
            }
          error(o, "class '" + cls.getSymName().str() + "' has no field '" + o.getField().str() +
                       "'");
          return failure();
        })
        .Case<DynCallOp>([&](DynCallOp o) -> LogicalResult {
          if (isa<UnionType>(o.getReceiver().getType()))
            return callOnUnion(o);
          ClassOp cls = receiverClass(o, o.getReceiver(), o.getMethod());
          if (!cls)
            return failure();
          FuncOp method = findMethod(cls, o.getMethod(), o.getArgs().size());
          if (!method) {
            error(o, "class '" + cls.getSymName().str() + "' has no method '" +
                         o.getMethod().str() + "' that takes " +
                         std::to_string(o.getArgs().size()) + " arguments");
            return failure();
          }
          auto owner = cast<ClassOp>(method->getParentOp());
          Value receiver = convert(location, o.getReceiver(), owner.getInstanceType());
          auto call = MethodCallOp::create(builder, location, method.getResultTypes(), receiver,
                                           method.getSymName(), o.getArgs());
          if (method.getResultTypes().empty()) {
            if (!o.getResult().use_empty()) {
              error(o, "the result of '" + o.getMethod().str() + "', which returns nothing, "
                       "is used");
              return failure();
            }
            o.erase();
            return success();
          }
          return replace(o, call->getResult(0));
        })
        .Case<CompoundAssignOp>([&](CompoundAssignOp o) -> LogicalResult {
          Type target = o.getRef().getType().getPointee();
          Type value = o.getValue().getType();
          o.getResult().setType(target);
          if (o.getKind() == "add" && isa<StringType>(target) && !isa<UnionType>(value)) {
            o.setKind("concat");
            if (Value converted = text(o, o.getValue())) {
              o.getValueMutable().assign(converted);
              return success();
            }
            return failure();
          }
          if (isa<IntType>(target) && isa<IntType>(value))
            return success();
          if (isa<UnionType>(target) && o.getKind() != "concat") {
            // x op= y becomes x = x op y, which branches on what x holds.
            Value current = LoadOp::create(builder, location, target, o.getRef());
            // Inside a branch that tested x, the read sees what the test proved.
            Narrowing narrowing = narrowingAt(o, o.getRef());
            if (narrowing.holds && cast<UnionType>(target).contains(narrowing.holds))
              current = UnionGetOp::create(builder, location, narrowing.holds, current);
            Value result = typedBinary(o, o.getKind(), current, o.getValue());
            if (!result)
              return failure();
            Value stored = convert(location, result, target);
            if (!stored) {
              error(o, "the result of '" + o.getKind().str() + "=' does not fit the variable");
              return failure();
            }
            return replace(o, StoreOp::create(builder, location, target, o.getRef(), stored));
          }
          error(o, "'" + o.getKind().str() + "=' on a dynamic variable that holds " +
                       describe(target) + ", with a value that may hold " + describe(value) +
                       ", is not supported; write it as x = x + y");
          return failure();
        })
        .Case<IncDecOp>([&](IncDecOp o) -> LogicalResult {
          o.getResult().setType(o.getRef().getType().getPointee());
          if (!isa<IntType>(o.getRef().getType().getPointee())) {
            error(o, "'++' or '--' on a dynamic variable that may hold " +
                         describe(o.getRef().getType().getPointee()) + " is not supported");
            return failure();
          }
          return success();
        })
        .Default([](Operation *) { return success(); });
  }

  // The ops that read, write or convert dynamic values, in program order, found
  // before retyping hides which they were.
  void collectDynamicOps() {
    module.walk<WalkOrder::PreOrder>([&](Operation *op) {
      bool dynamic =
          isa<ToDynamicOp, FromDynamicOp, DynBinaryOp, DynNegOp, DynTruthyOp, DynIsOp,
              DynFieldRefOp, DynCallOp>(op) ||
          (isa<NullLitOp>(op) && isa<AnyType>(op->getResult(0).getType())) ||
          (isa<ToStringOp>(op) && isa<AnyType>(op->getOperand(0).getType())) ||
          (isa<CompoundAssignOp, IncDecOp>(op) &&
           isa<AnyType>(cast<RefType>(op->getOperand(0).getType()).getPointee()));
      if (dynamic)
        dynamicOps.push_back(op);
    });
  }

  // Replaces the dynamic ops in program order, so operands are always replaced
  // before their users.
  LogicalResult replaceDynamicOps() {
    for (Operation *op : dynamicOps)
      if (failed(replaceOne(op))) {
        errors = true;
        return failure();
      }
    return success();
  }

  // The type an op expects of each operand that carries a value.
  Type expectedType(Operation *op, unsigned index) {
    auto inputOf = [&](FuncOp callee, unsigned argIndex) -> Type {
      return callee && argIndex < callee.getNumArguments() ? callee.getArgumentTypes()[argIndex]
                                                           : Type();
    };
    return llvm::TypeSwitch<Operation *, Type>(op)
        .Case<StoreOp>([&](StoreOp o) -> Type {
          return index == 1 ? o.getRef().getType().getPointee() : Type();
        })
        .Case<CompoundAssignOp>([&](CompoundAssignOp o) -> Type {
          return index == 1 && o.getKind() != "concat" ? o.getRef().getType().getPointee()
                                                       : Type();
        })
        .Case<VarOp>([&](VarOp o) -> Type {
          return o.getIsParam() ? Type() : o.getRef().getType().getPointee();
        })
        .Case<ReturnOp>([&](ReturnOp o) -> Type {
          auto func = o->getParentOfType<FuncOp>();
          return func.getResultTypes().empty() ? Type() : func.getResultTypes().front();
        })
        .Case<CallOp>([&](CallOp o) { return inputOf(lookupFunc(module, o.getCallee()), index); })
        .Case<SuperCallOp>([&](SuperCallOp o) {
          return inputOf(lookupFunc(module, o.getMethod()), index);
        })
        .Case<NewOp>([&](NewOp o) -> Type {
          if (!o.getCtor())
            return Type();
          return inputOf(lookupFunc(classNamed(module, o.getType()), o.getCtorAttr()), index);
        })
        .Case<SuperInitOp>([&](SuperInitOp o) -> Type {
          auto cls = o->getParentOfType<ClassOp>();
          if (!o.getCtor() || !cls || !cls.getBaseClass())
            return Type();
          return inputOf(lookupFunc(cls.getBaseClass(), o.getCtorAttr()), index);
        })
        .Case<MethodCallOp>([&](MethodCallOp o) -> Type {
          if (index == 0)
            return Type();
          ClassOp cls = classNamed(module, o.getReceiver().getType());
          return inputOf(lookupFunc(cls, o.getMethodAttr()), index - 1);
        })
        .Case<RegionResultOp>([&](RegionResultOp o) -> Type {
          Operation *parent = o->getParentOp();
          if (auto field = dyn_cast<FieldOp>(parent))
            return field.getType();
          if (auto global = dyn_cast<GlobalOp>(parent))
            return global.getType();
          if (auto ternary = dyn_cast<TernaryOp>(parent))
            return ternary.getType();
          return Type();
        })
        .Default([](Operation *) { return Type(); });
  }

  // Converts every value passed where another type is now expected: a number
  // stored in a union variable is wrapped, a class passed as its base upcast.
  LogicalResult convertAtUses() {
    SmallVector<Operation *> ops;
    module.walk([&](Operation *op) { ops.push_back(op); });
    for (Operation *op : ops) {
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        Type expected = expectedType(op, i);
        Value operand = op->getOperand(i);
        if (!expected || operand.getType() == expected)
          continue;
        builder.setInsertionPoint(op);
        Value converted = convert(op->getLoc(), operand, expected);
        if (!converted) {
          if (!errors)
            error(op, "a value of type " + describe(operand.getType()) + " is used as " +
                          describe(expected) + " after inferring dynamic types");
          return failure();
        }
        op->setOperand(i, converted);
      }
      if (auto store = dyn_cast<StoreOp>(op))
        store.getResult().setType(store.getValue().getType());
    }
    return success(!errors);
  }

  ModuleOp module;
  Diagnostics &diagnostics;
  MLIRContext *context;
  OpBuilder builder;
  std::string boolStyle = "lower";
  std::string nullText = "null";
  bool nullIsZero = true;
  bool changed = false;
  bool errors = false;
  bool warnedUnchecked = false;

  llvm::DenseMap<Value, TypeSet> values;
  llvm::DenseMap<Operation *, TypeSet> slots;
  // Narrowed reads of unions and the alternatives they can still hold, when
  // several remain.
  llvm::DenseMap<Value, SmallVector<Type>> possible;
  // Reads of a local and what a type test proved about them.
  llvm::DenseMap<Operation *, Narrowing> narrowed;
  // Slots whose type came from their uses, not from values stored in them.
  llvm::DenseSet<Operation *> inferredFromUses;
  llvm::DenseMap<Operation *, TypeSet> results;
  llvm::DenseMap<std::pair<Operation *, unsigned>, VarOp> parameters;

  llvm::DenseMap<Operation *, Type> slotTypes;
  llvm::DenseMap<Operation *, Type> resultTypes;
  llvm::DenseMap<Value, Type> valueTypes;
  SmallVector<Operation *> dynamicOps;
};

LogicalResult inferDynamicTypes(ModuleOp module, const LoweringContext &lowering,
                                Diagnostics &diagnostics) {
  return DynamicTypeInference(module, lowering, diagnostics).run();
}

} // namespace

Lowering grand::inferDynamicTypesLowering() {
  return {"infer-dynamic-types",
          "gives each dynamic value the types its uses show it can hold",
          {Feature::DynamicType, Feature::DynamicTruthiness},
          {Feature::UnionTypes},
          2,
          inferDynamicTypes};
}
