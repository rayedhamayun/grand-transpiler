// Turns each union type into a class that records which alternative it holds:
//
//   class IntOrString {
//       private int tag;
//       private int intValue;
//       private String stringValue;
//       public static IntOrString ofInt(int value) { ... }
//       public boolean isInt() { return tag == 0; }
//       public int asInt() { return intValue; }
//       ...
//   }
//
// union_wrap becomes a call of a factory, union_is and union_get calls of
// isX and asX. grand has no way to throw, so asX does not check the tag.
//
// A null alternative is a null reference to the class, so the class only has
// to tell the other alternatives apart:
//
//   union<[null, int]>          class NullableInt { intValue; ofInt; asInt }
//   union<[null, int, string]>  class IntOrString, which may be null
//   union<[null]>               class Nothing {}, always null
//
// Code that branches on a union tests for null first (null sorts first), so
// isX is only called on a value known not to be null.

#include "grand/Lowerings/IRHelpers.h"
#include "grand/Lowerings/Lowerings.h"

#include "mlir/IR/AttrTypeSubElements.h"
#include "llvm/ADT/DenseSet.h"
#include "llvm/ADT/MapVector.h"
#include "llvm/ADT/SetVector.h"

using namespace mlir;
using namespace grand;

namespace {

void collectUnions(Type type, llvm::SetVector<UnionType> &out) {
  if (!type)
    return;
  if (auto unionType = dyn_cast<UnionType>(type))
    out.insert(unionType);
  else if (auto ref = dyn_cast<RefType>(type))
    collectUnions(ref.getPointee(), out);
  else if (auto function = dyn_cast<FunctionType>(type)) {
    for (Type inner : function.getInputs())
      collectUnions(inner, out);
    for (Type inner : function.getResults())
      collectUnions(inner, out);
  }
}

std::string lowerFirst(std::string name) {
  if (!name.empty())
    name[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(name[0])));
  return name;
}

struct TaggedClass {
  ClassOp cls;
  // Per alternative, the names of its field and of its factory, test and getter.
  llvm::DenseMap<Type, std::string> field, factory, test, getter;
};

class TaggedClassBuilder {
public:
  explicit TaggedClassBuilder(ModuleOp module)
      : module(module), context(module.getContext()), builder(module.getContext()) {}

  // With `nullObjects`, a factory given a null object returns null, so the
  // union only holds null as itself.
  TaggedClass build(UnionType unionType, bool nullObjects) {
    Location location = module.getLoc();
    SmallVector<Type> held;
    for (Type alternative : unionType.getAlternatives())
      if (!isa<NullType>(alternative))
        held.push_back(alternative);
    bool nullable = held.size() != unionType.getAlternatives().size();
    // Only a choice between several types needs a tag.
    bool tagged_ = held.size() > 1;

    std::string name;
    for (Type alternative : held)
      name += (name.empty() ? "" : "Or") + typeSuffix(alternative);
    if (held.empty())
      name = "Nothing";
    else if (nullable && !tagged_)
      name = "Nullable" + name;
    name = uniqueName(name, takenNames());

    TaggedClass tagged;
    builder.setInsertionPointToEnd(module.getBody());
    tagged.cls = ClassOp::create(builder, location, name, FlatSymbolRefAttr(), false);
    tagged.cls.getMembers().push_back(new Block());
    builder.setInsertionPointToEnd(&tagged.cls.getMembers().front());
    Type self = tagged.cls.getInstanceType();
    Type intType = IntType::get(context, 32);
    StringAttr hidden = builder.getStringAttr("private");

    if (tagged_)
      FieldOp::create(builder, location, "tag", intType, false, hidden);
    for (Type alternative : held) {
      std::string suffix = typeSuffix(alternative);
      tagged.field[alternative] = lowerFirst(suffix) + "Value";
      tagged.factory[alternative] = "of" + suffix;
      tagged.test[alternative] = "is" + suffix;
      tagged.getter[alternative] = "as" + suffix;
      FieldOp::create(builder, location, tagged.field[alternative], alternative, false, hidden);
    }

    for (auto [index, alternative] : llvm::enumerate(held)) {
      // static IntOrString ofInt(int value) {
      //   IntOrString result = new IntOrString(); result.tag = 0;
      //   result.intValue = value; return result; }
      Block *body = method(tagged.factory[alternative], {alternative}, self, /*isStatic=*/true);
      OpBuilder::InsertionGuard guard(builder);
      builder.setInsertionPointToEnd(body);
      Value param = VarOp::create(builder, location, RefType::get(context, alternative), "value",
                                  body->getArgument(0), false, true);
      if (nullObjects && isa<ClassType>(alternative)) {
        // if (value == null) { return null; }
        Value given = LoadOp::create(builder, location, alternative, param);
        Value isNull = CmpOp::create(builder, location, "eq", given,
                                     NullLitOp::create(builder, location, alternative));
        auto ifOp = IfOp::create(builder, location, isNull);
        ifOp.getThenRegion().push_back(new Block());
        ifOp.getElseRegion().push_back(new Block());
        OpBuilder::InsertionGuard inner(builder);
        builder.setInsertionPointToEnd(&ifOp.getThenRegion().front());
        ReturnOp::create(builder, location, NullLitOp::create(builder, location, self));
      }
      Value object = NewOp::create(builder, location, self, FlatSymbolRefAttr(), ValueRange());
      Value result = VarOp::create(builder, location, RefType::get(context, self), "result",
                                   object, true, false);
      auto assign = [&](StringRef fieldName, Type type, Value value) {
        Value target = LoadOp::create(builder, location, self, result);
        Value ref = FieldRefOp::create(builder, location, RefType::get(context, type), target,
                                       fieldName);
        StoreOp::create(builder, location, type, ref, value);
      };
      if (tagged_)
        assign("tag", intType, intLiteral(builder, location, static_cast<int64_t>(index)));
      assign(tagged.field[alternative], alternative,
             LoadOp::create(builder, location, alternative, param));
      ReturnOp::create(builder, location, LoadOp::create(builder, location, self, result));
    }

    for (auto [index, alternative] : llvm::enumerate(held)) {
      if (!tagged_)
        break;
      // boolean isInt() { return this.tag == 0; }
      Block *body = method(tagged.test[alternative], {}, BoolType::get(context), false);
      OpBuilder::InsertionGuard guard(builder);
      builder.setInsertionPointToEnd(body);
      Value tag = readField(location, self, "tag", intType);
      ReturnOp::create(builder, location,
                       CmpOp::create(builder, location, "eq", tag,
                                     intLiteral(builder, location, static_cast<int64_t>(index))));
    }
    for (Type alternative : held) {
      // int asInt() { return this.intValue; }
      Block *body = method(tagged.getter[alternative], {}, alternative, false);
      OpBuilder::InsertionGuard guard(builder);
      builder.setInsertionPointToEnd(body);
      ReturnOp::create(builder, location,
                       readField(location, self, tagged.field[alternative], alternative));
    }
    return tagged;
  }

private:
  std::set<std::string> takenNames() {
    std::set<std::string> taken;
    for (Operation &op : *module.getBody())
      if (auto symbol = op.getAttrOfType<StringAttr>(SymbolTable::getSymbolAttrName()))
        taken.insert(symbol.str());
    return taken;
  }

  // Adds a public method to the class being built and returns its body.
  Block *method(StringRef name, ArrayRef<Type> params, Type result, bool isStatic) {
    auto type = FunctionType::get(context, params, result ? TypeRange(result) : TypeRange());
    auto func = FuncOp::create(builder, module.getLoc(), name, type, ArrayAttr(), ArrayAttr(),
                               /*entry=*/false, StringAttr(), /*ctor=*/false, isStatic,
                               StringAttr(), /*is_abstract=*/false);
    Block *body = new Block();
    func.getBody().push_back(body);
    for (Type param : params)
      body->addArgument(param, module.getLoc());
    return body;
  }

  Value readField(Location location, Type self, StringRef name, Type type) {
    Value object = ThisOp::create(builder, location, self);
    Value ref = FieldRefOp::create(builder, location, RefType::get(context, type), object, name);
    return LoadOp::create(builder, location, type, ref);
  }

  ModuleOp module;
  MLIRContext *context;
  OpBuilder builder;
};

LogicalResult unionToTaggedClass(ModuleOp module, const LoweringContext &, Diagnostics &) {
  llvm::SetVector<UnionType> unions;
  module.walk([&](Operation *op) {
    for (Type type : op->getResultTypes())
      collectUnions(type, unions);
    for (Type type : op->getOperandTypes())
      collectUnions(type, unions);
    if (auto field = dyn_cast<FieldOp>(op))
      collectUnions(field.getType(), unions);
    else if (auto global = dyn_cast<GlobalOp>(op))
      collectUnions(global.getType(), unions);
    else if (auto func = dyn_cast<FuncOp>(op))
      collectUnions(func.getFunctionType(), unions);
  });

  // A union and the same union with null share a class, since null is a
  // null reference of it. A lone alternative with null has its own class.
  TaggedClassBuilder classBuilder(module);
  llvm::MapVector<UnionType, TaggedClass> classes;
  llvm::DenseMap<UnionType, TaggedClass> built;
  auto keyOf = [&](UnionType unionType) {
    SmallVector<Type> objects;
    for (Type alternative : unionType.getAlternatives())
      if (!isa<NullType>(alternative))
        objects.push_back(alternative);
    return objects.size() >= 2 ? UnionType::get(module.getContext(), objects) : unionType;
  };
  llvm::DenseSet<UnionType> withNull;
  for (UnionType unionType : unions)
    if (unionType.contains(NullType::get(module.getContext())))
      withNull.insert(keyOf(unionType));
  for (UnionType unionType : unions) {
    UnionType key = keyOf(unionType);
    auto found = built.find(key);
    if (found == built.end())
      found = built.try_emplace(key, classBuilder.build(key, withNull.contains(key))).first;
    classes[unionType] = found->second;
  }

  // The union ops become calls; the union types become the classes below.
  MLIRContext *context = module.getContext();
  OpBuilder builder(context);
  SmallVector<Operation *> ops;
  module.walk([&](Operation *op) {
    if (isa<UnionWrapOp, UnionWidenOp, UnionIsOp, UnionGetOp>(op))
      ops.push_back(op);
  });
  for (Operation *op : ops) {
    builder.setInsertionPoint(op);
    Location location = op->getLoc();
    Value replacement;
    if (auto widen = dyn_cast<UnionWidenOp>(op)) {
      replacement = widen.getValue();
    } else if (auto wrap = dyn_cast<UnionWrapOp>(op)) {
      TaggedClass &tagged = classes[cast<UnionType>(wrap.getType())];
      auto callee = SymbolRefAttr::get(
          context, tagged.cls.getSymName(),
          {FlatSymbolRefAttr::get(context, tagged.factory[wrap.getValue().getType()])});
      replacement = CallOp::create(builder, location, TypeRange(wrap.getType()), callee,
                                   ValueRange(wrap.getValue()))
                        .getResult();
    } else if (auto test = dyn_cast<UnionIsOp>(op)) {
      TaggedClass &tagged = classes[test.getValue().getType()];
      Type unionType = test.getValue().getType();
      if (isa<NullType>(test.getAlternative())) {
        // Null is a null reference; the union type becomes the class below.
        Value none = NullLitOp::create(builder, location, unionType);
        replacement = CmpOp::create(builder, location, "eq", test.getValue(), none);
      } else if (!tagged.test.count(test.getAlternative())) {
        // The only alternative besides null: anything not null holds it.
        Value none = NullLitOp::create(builder, location, unionType);
        replacement = CmpOp::create(builder, location, "ne", test.getValue(), none);
      } else {
        replacement = MethodCallOp::create(builder, location, TypeRange(BoolType::get(context)),
                                           test.getValue(), tagged.test[test.getAlternative()],
                                           ValueRange())
                          ->getResult(0);
      }
    } else {
      auto get = cast<UnionGetOp>(op);
      TaggedClass &tagged = classes[get.getValue().getType()];
      replacement = MethodCallOp::create(builder, location, TypeRange(get.getType()),
                                         get.getValue(), tagged.getter[get.getType()],
                                         ValueRange())
                        ->getResult(0);
    }
    op->getResult(0).replaceAllUsesWith(replacement);
    op->erase();
  }

  AttrTypeReplacer replacer;
  replacer.addReplacement([&](UnionType unionType) -> std::optional<Type> {
    auto found = classes.find(unionType);
    if (found == classes.end())
      return std::nullopt;
    return found->second.cls.getInstanceType();
  });
  replacer.recursivelyReplaceElementsIn(module, /*replaceAttrs=*/true, /*replaceLocs=*/false,
                                        /*replaceTypes=*/true);
  return success();
}

} // namespace

Lowering grand::unionToTaggedClassLowering() {
  return {"union-to-tagged-class",
          "turns each union into a class that records which alternative it holds",
          {Feature::UnionTypes},
          {Feature::Classes},
          3,
          unionToTaggedClass};
}
