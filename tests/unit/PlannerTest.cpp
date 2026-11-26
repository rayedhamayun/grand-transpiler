// The planner on its own, with lowerings that only exist in these tests.

#include "grand/Core/Transpiler.h"
#include "grand/Dialect/GrandDialect.h"
#include "grand/Features/Lowering.h"

#include "mlir/IR/Builders.h"
#include "mlir/IR/BuiltinOps.h"
#include "mlir/IR/MLIRContext.h"

#include <gtest/gtest.h>

using namespace grand;

namespace {

const Feature A = Feature::DynamicType;
const Feature B = Feature::UnionTypes;
const Feature C = Feature::FunctionOverloads;

Lowering fake(const std::string &name, FeatureSet removes, FeatureSet adds, unsigned cost) {
  Lowering lowering;
  lowering.name = name;
  lowering.removes = removes;
  lowering.mayAdd = adds;
  lowering.cost = cost;
  lowering.run = [](mlir::ModuleOp, const LoweringContext &, Diagnostics &) {
    return mlir::success();
  };
  return lowering;
}

std::vector<std::string> names(const std::optional<std::vector<const Lowering *>> &plan) {
  std::vector<std::string> out;
  if (plan)
    for (const Lowering *lowering : *plan)
      out.push_back(lowering->name);
  return out;
}

TEST(Planner, NothingToDoWhenEverythingIsSupported) {
  Lowering remove = fake("remove-a", {A}, {}, 1);
  auto plan = planLowerings({A}, {A}, {&remove});
  ASSERT_TRUE(plan);
  EXPECT_TRUE(plan->empty());
}

TEST(Planner, ChoosesTheCheapestPath) {
  Lowering cheap = fake("cheap", {A}, {}, 1);
  Lowering dear = fake("dear", {A}, {}, 5);
  EXPECT_EQ(names(planLowerings({A}, {}, {&dear, &cheap})), std::vector<std::string>{"cheap"});
}

TEST(Planner, FollowsLoweringsThatAddFeatures) {
  // A -> B -> nothing, since the target supports neither.
  Lowering toB = fake("a-to-b", {A}, {B}, 1);
  Lowering removeB = fake("remove-b", {B}, {}, 1);
  EXPECT_EQ(names(planLowerings({A}, {}, {&removeB, &toB})),
            (std::vector<std::string>{"a-to-b", "remove-b"}));
  // A target that supports B stops after the first step.
  EXPECT_EQ(names(planLowerings({A}, {B}, {&removeB, &toB})),
            std::vector<std::string>{"a-to-b"});
}

TEST(Planner, AvoidsAddingUnremovableFeatures) {
  Lowering toC = fake("a-to-c", {A}, {C}, 1);
  Lowering direct = fake("remove-a", {A}, {}, 10);
  EXPECT_EQ(names(planLowerings({A}, {}, {&toC, &direct})),
            std::vector<std::string>{"remove-a"});
}

TEST(Planner, BannedLoweringsAreSkipped) {
  Lowering first = fake("first", {A}, {}, 1);
  Lowering second = fake("second", {A}, {}, 2);
  std::set<const Lowering *> banned = {&first};
  EXPECT_EQ(names(planLowerings({A}, {}, {&first, &second}, banned)),
            std::vector<std::string>{"second"});
}

TEST(Planner, NoPathAndCyclesEnd) {
  Lowering toB = fake("a-to-b", {A}, {B}, 1);
  Lowering toA = fake("b-to-a", {B}, {A}, 1);
  EXPECT_FALSE(planLowerings({A}, {}, {&toB, &toA}));
  EXPECT_FALSE(planLowerings({A, C}, {}, {&toB}));
}

class PlannerModule : public ::testing::Test {
protected:
  PlannerModule() : builder(&context) {
    registerGrandDialect(context);
    module = mlir::ModuleOp::create(mlir::UnknownLoc::get(&context));
    builder.setInsertionPointToEnd(module.getBody());
  }
  ~PlannerModule() override { module.erase(); }

  void addGlobal(mlir::Type type) {
    GlobalOp::create(builder, module.getLoc(), "g", type, false, mlir::StringAttr());
  }

  mlir::MLIRContext context;
  mlir::OpBuilder builder;
  mlir::ModuleOp module;
};

TEST_F(PlannerModule, InapplicableLoweringFallsBackToAnother) {
  addGlobal(UnionType::get(&context, {IntType::get(&context, 32), StringType::get(&context)}));

  Lowering refuses = fake("refuses", {B}, {}, 1);
  refuses.run = [](mlir::ModuleOp, const LoweringContext &, Diagnostics &) {
    return mlir::failure();
  };
  Lowering works = fake("works", {B}, {}, 2);
  works.run = [](mlir::ModuleOp m, const LoweringContext &, Diagnostics &) {
    for (auto global : llvm::make_early_inc_range(m.getOps<GlobalOp>()))
      global.erase();
    return mlir::success();
  };

  TargetProfile target;
  Diagnostics diagnostics;
  PlanTrace trace;
  std::vector<const Lowering *> lowerings = {&refuses, &works};
  EXPECT_TRUE(lowerUnsupportedFeatures(module, target, diagnostics, &trace, lowerings));
  EXPECT_FALSE(diagnostics.hasErrors());
  ASSERT_EQ(trace.steps.size(), 1u);
  EXPECT_EQ(trace.steps[0].lowering, "works");
  EXPECT_TRUE(module.getOps<GlobalOp>().empty());
}

TEST_F(PlannerModule, ReportsFeaturesNoLoweringRemoves) {
  addGlobal(AnyType::get(&context));
  TargetProfile target;
  Diagnostics diagnostics;
  EXPECT_FALSE(lowerUnsupportedFeatures(module, target, diagnostics, nullptr, {}));
  ASSERT_TRUE(diagnostics.hasErrors());
  EXPECT_NE(diagnostics.all().front().message.find("does not support values whose type"),
            std::string::npos);
}

TEST_F(PlannerModule, LoweringThatLeavesItsFeatureIsAnError) {
  addGlobal(AnyType::get(&context));
  Lowering noop = fake("noop", {A}, {}, 1);
  TargetProfile target;
  Diagnostics diagnostics;
  std::vector<const Lowering *> lowerings = {&noop};
  EXPECT_FALSE(lowerUnsupportedFeatures(module, target, diagnostics, nullptr, lowerings));
  EXPECT_NE(diagnostics.all().front().message.find("left dynamic-type behind"),
            std::string::npos);
}

} // namespace
