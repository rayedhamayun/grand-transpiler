#include "grand/Dialect/GrandDialect.h"

#include "mlir/IR/BuiltinOps.h"
#include "mlir/IR/Diagnostics.h"
#include "mlir/IR/MLIRContext.h"
#include "mlir/IR/Verifier.h"
#include "mlir/Parser/Parser.h"

#include <gtest/gtest.h>
#include <string>

namespace {

class DialectTest : public ::testing::Test {
protected:
  DialectTest() : handler(&ctx, [this](mlir::Diagnostic &d) {
    lastError = d.str();
    return mlir::success();
  }) {
    ctx.loadDialect<grand::GrandDialect>();
  }

  mlir::OwningOpRef<mlir::ModuleOp> parse(const std::string &ir) {
    return mlir::parseSourceString<mlir::ModuleOp>(ir, &ctx);
  }

  std::string print(mlir::ModuleOp module) {
    std::string out;
    llvm::raw_string_ostream os(out);
    module.print(os);
    return out;
  }

  void expectRoundTrip(const std::string &ir) {
    auto first = parse(ir);
    ASSERT_TRUE(first) << lastError;
    std::string printed = print(*first);
    auto second = parse(printed);
    ASSERT_TRUE(second) << lastError << "\n" << printed;
    EXPECT_EQ(printed, print(*second));
  }

  void expectRejected(const std::string &ir, const std::string &message) {
    EXPECT_FALSE(parse(ir)) << "expected rejection: " << message;
    EXPECT_NE(lastError.find(message), std::string::npos) << lastError;
  }

  mlir::MLIRContext ctx;
  mlir::ScopedDiagnosticHandler handler;
  std::string lastError;
};

TEST_F(DialectTest, FunctionWithParamsAndArithmetic) {
  expectRoundTrip(R"(
    grand.func @add(%a: !grand.int<32>, %b: !grand.int<32>) -> !grand.int<32> {
      %ra = grand.var "a" param init %a : !grand.int<32> : !grand.ref<!grand.int<32>>
      %rb = grand.var "b" param init %b : !grand.int<32> : !grand.ref<!grand.int<32>>
      %0 = grand.load %ra : !grand.ref<!grand.int<32>> -> !grand.int<32>
      %1 = grand.load %rb : !grand.ref<!grand.int<32>> -> !grand.int<32>
      %2 = grand.add %0, %1 : !grand.int<32>
      grand.return(%2 : !grand.int<32>)
    })");
}

TEST_F(DialectTest, GlobalsAndEntry) {
  expectRoundTrip(R"(
    grand.global const @limit : !grand.int<32> {
      %0 = grand.int_lit 10 : !grand.int<32>
      grand.region_result %0 : !grand.int<32>
    }
    grand.global @count : !grand.int<32> {
    }
    grand.func @main() attributes {entry} {
      %r = grand.global_ref @count : !grand.ref<!grand.int<32>>
      %0 = grand.incdec %r 1 prefix : !grand.ref<!grand.int<32>> -> !grand.int<32>
      grand.print newline
    })");
}

TEST_F(DialectTest, StructuredControlFlowWithEarlyExits) {
  expectRoundTrip(R"(
    grand.func @f(%n: !grand.int<32>) -> !grand.int<32> {
      %r = grand.var "n" param init %n : !grand.int<32> : !grand.ref<!grand.int<32>>
      grand.for {
        %z = grand.int_lit 0 : !grand.int<32>
        %i = grand.var "i" init %z : !grand.int<32> : !grand.ref<!grand.int<32>>
        grand.for_loop cond {
          %t = grand.load %i : !grand.ref<!grand.int<32>> -> !grand.int<32>
          %u = grand.cmp "lt" %t, %t : !grand.int<32>
          grand.region_result %u : !grand.bool
        } step {
        } do {
          %c = grand.bool_lit false
          grand.if %c {
            grand.break
          } else {
            grand.continue
          }
        }
      }
      %v = grand.load %r : !grand.ref<!grand.int<32>> -> !grand.int<32>
      grand.return(%v : !grand.int<32>)
    })");
}

TEST_F(DialectTest, ShortCircuitAndTernary) {
  expectRoundTrip(R"(
    grand.func @f(%a: !grand.bool) -> !grand.string {
      %0 = grand.logical_and %a {
        %1 = grand.bool_lit true
        grand.region_result %1 : !grand.bool
      }
      %2 = grand.ternary %0 : !grand.string {
        %3 = grand.str_lit "yes"
        grand.region_result %3 : !grand.string
      } else {
        %4 = grand.str_lit "no"
        grand.region_result %4 : !grand.string
      }
      grand.return(%2 : !grand.string)
    })");
}

TEST_F(DialectTest, StringsAndPrint) {
  expectRoundTrip(R"(
    grand.func @f(%b: !grand.bool, %n: !grand.int<32>) {
      %0 = grand.to_string %b {bool_style = "pascal"} : !grand.bool
      %1 = grand.to_string %n : !grand.int<32>
      %2 = grand.str_concat %0, %1
      %3 = grand.str_len %2 : !grand.int<32>
      %4 = grand.to_string %3 : !grand.int<32>
      grand.print(%4) newline
    })");
}

TEST_F(DialectTest, RejectsForWithoutLoop) {
  expectRejected(R"(grand.func @f() { grand.for { %0 = grand.bool_lit true } })",
                 "must end in for_loop");
}

TEST_F(DialectTest, RejectsBreakOutsideLoop) {
  expectRejected(R"(grand.func @f() { grand.break })", "must be inside a loop");
}

TEST_F(DialectTest, RejectsWrongReturnType) {
  expectRejected(R"(
    grand.func @f() -> !grand.int<32> {
      %0 = grand.bool_lit true
      grand.return(%0 : !grand.bool)
    })", "expected");
}

TEST_F(DialectTest, RejectsMissingReturnValue) {
  expectRejected(R"(grand.func @f() -> !grand.bool { grand.return })",
                 "does not match the function's return type");
}

TEST_F(DialectTest, RejectsBoolToStringWithoutStyle) {
  expectRejected(R"(
    grand.func @f(%b: !grand.bool) {
      %0 = grand.to_string %b : !grand.bool
    })", "requires bool_style");
}

TEST_F(DialectTest, RejectsStringOrderingViaCmp) {
  expectRejected(R"(
    grand.func @f(%a: !grand.string, %b: !grand.string) {
      %0 = grand.cmp "eq" %a, %b : !grand.string
    })", "str_eq");
}

TEST_F(DialectTest, RejectsNonBooleanLoopCondition) {
  expectRejected(R"(
    grand.func @f() {
      grand.while {
        %0 = grand.int_lit 1 : !grand.int<32>
        grand.region_result %0 : !grand.int<32>
      } do {
      }
    })", "cond region must produce");
}

TEST_F(DialectTest, RejectsLogicalWithoutResult) {
  expectRejected(R"(
    grand.func @f(%a: !grand.bool) {
      %0 = grand.logical_or %a {
      }
    })", "must end in region_result");
}

// A class whose method reads a field of another object of the class.
static const char *kCounterClass = R"(
    grand.class @Counter {
      grand.field @count : !grand.int<32> {
      }
      grand.func @__ctor(%arg0: !grand.int<32>) attributes {ctor} {
        %0 = grand.var "start" param init %arg0 : !grand.int<32> : !grand.ref<!grand.int<32>>
        %1 = grand.this : !grand.class<@Counter>
        %2 = grand.field_ref %1, @count : !grand.class<@Counter> -> !grand.ref<!grand.int<32>>
        %3 = grand.load %0 : !grand.ref<!grand.int<32>> -> !grand.int<32>
        %4 = grand.store %3 to %2 : !grand.ref<!grand.int<32>> -> !grand.int<32>
      }
      grand.func @get() -> !grand.int<32> {
        %0 = grand.this : !grand.class<@Counter>
        %1 = grand.field_ref %0, @count : !grand.class<@Counter> -> !grand.ref<!grand.int<32>>
        %2 = grand.load %1 : !grand.ref<!grand.int<32>> -> !grand.int<32>
        grand.return(%2 : !grand.int<32>)
      }
    })";

TEST_F(DialectTest, ClassesAndObjects) {
  expectRoundTrip(std::string(kCounterClass) + R"(
    grand.func @f() -> !grand.int<32> {
      %0 = grand.int_lit 3 : !grand.int<32>
      %1 = grand.new(%0) ctor @__ctor : (!grand.int<32>) -> !grand.class<@Counter>
      %2 = grand.null : !grand.class<@Counter>
      %3 = grand.cmp "ne" %1, %2 : !grand.class<@Counter>
      %4 = grand.null : !grand.class<@Counter>
      %5 = grand.method_call %4, @get() : !grand.class<@Counter>, () -> !grand.int<32>
      grand.return(%5 : !grand.int<32>)
    })");
}

TEST_F(DialectTest, RejectsThisOutsideAClass) {
  expectRejected(std::string(kCounterClass) + R"(
    grand.func @f() {
      %0 = grand.this : !grand.class<@Counter>
    })", "must be inside a method");
}

TEST_F(DialectTest, RejectsUnknownField) {
  expectRejected(std::string(kCounterClass) + R"(
    grand.func @f() {
      %0 = grand.null : !grand.class<@Counter>
      %1 = grand.field_ref %0, @total : !grand.class<@Counter> -> !grand.ref<!grand.int<32>>
    })", "has no field 'total'");
}

TEST_F(DialectTest, RejectsNewWithWrongArguments) {
  expectRejected(std::string(kCounterClass) + R"(
    grand.func @f() {
      %0 = grand.bool_lit true
      %1 = grand.new(%0) ctor @__ctor : (!grand.bool) -> !grand.class<@Counter>
    })", "argument types do not match");
  expectRejected(std::string(kCounterClass) + R"(
    grand.func @f() {
      %1 = grand.new() : () -> !grand.class<@Counter>
    })", "must name one of the class's constructors");
}

TEST_F(DialectTest, RejectsUntypedNullAndObjectOrdering) {
  expectRejected(R"(
    grand.func @f() {
      %0 = grand.null : !grand.null
    })", "never determined");
  expectRejected(std::string(kCounterClass) + R"(
    grand.func @f() {
      %0 = grand.null : !grand.class<@Counter>
      %1 = grand.null : !grand.class<@Counter>
      %2 = grand.cmp "lt" %0, %1 : !grand.class<@Counter>
    })", "objects support only eq and ne");
}

TEST_F(DialectTest, StaticMembersAndAccess) {
  expectRoundTrip(R"(
    grand.class @Counter {
      grand.global @made : !grand.int<32> {
      } {access = "private"}
      grand.func @make() -> !grand.class<@Counter> attributes {is_static} {
        %0 = grand.global_ref @Counter::@made : !grand.ref<!grand.int<32>>
        %1 = grand.incdec %0 1 : !grand.ref<!grand.int<32>> -> !grand.int<32>
        %2 = grand.new() : () -> !grand.class<@Counter>
        grand.return(%2 : !grand.class<@Counter>)
      }
    }
    grand.func @f() -> !grand.class<@Counter> {
      %0 = grand.call @Counter::@make() : () -> !grand.class<@Counter>
      grand.return(%0 : !grand.class<@Counter>)
    })");
}

TEST_F(DialectTest, RejectsThisInStaticMethod) {
  expectRejected(R"(
    grand.class @A {
      grand.func @f() attributes {is_static} {
        %0 = grand.this : !grand.class<@A>
      }
    })", "must be inside a method");
}

TEST_F(DialectTest, RejectsBadAccess) {
  expectRejected(R"(
    grand.class @A {
      grand.field @x : !grand.int<32> {
      } {access = "internal"}
    })", "access must be private or protected");
  expectRejected(R"(
    grand.func @f() attributes {access = "private"} {
      %0 = grand.int_lit 1 : !grand.int<32>
    })", "only class members have an access level");
}

static const char *kHierarchy = R"(
    grand.class abstract @Animal {
      grand.func @__ctor() attributes {ctor} {
        %0 = grand.int_lit 0 : !grand.int<32>
      }
      grand.func @sound() -> !grand.string attributes {is_abstract}
      grand.func @name() -> !grand.string {
        %0 = grand.str_lit "animal"
        grand.return(%0 : !grand.string)
      }
    }
    grand.class @Dog extends @Animal {
      grand.func @__ctor() attributes {ctor} {
        grand.super_init() ctor @__ctor
      }
      grand.func @sound() -> !grand.string {
        %0 = grand.super_call @Animal::@name() : () -> !grand.string
        grand.return(%0 : !grand.string)
      }
    }
    grand.class @Cat {
    })";

TEST_F(DialectTest, Inheritance) {
  expectRoundTrip(std::string(kHierarchy) + R"(
    grand.func @f() -> !grand.bool {
      %0 = grand.new() ctor @__ctor : () -> !grand.class<@Dog>
      %1 = grand.upcast %0 : !grand.class<@Dog> -> !grand.class<@Animal>
      %2 = grand.instance_of %1, @Dog : !grand.class<@Animal>
      %3 = grand.null : !grand.class<@Animal>
      %4 = grand.downcast %3 : !grand.class<@Animal> -> !grand.class<@Dog>
      grand.return(%2 : !grand.bool)
    })");
}

TEST_F(DialectTest, RejectsCastsBetweenUnrelatedClasses) {
  expectRejected(std::string(kHierarchy) + R"(
    grand.func @f() {
      %0 = grand.null : !grand.class<@Cat>
      %1 = grand.upcast %0 : !grand.class<@Cat> -> !grand.class<@Animal>
    })", "result must be a base class");
  expectRejected(std::string(kHierarchy) + R"(
    grand.func @f() {
      %0 = grand.null : !grand.class<@Dog>
      %1 = grand.downcast %0 : !grand.class<@Dog> -> !grand.class<@Animal>
    })", "result must derive from");
}

TEST_F(DialectTest, RejectsNewOfAbstractClass) {
  expectRejected(std::string(kHierarchy) + R"(
    grand.func @f() {
      %0 = grand.new() ctor @__ctor : () -> !grand.class<@Animal>
    })", "abstract class");
}

TEST_F(DialectTest, RejectsInheritanceCycle) {
  expectRejected(R"(
    grand.class @A extends @B {
    }
    grand.class @B extends @A {
    })", "inheritance cycle");
}

TEST_F(DialectTest, DynamicValues) {
  expectRoundTrip(R"(
    grand.func @f(%a: !grand.any) -> !grand.any {
      %ra = grand.var "a" param init %a : !grand.any : !grand.ref<!grand.any>
      %0 = grand.load %ra : !grand.ref<!grand.any> -> !grand.any
      %1 = grand.int_lit 1 : !grand.int<32>
      %2 = grand.to_dynamic %1 : !grand.int<32>
      %3 = grand.dyn_binary "add" %0, %2 : !grand.any
      %4 = grand.dyn_binary "lt" %3, %2 : !grand.bool
      %5 = grand.dyn_truthy %3
      %6 = grand.from_dynamic %3 : !grand.int<32>
      %7 = grand.null : !grand.any
      %8 = grand.dyn_field_ref %0, "x" : !grand.ref<!grand.any>
      %9 = grand.dyn_call %0, "m"(%7) : !grand.any
      grand.return(%3 : !grand.any)
    })");
}

TEST_F(DialectTest, RejectsMisusedDynamicOps) {
  expectRejected(R"(
    grand.func @f(%a: !grand.any) {
      %0 = grand.dyn_binary "lt" %a, %a : !grand.any
    })", "comparisons produce bool");
  expectRejected(R"(
    grand.func @f(%a: !grand.any) {
      %0 = grand.dyn_binary "pow" %a, %a : !grand.any
    })", "unknown kind");
  expectRejected(R"(
    grand.func @f(%a: !grand.any) {
      %0 = grand.to_dynamic %a : !grand.any
    })", "operand must be int, bool, string or an object");
  expectRejected(R"(
    grand.func @f(%a: !grand.any) {
      %0 = grand.cmp "eq" %a, %a : !grand.any
    })", "compared with dyn_binary");
}

TEST_F(DialectTest, Unions) {
  expectRoundTrip(R"(
    grand.func @f(%u: !grand.union<[!grand.int<32>, !grand.string]>) -> !grand.bool {
      %0 = grand.union_is %u, !grand.int<32> : !grand.union<[!grand.int<32>, !grand.string]>
      %1 = grand.union_get %u : !grand.union<[!grand.int<32>, !grand.string]> -> !grand.string
      %2 = grand.union_wrap %1 : !grand.string -> !grand.union<[!grand.int<32>, !grand.string]>
      grand.return(%0 : !grand.bool)
    })");
}

TEST_F(DialectTest, UnionAlternativesAreCanonical) {
  mlir::Type intType = grand::IntType::get(&ctx, 32);
  mlir::Type stringType = grand::StringType::get(&ctx);
  mlir::Type boolType = grand::BoolType::get(&ctx);
  auto a = grand::UnionType::get(&ctx, {stringType, intType, stringType});
  auto b = grand::UnionType::get(&ctx, {intType, stringType});
  EXPECT_EQ(a, b);
  EXPECT_TRUE(a.contains(intType));
  EXPECT_FALSE(a.contains(boolType));
  // Parsing goes through the same builder, so the alternatives are sorted.
  auto parsed = parse(R"(
    grand.func @f(%u: !grand.union<[!grand.string, !grand.int<32>, !grand.string]>) {
    })");
  ASSERT_TRUE(parsed) << lastError;
  EXPECT_NE(print(*parsed).find("!grand.union<[!grand.int<32>, !grand.string]>"),
            std::string::npos)
      << print(*parsed);
  expectRejected(R"(
    grand.func @f(%u: !grand.union<[!grand.int<32>]>) {
    })", "at least two alternatives");
  expectRoundTrip(R"(
    grand.func @f(%u: !grand.union<[!grand.null]>, %v: !grand.union<[!grand.null, !grand.int<32>]>) {
      %0 = grand.union_is %v, !grand.null : !grand.union<[!grand.null, !grand.int<32>]>
      %1 = grand.null : !grand.union<[!grand.null, !grand.int<32>]>
    })");
  expectRejected(R"(
    grand.func @f(%u: !grand.union<[!grand.int<32>, !grand.string]>) {
      %0 = grand.union_get %u : !grand.union<[!grand.int<32>, !grand.string]> -> !grand.bool
    })", "not an alternative");
}

// A bare return or print may be followed by unreachable code, which the
// importers produce; its first token must not read as their operand.
TEST_F(DialectTest, CodeAfterBareReturnAndPrintRoundTrips) {
  expectRoundTrip(R"(
    grand.func @f() {
      grand.print
      %0 = grand.str_lit "after print"
      grand.print(%0) newline
      grand.return
      %1 = grand.str_lit "dead"
      grand.print(%1) newline
    })");
}

} // namespace
