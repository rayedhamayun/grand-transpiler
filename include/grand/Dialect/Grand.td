// The core `grand` dialect: the shared hub IR for all languages.
//
// grand stays close to source so emitters can produce readable code:
//  - Variables are memory-like (`var`, `load`, `store`), so names survive.
//  - Control flow is structured, and `return`, `break` and `continue` are
//    ordinary ops that may appear inside regions.
//  - An expression is a tree of single-use SSA values in evaluation order. An
//    op whose result is used is inlined at its use; anything else is a
//    statement.

include "mlir/IR/AttrTypeBase.td"
include "mlir/IR/BuiltinAttributes.td"
include "mlir/IR/OpBase.td"
include "mlir/IR/SymbolInterfaces.td"
include "mlir/IR/RegionKindInterface.td"
include "mlir/Interfaces/FunctionInterfaces.td"
include "mlir/Interfaces/InferTypeOpInterface.td"
include "mlir/Interfaces/SideEffectInterfaces.td"

def Grand_Dialect : Dialect {
  let name = "grand";
  let cppNamespace = "::grand";
  let useDefaultTypePrinterParser = 1;
}

//===----------------------------------------------------------------------===//
// Types
//===----------------------------------------------------------------------===//

class Grand_Type<string name, string typeMnemonic, list<Trait> traits = []>
    : TypeDef<Grand_Dialect, name, traits> {
  let mnemonic = typeMnemonic;
}

def Grand_IntType : Grand_Type<"Int", "int"> {
  let summary = "Signed integer of a given bit width";
  let parameters = (ins "unsigned":$width);
  let assemblyFormat = "`<` $width `>`";
}

def Grand_BoolType : Grand_Type<"Bool", "bool"> {
  let summary = "Boolean";
}

def Grand_StringType : Grand_Type<"String", "string"> {
  let summary = "Immutable UTF-16 string";
}

def Grand_RefType : Grand_Type<"Ref", "ref"> {
  let summary = "Assignable location holding a value";
  let parameters = (ins "::mlir::Type":$pointee);
  let assemblyFormat = "`<` $pointee `>`";
}

def Grand_ClassType : Grand_Type<"Class", "class"> {
  let summary = "Reference to an instance of a class, or null";
  let parameters = (ins "::mlir::FlatSymbolRefAttr":$name);
  let assemblyFormat = "`<` $name `>`";
  let builders = [
    TypeBuilder<(ins "::llvm::StringRef":$className), [{
      return $_get($_ctxt, ::mlir::FlatSymbolRefAttr::get($_ctxt, className));
    }]>
  ];
  let extraClassDeclaration = [{
    ::llvm::StringRef getClassName() const { return getName().getValue(); }
  }];
}

// Importers give a bare `null` this type until its class is known. It is never
// valid in finished IR.
def Grand_NullType : Grand_Type<"Null", "null"> {
  let summary = "Type of a null literal whose class is not yet known";
}

// TypeScript's `any` and C#'s `dynamic`. A language without it has the value's
// real type inferred from its uses; see lib/Lowerings/InferDynamicTypes.cpp.
def Grand_AnyType : Grand_Type<"Any", "any"> {
  let summary = "Value whose type is only known at run time";
}

// A value of one of several known types. An alternative may be null, the type
// of the null literal: union<[null, int]> is an int that may be absent, and
// union<[null]> a value that is always null. No language prints unions: they
// only exist between inferring dynamic types and building a tagged class.
def Grand_UnionType : Grand_Type<"Union", "union"> {
  let summary = "Value of one of several known types";
  let parameters = (ins ArrayRefParameter<"::mlir::Type">:$alternatives);
  let assemblyFormat = "`<` `[` $alternatives `]` `>`";
  let genVerifyDecl = 1;
  let skipDefaultBuilders = 1;
  let builders = [
    // Alternatives are sorted and deduplicated, so equal unions are one type.
    TypeBuilder<(ins "::llvm::ArrayRef<::mlir::Type>":$alternatives), [{
      return $_get($_ctxt, ::grand::canonicalUnionAlternatives(alternatives));
    }]>
  ];
  let extraClassDeclaration = [{
    bool contains(::mlir::Type type) const {
      return ::llvm::is_contained(getAlternatives(), type);
    }
  }];
}

def Grand_ValueType : AnyTypeOf<[Grand_IntType, Grand_BoolType, Grand_StringType,
                                 Grand_ClassType, Grand_AnyType, Grand_UnionType]>;

//===----------------------------------------------------------------------===//
// Op helpers
//===----------------------------------------------------------------------===//

class Grand_Op<string mnemonic, list<Trait> traits = []>
    : Op<Grand_Dialect, mnemonic, traits>;

class Grand_BinaryIntOp<string mnemonic>
    : Grand_Op<mnemonic, [Pure, SameOperandsAndResultType]> {
  let arguments = (ins Grand_IntType:$lhs, Grand_IntType:$rhs);
  let results = (outs Grand_IntType:$result);
  let assemblyFormat = "$lhs `,` $rhs attr-dict `:` type($result)";
}

class Grand_UnaryIntOp<string mnemonic>
    : Grand_Op<mnemonic, [Pure, SameOperandsAndResultType]> {
  let arguments = (ins Grand_IntType:$value);
  let results = (outs Grand_IntType:$result);
  let assemblyFormat = "$value attr-dict `:` type($result)";
}

// Short-circuiting: the rhs region runs only when needed.
class Grand_LogicalOp<string mnemonic>
    : Grand_Op<mnemonic, [NoTerminator, SingleBlock]> {
  let arguments = (ins Grand_BoolType:$lhs);
  let results = (outs Grand_BoolType:$result);
  let regions = (region SizedRegion<1>:$rhs);
  let assemblyFormat = "$lhs $rhs attr-dict";
  let hasVerifier = 1;
}

//===----------------------------------------------------------------------===//
// Structure
//===----------------------------------------------------------------------===//

def Grand_FuncOp : Grand_Op<"func", [
    FunctionOpInterface, IsolatedFromAbove, NoTerminator, Symbol]> {
  let summary = "Function or method; `entry` marks the program entry point";
  let description = [{
    At module level this is a free function. Inside a `grand.class` it is an
    instance method whose receiver is read with `grand.this`, a constructor
    when `ctor` is set, or a static method when `is_static` is set. An
    abstract method's body holds only its parameters.
    `access` is `private` or `protected` for a class member; without it
    the member is public.
  }];
  let arguments = (ins
    SymbolNameAttr:$sym_name,
    TypeAttrOf<FunctionType>:$function_type,
    OptionalAttr<DictArrayAttr>:$arg_attrs,
    OptionalAttr<DictArrayAttr>:$res_attrs,
    UnitAttr:$entry,
    OptionalAttr<StrAttr>:$source_name,
    UnitAttr:$ctor,
    UnitAttr:$is_static,
    OptionalAttr<StrAttr>:$access,
    UnitAttr:$is_abstract);
  let regions = (region MaxSizedRegion<1>:$body);
  let hasCustomAssemblyFormat = 1;
  let hasVerifier = 1;
  let extraClassDeclaration = [{
    ::llvm::ArrayRef<::mlir::Type> getArgumentTypes() {
      return getFunctionType().getInputs();
    }
    ::llvm::ArrayRef<::mlir::Type> getResultTypes() {
      return getFunctionType().getResults();
    }
    ::mlir::Region *getCallableRegion() { return &getBody(); }
  }];
}

def Grand_GlobalOp : Grand_Op<"global", [IsolatedFromAbove, NoTerminator, Symbol]> {
  let summary = "Module-level variable, or a static field inside a class";
  let description = [{
    The optional region computes the initial value. `access` is `private`
    or `protected` for a static field.
  }];
  let arguments = (ins SymbolNameAttr:$sym_name, TypeAttrOf<Grand_ValueType>:$type,
                       UnitAttr:$is_const, OptionalAttr<StrAttr>:$access);
  let regions = (region MaxSizedRegion<1>:$init);
  let assemblyFormat = "(`const` $is_const^)? $sym_name `:` $type $init attr-dict";
  let hasVerifier = 1;
}

//===----------------------------------------------------------------------===//
// Classes and objects
//===----------------------------------------------------------------------===//

def Grand_ClassOp : Grand_Op<"class", [
    IsolatedFromAbove, NoTerminator, SingleBlock, Symbol, SymbolTable]> {
  let summary = "Class: fields, static fields, constructors and methods, in source order";
  let description = [{
    `base` names the class this one extends. Methods are virtual: a method
    with the name and parameter types of a base class method overrides it.
  }];
  let arguments = (ins SymbolNameAttr:$sym_name, OptionalAttr<FlatSymbolRefAttr>:$base,
                       UnitAttr:$is_abstract);
  let regions = (region SizedRegion<1>:$members);
  let assemblyFormat = [{
    (`abstract` $is_abstract^)? $sym_name (`extends` $base^)? attr-dict-with-keyword $members
  }];
  let hasVerifier = 1;
  let extraClassDeclaration = [{
    ::mlir::Type getInstanceType() {
      return ClassType::get(getContext(), getSymName());
    }
    // The class named by `base`, or null.
    ClassOp getBaseClass();
    // True if this class is `other` or derives from it.
    bool isSubclassOf(ClassOp other);
  }];
}

def Grand_FieldOp : Grand_Op<"field", [
    IsolatedFromAbove, NoTerminator, Symbol, HasParent<"ClassOp">]> {
  let summary = "Instance variable; the optional region computes its initial value";
  let description = [{
    Initialisers run in declaration order when an object is created, before
    the constructor body. Without one the field starts at its type's default.
  }];
  let arguments = (ins SymbolNameAttr:$sym_name, TypeAttrOf<Grand_ValueType>:$type,
                       UnitAttr:$is_const, OptionalAttr<StrAttr>:$access);
  let regions = (region MaxSizedRegion<1>:$init);
  let assemblyFormat = "(`const` $is_const^)? $sym_name `:` $type $init attr-dict";
  let hasVerifier = 1;
}

def Grand_ThisOp : Grand_Op<"this", [Pure]> {
  let summary = "The receiver of the enclosing method, constructor or field initialiser";
  let results = (outs Grand_ClassType:$result);
  let assemblyFormat = "attr-dict `:` type($result)";
  let hasVerifier = 1;
}

def Grand_NewOp : Grand_Op<"new"> {
  let summary = "Create an object; `ctor` names the constructor, if the class has one";
  let arguments = (ins OptionalAttr<FlatSymbolRefAttr>:$ctor, Variadic<Grand_ValueType>:$args);
  let results = (outs Grand_ClassType:$result);
  let assemblyFormat = "`(` $args `)` (`ctor` $ctor^)? attr-dict `:` functional-type($args, $result)";
  let hasVerifier = 1;
}

def Grand_FieldRefOp : Grand_Op<"field_ref", [Pure]> {
  let summary = "Location of a field of an object; using it on null throws";
  let arguments = (ins Grand_ClassType:$object, FlatSymbolRefAttr:$field);
  let results = (outs Grand_RefType:$ref);
  let assemblyFormat = "$object `,` $field attr-dict `:` type($object) `->` type($ref)";
  let hasVerifier = 1;
}

def Grand_MethodCallOp : Grand_Op<"method_call"> {
  let summary = "Call an instance method of the receiver's class";
  let arguments = (ins Grand_ClassType:$receiver, FlatSymbolRefAttr:$method,
                       Variadic<Grand_ValueType>:$args);
  let results = (outs Optional<Grand_ValueType>:$result);
  let assemblyFormat = [{
    $receiver `,` $method `(` $args `)` attr-dict `:` type($receiver) `,`
    functional-type($args, $result)
  }];
  let hasVerifier = 1;
}

//===----------------------------------------------------------------------===//
// Inheritance
//===----------------------------------------------------------------------===//

def Grand_UpcastOp : Grand_Op<"upcast", [Pure]> {
  let summary = "View an object as an instance of one of its base classes";
  let arguments = (ins Grand_ClassType:$value);
  let results = (outs Grand_ClassType:$result);
  let assemblyFormat = "$value attr-dict `:` type($value) `->` type($result)";
  let hasVerifier = 1;
}

def Grand_DowncastOp : Grand_Op<"downcast"> {
  let summary = "Checked conversion to a derived class; throws unless the object is one";
  let description = [{ Null converts to null, as in Java and C#. }];
  let arguments = (ins Grand_ClassType:$value);
  let results = (outs Grand_ClassType:$result);
  let assemblyFormat = "$value attr-dict `:` type($value) `->` type($result)";
  let hasVerifier = 1;
}

def Grand_InstanceOfOp : Grand_Op<"instance_of", [Pure]> {
  let summary = "True if the object is a `cls` or derives from it; false for null";
  let arguments = (ins Grand_ClassType:$value, FlatSymbolRefAttr:$cls);
  let results = (outs Grand_BoolType:$result);
  let assemblyFormat = "$value `,` $cls attr-dict `:` type($value)";
  let hasVerifier = 1;
}

def Grand_SuperInitOp : Grand_Op<"super_init"> {
  let summary = "Run a base class constructor at the start of a derived one";
  let description = [{
    Every constructor of a derived class starts with one, after any ops that
    compute its arguments. `ctor` names the base constructor, if it has one.
  }];
  let arguments = (ins OptionalAttr<FlatSymbolRefAttr>:$ctor, Variadic<Grand_ValueType>:$args);
  let assemblyFormat = "`(` $args `)` (`ctor` $ctor^)? attr-dict (`:` type($args)^)?";
  let hasVerifier = 1;
}

def Grand_SuperCallOp : Grand_Op<"super_call"> {
  let summary = "Call a base class's method on `this`, without virtual dispatch";
  let arguments = (ins SymbolRefAttr:$method, Variadic<Grand_ValueType>:$args);
  let results = (outs Optional<Grand_ValueType>:$result);
  let assemblyFormat = "$method `(` $args `)` attr-dict `:` functional-type($args, $result)";
  let hasVerifier = 1;
}

// A null of type any is a dynamic value that holds null.
def Grand_NullLitOp : Grand_Op<"null", [Pure]> {
  let results = (outs AnyTypeOf<[Grand_ClassType, Grand_NullType, Grand_AnyType,
                                 Grand_UnionType]>:$result);
  let assemblyFormat = "attr-dict `:` type($result)";
  let hasVerifier = 1;
}

def Grand_ReturnOp : Grand_Op<"return"> {
  let arguments = (ins Optional<Grand_ValueType>:$value);
  // The value is in parentheses: a bare `grand.return` may be followed by
  // unreachable code, whose first token would otherwise read as its operand.
  let assemblyFormat = "(`(` $value^ `:` type($value) `)`)? attr-dict";
  let hasVerifier = 1;
}

// `@f` names a module function, `@Cls::@f` a static method of a class.
def Grand_CallOp : Grand_Op<"call"> {
  let arguments = (ins SymbolRefAttr:$callee, Variadic<Grand_ValueType>:$args);
  let results = (outs Optional<Grand_ValueType>:$result);
  let assemblyFormat = "$callee `(` $args `)` attr-dict `:` functional-type($args, $result)";
}

// Carries the value of a condition, ternary arm, logical rhs or global
// initialiser out of its region. Unrelated to generators.
def Grand_RegionResultOp : Grand_Op<"region_result"> {
  let arguments = (ins Grand_ValueType:$value);
  let assemblyFormat = "$value `:` type($value) attr-dict";
}

//===----------------------------------------------------------------------===//
// Variables
//===----------------------------------------------------------------------===//

def Grand_VarOp : Grand_Op<"var"> {
  let summary = "Local variable; `is_param` binds a function argument to its name";
  let arguments = (ins StrAttr:$name, Optional<Grand_ValueType>:$init,
                       UnitAttr:$is_const, UnitAttr:$is_param);
  let results = (outs Grand_RefType:$ref);
  let assemblyFormat = [{
    $name (`const` $is_const^)? (`param` $is_param^)?
    (`init` $init^ `:` type($init))? attr-dict `:` type($ref)
  }];
  let hasVerifier = 1;
}

// `@g` names a module global, `@Cls::@g` a static field of a class.
def Grand_GlobalRefOp : Grand_Op<"global_ref", [Pure]> {
  let arguments = (ins SymbolRefAttr:$global);
  let results = (outs Grand_RefType:$ref);
  let assemblyFormat = "$global attr-dict `:` type($ref)";
}

def Grand_LoadOp : Grand_Op<"load"> {
  let arguments = (ins Grand_RefType:$ref);
  let results = (outs Grand_ValueType:$result);
  let assemblyFormat = "$ref attr-dict `:` type($ref)  `->` type($result)";
  let hasVerifier = 1;
}

def Grand_StoreOp : Grand_Op<"store", [AllTypesMatch<["value", "result"]>]> {
  let summary = "Assignment; the result is the assigned value";
  let arguments = (ins Grand_RefType:$ref, Grand_ValueType:$value);
  let results = (outs Grand_ValueType:$result);
  let assemblyFormat = "$value `to` $ref attr-dict `:` type($ref) `->` type($result)";
  let hasVerifier = 1;
}

def Grand_CompoundAssignOp : Grand_Op<"compound_assign"> {
  let summary = "`x op= v`; kind is the name of an arithmetic or bitwise op, or concat";
  let description = [{
    On a dynamic variable, kind is add, sub, mul, div or rem, and add
    concatenates when either side is a string, as dyn_binary does.
  }];
  let arguments = (ins StrAttr:$kind, Grand_RefType:$ref, Grand_ValueType:$value);
  let results = (outs Grand_ValueType:$result);
  let assemblyFormat = "$kind $ref `,` $value attr-dict `:` type($ref) `,` type($value) `->` type($result)";
  let hasVerifier = 1;
}

def Grand_IncDecOp : Grand_Op<"incdec"> {
  let summary = "`++`/`--`; delta is +1 or -1, `prefix` selects the result value";
  let description = [{ On a dynamic variable, the variable must hold an integer. }];
  let arguments = (ins Grand_RefType:$ref, SI32Attr:$delta, UnitAttr:$prefix);
  let results = (outs AnyTypeOf<[Grand_IntType, Grand_AnyType]>:$result);
  let assemblyFormat = "$ref $delta (`prefix` $prefix^)? attr-dict `:` type($ref) `->` type($result)";
  let hasVerifier = 1;
}

//===----------------------------------------------------------------------===//
// Literals
//===----------------------------------------------------------------------===//

def Grand_IntLitOp : Grand_Op<"int_lit", [Pure]> {
  let arguments = (ins SI64Attr:$value);
  let results = (outs Grand_IntType:$result);
  let assemblyFormat = "$value attr-dict `:` type($result)";
}

def Grand_BoolLitOp : Grand_Op<"bool_lit", [Pure]> {
  let arguments = (ins BoolAttr:$value);
  let results = (outs Grand_BoolType:$result);
  let assemblyFormat = "$value attr-dict";
}

def Grand_StrLitOp : Grand_Op<"str_lit", [Pure]> {
  let arguments = (ins StrAttr:$value);
  let results = (outs Grand_StringType:$result);
  let assemblyFormat = "$value attr-dict";
}

//===----------------------------------------------------------------------===//
// Arithmetic and bitwise
//===----------------------------------------------------------------------===//

def Grand_AddOp : Grand_BinaryIntOp<"add">;
def Grand_SubOp : Grand_BinaryIntOp<"sub">;
def Grand_MulOp : Grand_BinaryIntOp<"mul">;
def Grand_DivOp : Grand_BinaryIntOp<"div"> { let summary = "Truncating integer division"; }
def Grand_RemOp : Grand_BinaryIntOp<"rem"> { let summary = "Remainder with the dividend's sign"; }
def Grand_BitAndOp : Grand_BinaryIntOp<"bit_and">;
def Grand_BitOrOp : Grand_BinaryIntOp<"bit_or">;
def Grand_BitXorOp : Grand_BinaryIntOp<"bit_xor">;
def Grand_ShlOp : Grand_BinaryIntOp<"shl">;
def Grand_ShrOp : Grand_BinaryIntOp<"shr"> { let summary = "Arithmetic shift right"; }
def Grand_UShrOp : Grand_BinaryIntOp<"ushr"> { let summary = "Logical shift right"; }
def Grand_NegOp : Grand_UnaryIntOp<"neg">;
def Grand_BitNotOp : Grand_UnaryIntOp<"bit_not">;

//===----------------------------------------------------------------------===//
// Logic and comparison
//===----------------------------------------------------------------------===//

def Grand_CmpOp : Grand_Op<"cmp", [Pure, AllTypesMatch<["lhs", "rhs"]>]> {
  let summary = "Comparison; pred is one of eq, ne, lt, le, gt, ge";
  let arguments = (ins StrAttr:$pred, Grand_ValueType:$lhs, Grand_ValueType:$rhs);
  let results = (outs Grand_BoolType:$result);
  let assemblyFormat = "$pred $lhs `,` $rhs attr-dict `:` type($lhs)";
  let builders = [
    OpBuilder<(ins "::llvm::StringRef":$pred, "::mlir::Value":$lhs, "::mlir::Value":$rhs), [{
      build($_builder, $_state, $_builder.getType<BoolType>(), pred, lhs, rhs);
    }]>
  ];
  let hasVerifier = 1;
}

def Grand_NotOp : Grand_Op<"not", [Pure]> {
  let arguments = (ins Grand_BoolType:$value);
  let results = (outs Grand_BoolType:$result);
  let assemblyFormat = "$value attr-dict";
}

def Grand_LogicalAndOp : Grand_LogicalOp<"logical_and">;
def Grand_LogicalOrOp : Grand_LogicalOp<"logical_or">;

def Grand_TernaryOp : Grand_Op<"ternary", [NoTerminator]> {
  let arguments = (ins Grand_BoolType:$cond);
  let results = (outs Grand_ValueType:$result);
  let regions = (region SizedRegion<1>:$thenRegion, SizedRegion<1>:$elseRegion);
  let assemblyFormat = "$cond `:` type($result) $thenRegion `else` $elseRegion attr-dict";
  let hasVerifier = 1;
}

//===----------------------------------------------------------------------===//
// Control flow
//===----------------------------------------------------------------------===//

def Grand_IfOp : Grand_Op<"if", [NoTerminator]> {
  let arguments = (ins Grand_BoolType:$cond);
  let regions = (region SizedRegion<1>:$thenRegion, MaxSizedRegion<1>:$elseRegion);
  let assemblyFormat = "$cond $thenRegion `else` $elseRegion attr-dict";
}

def Grand_WhileOp : Grand_Op<"while", [NoTerminator]> {
  let regions = (region SizedRegion<1>:$condRegion, MaxSizedRegion<1>:$bodyRegion);
  let assemblyFormat = "$condRegion `do` $bodyRegion attr-dict";
  let hasVerifier = 1;
}

def Grand_DoWhileOp : Grand_Op<"do_while", [NoTerminator]> {
  let regions = (region MaxSizedRegion<1>:$bodyRegion, SizedRegion<1>:$condRegion);
  let assemblyFormat = "$bodyRegion `while` $condRegion attr-dict";
  let hasVerifier = 1;
}

// A C-style for. Variables declared by the init clause must be visible to the
// condition, step and body, so those live in a for_loop nested after them.
def Grand_ForOp : Grand_Op<"for", [NoTerminator, SingleBlock]> {
  let summary = "Scope of a C-style for; its region ends in a for_loop";
  let regions = (region SizedRegion<1>:$initRegion);
  let assemblyFormat = "$initRegion attr-dict";
  let hasVerifier = 1;
  let extraClassDeclaration = [{
    ForLoopOp getLoop();
  }];
}

def Grand_ForLoopOp : Grand_Op<"for_loop", [NoTerminator]> {
  let summary = "Condition, step and body of a for; an empty condition loops forever";
  let regions = (region MaxSizedRegion<1>:$condRegion, MaxSizedRegion<1>:$stepRegion,
                        MaxSizedRegion<1>:$bodyRegion);
  let assemblyFormat = "`cond` $condRegion `step` $stepRegion `do` $bodyRegion attr-dict";
  let hasVerifier = 1;
}

def Grand_BreakOp : Grand_Op<"break"> {
  let assemblyFormat = "attr-dict";
  let hasVerifier = 1;
}

def Grand_ContinueOp : Grand_Op<"continue"> {
  let assemblyFormat = "attr-dict";
  let hasVerifier = 1;
}

//===----------------------------------------------------------------------===//
// Strings and I/O
//===----------------------------------------------------------------------===//

def Grand_StrConcatOp : Grand_Op<"str_concat", [Pure]> {
  let arguments = (ins Grand_StringType:$lhs, Grand_StringType:$rhs);
  let results = (outs Grand_StringType:$result);
  let assemblyFormat = "$lhs `,` $rhs attr-dict";
}

def Grand_StrLenOp : Grand_Op<"str_len", [Pure]> {
  let arguments = (ins Grand_StringType:$value);
  let results = (outs Grand_IntType:$result);
  let assemblyFormat = "$value attr-dict `:` type($result)";
}

def Grand_StrEqOp : Grand_Op<"str_eq", [Pure]> {
  let arguments = (ins Grand_StringType:$lhs, Grand_StringType:$rhs);
  let results = (outs Grand_BoolType:$result);
  let assemblyFormat = "$lhs `,` $rhs attr-dict";
}

def Grand_ToStringOp : Grand_Op<"to_string", [Pure]> {
  let summary = "Convert to string; bool_style is `lower` or `pascal` for bool operands";
  let arguments = (ins Grand_ValueType:$value, OptionalAttr<StrAttr>:$bool_style);
  let results = (outs Grand_StringType:$result);
  let assemblyFormat = "$value attr-dict `:` type($value)";
  let hasVerifier = 1;
}

def Grand_PrintOp : Grand_Op<"print"> {
  let summary = "Write a string to stdout, optionally followed by a newline";
  let arguments = (ins Optional<Grand_StringType>:$value, UnitAttr:$newline);
  // Parenthesised for the same reason as grand.return's value.
  let assemblyFormat = "(`(` $value^ `)`)? (`newline` $newline^)? attr-dict";
}

//===----------------------------------------------------------------------===//
// Dynamic values
//===----------------------------------------------------------------------===//

// Values of type any are only made by to_dynamic and a null of type any, and
// only used through the ops below, to_string and the ops that move values
// (var, load, store, calls, return, region_result).

def Grand_ToDynamicOp : Grand_Op<"to_dynamic", [Pure]> {
  let summary = "View a value of a known type as a dynamic value";
  let arguments = (ins Grand_ValueType:$value);
  let results = (outs Grand_AnyType:$result);
  let assemblyFormat = "$value attr-dict `:` type($value)";
  let hasVerifier = 1;
}

def Grand_FromDynamicOp : Grand_Op<"from_dynamic"> {
  let summary = "Checked conversion of a dynamic value; throws unless it has that type";
  let arguments = (ins Grand_AnyType:$value);
  let results = (outs Grand_ValueType:$result);
  let assemblyFormat = "$value attr-dict `:` type($result)";
  let hasVerifier = 1;
}

def Grand_DynBinaryOp : Grand_Op<"dyn_binary"> {
  let summary = "Binary operator chosen by the operands' run-time types";
  let description = [{
    `kind` is add, sub, mul, div, rem, lt, le, gt, ge, eq or ne. add
    concatenates when either side is a string. Comparisons produce bool, the
    others a dynamic value. div truncates, as grand.div does.
  }];
  let arguments = (ins StrAttr:$kind, Grand_AnyType:$lhs, Grand_AnyType:$rhs);
  let results = (outs AnyTypeOf<[Grand_AnyType, Grand_BoolType]>:$result);
  let assemblyFormat = "$kind $lhs `,` $rhs attr-dict `:` type($result)";
  let hasVerifier = 1;
}

def Grand_DynNegOp : Grand_Op<"dyn_neg"> {
  let summary = "Negate a dynamic value that holds an integer";
  let arguments = (ins Grand_AnyType:$value);
  let results = (outs Grand_AnyType:$result);
  let assemblyFormat = "$value attr-dict";
}

def Grand_DynTruthyOp : Grand_Op<"dyn_truthy", [Pure]> {
  let summary = "TypeScript truthiness: false for 0, \"\", false and null";
  let arguments = (ins Grand_AnyType:$value);
  let results = (outs Grand_BoolType:$result);
  let assemblyFormat = "$value attr-dict";
}

def Grand_DynIsOp : Grand_Op<"dyn_is", [Pure]> {
  let summary = "True if the dynamic value holds a `type`: C# `x is int`, TypeScript `typeof`";
  let description = [{
    False for null. For a class, true for objects of the class or a class
    derived from it, as `is` and `instanceof` are.
  }];
  let arguments = (ins Grand_AnyType:$value, TypeAttr:$tested);
  let results = (outs Grand_BoolType:$result);
  let assemblyFormat = "$value `,` $tested attr-dict";
  let hasVerifier = 1;
}

def Grand_DynFieldRefOp : Grand_Op<"dyn_field_ref"> {
  let summary = "Location of a field, looked up by name on a dynamic value";
  let arguments = (ins Grand_AnyType:$object, StrAttr:$field);
  let results = (outs Grand_RefType:$ref);
  let assemblyFormat = "$object `,` $field attr-dict `:` type($ref)";
  let hasVerifier = 1;
}

def Grand_DynCallOp : Grand_Op<"dyn_call"> {
  let summary = "Call a method, looked up by name on a dynamic value";
  let description = [{
    The result is unused when the method returns nothing.
  }];
  let arguments = (ins Grand_AnyType:$receiver, StrAttr:$method,
                       Variadic<Grand_AnyType>:$args);
  let results = (outs Grand_AnyType:$result);
  let assemblyFormat = "$receiver `,` $method `(` $args `)` attr-dict `:` type($args)";
}

//===----------------------------------------------------------------------===//
// Unions
//===----------------------------------------------------------------------===//

def Grand_UnionWrapOp : Grand_Op<"union_wrap", [Pure]> {
  let summary = "View a value as a union that has its type as an alternative";
  let arguments = (ins Grand_ValueType:$value);
  let results = (outs Grand_UnionType:$result);
  let assemblyFormat = "$value attr-dict `:` type($value) `->` type($result)";
  let hasVerifier = 1;
}

def Grand_UnionWidenOp : Grand_Op<"union_widen", [Pure]> {
  let summary = "View a union as the same union that may also hold null";
  let arguments = (ins Grand_UnionType:$value);
  let results = (outs Grand_UnionType:$result);
  let assemblyFormat = "$value attr-dict `:` type($value) `->` type($result)";
  let hasVerifier = 1;
}

def Grand_UnionIsOp : Grand_Op<"union_is", [Pure]> {
  let summary = "True if the union holds a value of type `alternative`";
  let arguments = (ins Grand_UnionType:$value, TypeAttr:$alternative);
  let results = (outs Grand_BoolType:$result);
  let assemblyFormat = "$value `,` $alternative attr-dict `:` type($value)";
  let hasVerifier = 1;
}

def Grand_UnionGetOp : Grand_Op<"union_get"> {
  let summary = "The value a union holds; throws unless it has the result type";
  let arguments = (ins Grand_UnionType:$value);
  let results = (outs Grand_ValueType:$result);
  let assemblyFormat = "$value attr-dict `:` type($value) `->` type($result)";
  let hasVerifier = 1;
}
