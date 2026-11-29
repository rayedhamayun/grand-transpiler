#include "grand/Core/Transpiler.h"
#include "grand/Features/Lowering.h"

#include "mlir/Parser/Parser.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

using namespace grand;

namespace {

struct Result {
  std::string output;
  Diagnostics diagnostics;

  bool hasMessage(const std::string &text) const {
    for (const Diagnostic &diagnostic : diagnostics.all())
      if (diagnostic.message.find(text) != std::string::npos)
        return true;
    return false;
  }
};

Result translate(const std::string &from, const std::string &to, const std::string &source) {
  TranspileRequest request;
  request.source = source;
  request.fileName = "input";
  request.from = findLanguage(from);
  request.to = findLanguage(to);
  request.options.className = "Prog";
  Result result;
  result.output = transpile(request, result.diagnostics);
  return result;
}

#define EXPECT_CONTAINS(haystack, needle) EXPECT_NE((haystack).find(needle), std::string::npos) << (haystack)
#define EXPECT_LACKS(haystack, needle) EXPECT_EQ((haystack).find(needle), std::string::npos) << (haystack)

void expectError(const std::string &from, const std::string &source, const std::string &message) {
  Result result = translate(from, "java", source);
  EXPECT_TRUE(result.diagnostics.hasErrors()) << source;
  EXPECT_TRUE(result.hasMessage(message)) << source;
}

TEST(Registry, FindsLanguagesByNameAndExtension) {
  EXPECT_EQ(findLanguage("typescript"), findLanguageByExtension("ts"));
  EXPECT_EQ(findLanguage("cs"), findLanguage("csharp"));
  EXPECT_EQ(findLanguage("cobol"), nullptr);
}

TEST(Program, JavaCompactSourceFile) {
  Result r = translate("java", "typescript", R"(
    int counter = 1;
    int next() { return ++counter; }
    void main() { IO.println(next()); }
  )");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "export let counter = 1;");
  EXPECT_CONTAINS(r.output, "export function next(): number {");
  EXPECT_CONTAINS(r.output, "console.log(next());");
}

TEST(Program, CSharpTopLevelStatementsBecomeMain) {
  Result r = translate("csharp", "java", R"(
    using System;
    int total = 2;
    int twice() { return total * 2; }
    Console.WriteLine(twice());
  )");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "public static int total = 2;");
  EXPECT_CONTAINS(r.output, "public static void main(String[] args) {");
  EXPECT_TRUE(r.hasMessage("a driver must call"));
}

TEST(Program, DeclarationsOnlyNeedNoMain) {
  Result r = translate("typescript", "java", R"(
    const LIMIT = 3;
    let value = LIMIT + 1;
    export function get(): number { return value; }
  )");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_LACKS(r.output, "main");
  EXPECT_CONTAINS(r.output, "public static final int LIMIT = 3;");
  EXPECT_CONTAINS(r.output, "public static int value = LIMIT + 1;");
}

TEST(Program, GlobalAfterStatementsIsAssignedInOrder) {
  Result r = translate("typescript", "java", R"(
    let a = 1;
    console.log(a);
    let b = a + 1;
    function f(): number { return b; }
  )");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "public static int b = 0;");
  EXPECT_CONTAINS(r.output, "b = a + 1;");
}

TEST(Program, JavaThisAndClassQualifiedMembers) {
  Result r = translate("java", "csharp", R"(
    public class Main {
      int n = 1;
      int get() { return this.n + Main.n; }
    }
  )");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "return n + n;");
}

TEST(Semantics, DivisionTruncatesInTypeScript) {
  Result r = translate("java", "typescript", R"(class P { static int f(int a, int b) {
    a /= b;
    a >>>= 1;
    return a / (b * 2) + (a >>> 2);
  } })");
  EXPECT_CONTAINS(r.output, "a = Math.trunc(a / b);");
  EXPECT_CONTAINS(r.output, "a = (a >>> 1) | 0;");
  EXPECT_CONTAINS(r.output, "return Math.trunc(a / (b * 2)) + ((a >>> 2) | 0);");
  EXPECT_TRUE(r.hasMessage("assumes no 32-bit overflow"));
}

TEST(Semantics, TypeScriptDivisionMapsBack) {
  Result r = translate("typescript", "java", R"(
    export function f(a: number, b: number): number { return Math.trunc(a / b) + ((a >>> b) | 0); }
    export function g(a: number): number { return a / 2; }
  )");
  EXPECT_CONTAINS(r.output, "return a / b + (a >>> b);");
  EXPECT_CONTAINS(r.output, "return a / 2;");
  EXPECT_TRUE(r.hasMessage("assumed to divide exactly"));
}

TEST(Semantics, TruthinessBecomesExplicit) {
  Result r = translate("typescript", "java", R"(
    export function f(n: number, s: string): boolean {
      if (n && s) { return true; }
      return !n;
    }
  )");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "if (n != 0 && !s.equals(\"\")) {");
  EXPECT_CONTAINS(r.output, "return !(n != 0);");
}

TEST(Semantics, BoolTextKeepsSourceBehaviour) {
  Result r = translate("csharp", "java", R"(class P { static void f(bool b) {
    Console.WriteLine(b);
    Console.WriteLine("v=" + b);
  } })");
  EXPECT_CONTAINS(r.output, "System.out.println(b ? \"True\" : \"False\");");
  EXPECT_CONTAINS(r.output, "\"v=\" + (b ? \"True\" : \"False\")");

  Result back = translate("java", "csharp", R"(class P { static void f(boolean b) {
    System.out.println(b);
  } })");
  EXPECT_CONTAINS(back.output, "Console.WriteLine(b ? \"true\" : \"false\");");
}

TEST(Semantics, AdjacentInterpolationsStayStrings) {
  Result r = translate("typescript", "java", R"(
    export function f(a: number, b: number): string { return `${a}${b}`; }
  )");
  EXPECT_CONTAINS(r.output, "String.valueOf(a) + String.valueOf(b)");
}

TEST(Semantics, ConsoleLogJoinsArguments) {
  Result r = translate("typescript", "java", R"(console.log("a", 1);)");
  EXPECT_CONTAINS(r.output, "System.out.println(\"a\" + \" \" + 1);");
}

TEST(Semantics, JavaStringIdentityWarns) {
  Result r = translate("java", "csharp", R"(class P { static boolean f(String a, String b) {
    return a == b;
  } })");
  EXPECT_CONTAINS(r.output, "return a == b;");
  EXPECT_TRUE(r.hasMessage("compares references"));
}

TEST(Legalize, RemovesUnreachableCode) {
  Result r = translate("typescript", "java", R"(
    export function f(n: number): number {
      if (n > 0) { return 1; } else { return 2; }
      console.log("never");
    }
  )");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_LACKS(r.output, "never");
}

TEST(Legalize, DropsDiscardedExpressionsButKeepsEffects) {
  Result r = translate("typescript", "java", R"(
    function g(): number { return 1; }
    export function f(a: number): void {
      a + 1;
      g() + 2;
    }
  )");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_LACKS(r.output, "a + 1");
  EXPECT_CONTAINS(r.output, "g();");
}

TEST(Legalize, RenamesShadowedLocals) {
  Result r = translate("typescript", "java", R"(
    export function f(): number {
      const x = 1;
      { const x = 2; console.log(x); }
      return x;
    }
  )");
  EXPECT_CONTAINS(r.output, "int x_2 = 2;");
  EXPECT_CONTAINS(r.output, "System.out.println(x_2);");
  EXPECT_CONTAINS(r.output, "return x;");
}

TEST(Legalize, RenamesInnerNameReusedByLaterOuterDeclaration) {
  Result r = translate("typescript", "csharp", R"(
    export function f(a: number): void {
      if (a > 0) { const x = 1; console.log(x); }
      const x = 2;
      console.log(x);
    }
  )");
  EXPECT_CONTAINS(r.output, "int x_2 = 1;");
  EXPECT_CONTAINS(r.output, "int x = 2;");
}

TEST(Legalize, EscapesReservedWordsPerTarget) {
  Result r = translate("java", "csharp", R"(class P { static int object(int string) {
    return string;
  } })");
  EXPECT_CONTAINS(r.output, "public static int @object(int @string)");
  EXPECT_TRUE(r.hasMessage("is emitted as '@object'"));

  Result ts = translate("csharp", "typescript", R"(class P { static int @var(int @object) {
    return @object;
  } })");
  EXPECT_CONTAINS(ts.output, "export function var_(object: number): number {");
}

TEST(Legalize, SplitsOverloadsForTypeScript) {
  Result r = translate("java", "typescript", R"(class P {
    static int f(int a) { return a; }
    static String f(String a) { return a; }
    static void g() { f(1); f("x"); }
  })");
  EXPECT_CONTAINS(r.output, "export function fString(a: string): string {");
  EXPECT_CONTAINS(r.output, "fString(\"x\");");
  EXPECT_TRUE(r.hasMessage("'f' is emitted as 'fString'"));
}

TEST(Types, TypeScriptReturnTypeIsInferredThroughCalls) {
  Result r = translate("typescript", "java", R"(
    function a() { return b() + "!"; }
    function b() { return "hi"; }
  )");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "public static String a() {");
  EXPECT_CONTAINS(r.output, "public static String b() {");
}

TEST(Types, VarIsInferred) {
  Result r = translate("java", "csharp",
                       R"(class P { static void f() { var s = "x"; var n = 1; } })");
  EXPECT_CONTAINS(r.output, "string s = \"x\";");
  EXPECT_CONTAINS(r.output, "int n = 1;");
}

TEST(Errors, ReportedWithLocation) {
  Result r = translate("java", "csharp", "class P {\n  long x = 1;\n}\n");
  ASSERT_TRUE(r.diagnostics.hasErrors());
  EXPECT_EQ(r.diagnostics.all()[0].line, 2u);
  EXPECT_EQ(r.diagnostics.all()[0].format("A.java").rfind("A.java:2:", 0), 0u);
}

TEST(Classes, ObjectsTranslateToEveryLanguage) {
  const char *source = R"(
    class Box {
      int value;
      Box next = null;
      Box(int value) { this.value = value; }
      int twice() { return value * 2; }
    }
    class P { static int f() { Box b = new Box(4); return b.twice() + (b.next == null ? 1 : 0); } }
  )";
  Result ts = translate("java", "typescript", source);
  ASSERT_FALSE(ts.diagnostics.hasErrors());
  EXPECT_CONTAINS(ts.output, "export class Box {");
  EXPECT_CONTAINS(ts.output, "value: number = 0;");
  EXPECT_CONTAINS(ts.output, "next: Box | null = null;");
  EXPECT_CONTAINS(ts.output, "constructor(value: number) {");
  EXPECT_CONTAINS(ts.output, "return this.value * 2;");
  EXPECT_CONTAINS(ts.output, "b.next === null");

  Result cs = translate("java", "csharp", source);
  ASSERT_FALSE(cs.diagnostics.hasErrors());
  EXPECT_CONTAINS(cs.output, "public class Box\n{");
  EXPECT_CONTAINS(cs.output, "public int value;");
  EXPECT_CONTAINS(cs.output, "public Box(int value)");
}

TEST(Classes, BareNamesMeanMembersOnlyInJavaAndCSharp) {
  Result r = translate("csharp", "typescript", R"(
    class C { int n; public C() { n = 1; } public int Get() { return Twice(n); }
              int Twice(int v) { return v * 2; } }
    class P { static int F() { return new C().Get(); } }
  )");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "this.n = 1;");
  EXPECT_CONTAINS(r.output, "return this.Twice(this.n);");

  // In TypeScript a bare name is never a field.
  expectError("typescript", "class C { n = 1; get2(): number { return n; } }",
              "unknown identifier 'n'");
}

TEST(Classes, TypeScriptTruthinessOfObjects) {
  Result r = translate("typescript", "java", R"(
    class N { next: N | null = null; }
    function len(n: N | null): number { let k = 0; while (n) { k++; n = n.next; } return k; }
  )");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "while (n != null) {");
}

TEST(Classes, MemberNamesAreLegalised) {
  // Java lets a field and a method share a name; C# does not.
  Result r = translate("java", "csharp", R"(
    class A { int size; A() { size = 3; } int size() { return size; } }
    class P { static int f() { return new A().size(); } }
  )");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "public int size_2()");
  EXPECT_CONTAINS(r.output, "new A().size_2()");
  EXPECT_TRUE(r.hasMessage("'A.size' is emitted as 'size_2'"));

  Result java = translate("java", "java", R"(
    class A { int size; A() { size = 3; } int size() { return size; } }
    class P { static int f() { return new A().size(); } }
  )");
  EXPECT_CONTAINS(java.output, "public int size()");

  // A class named like the class that wraps the program becomes part of it.
  Result wrapped = translate("java", "csharp", R"(
    class Prog { int x; Prog() {} }
    class P { static int f() { return new Prog().x; } }
  )");
  ASSERT_FALSE(wrapped.diagnostics.hasErrors());
  EXPECT_CONTAINS(wrapped.output, "public class Prog\n{\n    public int x;");
  EXPECT_CONTAINS(wrapped.output, "public Prog()");
  EXPECT_CONTAINS(wrapped.output, "public static int f()");
  EXPECT_LACKS(wrapped.output, "Prog_2");

  // Another class of that name is renamed.
  Result renamed = translate("typescript", "java", R"(
    class Prog { x = 1; }
    function f(): number { return new Prog().x; }
  )");
  ASSERT_FALSE(renamed.diagnostics.hasErrors());
  EXPECT_CONTAINS(renamed.output, "public class Prog {\n    public int x = 1;");
  EXPECT_CONTAINS(renamed.output, "public static int f()");
}

TEST(Statics, StaticMembersOfClassesWithObjects) {
  const char *source = R"(
    class Counter {
      private static int created = 0;
      static final int LIMIT = 2;
      int id;
      Counter() { created++; id = created; }
      static Counter make() { return created < LIMIT ? new Counter() : null; }
      static int count() { return created; }
      int next() { return id + count(); }
    }
    public class P { public static int f() { Counter a = Counter.make(); return a.next() + Counter.LIMIT; } }
  )";
  Result ts = translate("java", "typescript", source);
  ASSERT_FALSE(ts.diagnostics.hasErrors());
  EXPECT_CONTAINS(ts.output, "private static created: number = 0;");
  EXPECT_CONTAINS(ts.output, "static readonly LIMIT: number = 2;");
  EXPECT_CONTAINS(ts.output, "Counter.created++;");
  EXPECT_CONTAINS(ts.output, "static make(): Counter {");
  EXPECT_CONTAINS(ts.output, "return Counter.created < Counter.LIMIT ? new Counter() : null;");
  EXPECT_CONTAINS(ts.output, "return this.id + Counter.count();");
  EXPECT_CONTAINS(ts.output, "const a = Counter.make();");

  Result cs = translate("java", "csharp", source);
  ASSERT_FALSE(cs.diagnostics.hasErrors());
  EXPECT_CONTAINS(cs.output, "private static int created = 0;");
  EXPECT_CONTAINS(cs.output, "public const int LIMIT = 2;");
  EXPECT_CONTAINS(cs.output, "public static Counter make()");

  Result back = translate("typescript", "java", ts.output);
  ASSERT_FALSE(back.diagnostics.hasErrors());
  EXPECT_CONTAINS(back.output, "private static int created = 0;");
}

TEST(Statics, StaticContextsHaveNoObject) {
  expectError("java", "class A { int x; A() {} static int f() { return x; } } public class P {}",
              "instance field 'x' cannot be used in a static method");
  expectError("java", "class A { A() {} static A f() { return this; } } public class P {}",
              "'this' cannot be used in a static method");
  expectError("java", "class A { A() {} void g() {} static void f() { g(); } } public class P {}",
              "cannot be called from a static method");
  expectError("java", "class A { A() {} static void s() {} void g() { new A().s(); } } public class P {}",
              "must be called through its class");
  expectError("java", "class A { A() {} void g() {} } class P { static void f() { A.g(); } }",
              "is not static");
  expectError("typescript", "class A { static n = 1; static f(): number { return this.n; } }",
              "'this' cannot be used in a static method");
}

TEST(Statics, ProgramClassWithObjects) {
  // `run` stays a module function even though its class has objects.
  const char *source = R"(
    public class Prog {
      int value;
      Prog(int value) { this.value = value; }
      int twice() { return value * 2; }
      static int base = 10;
      public static int run() { return new Prog(base).twice(); }
    }
  )";
  Result ts = translate("java", "typescript", source);
  ASSERT_FALSE(ts.diagnostics.hasErrors());
  EXPECT_CONTAINS(ts.output, "export class Prog {");
  EXPECT_CONTAINS(ts.output, "export let base = 10;");
  EXPECT_CONTAINS(ts.output, "export function run(): number {");
  EXPECT_CONTAINS(ts.output, "return new Prog(base).twice();");

  Result java = translate("java", "java", source);
  ASSERT_FALSE(java.diagnostics.hasErrors());
  EXPECT_CONTAINS(java.output, "public class Prog {");
  EXPECT_CONTAINS(java.output, "public Prog(int value)");
  EXPECT_CONTAINS(java.output, "public static int run()");
  EXPECT_LACKS(java.output, "class Prog_2");
}

TEST(Access, PrivateAndProtectedCarryOver) {
  Result r = translate("csharp", "typescript", R"(
    class A { int hidden; protected int shared; public int open;
              public A() {} private int Peek() { return hidden; } }
  )");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "private hidden: number = 0;");
  EXPECT_CONTAINS(r.output, "protected shared: number = 0;");
  EXPECT_CONTAINS(r.output, "    open: number = 0;");
  EXPECT_CONTAINS(r.output, "private Peek(): number {");

  // Java's protected also grants package access, so it becomes public.
  Result java = translate("java", "csharp", R"(
    class A { private int a; protected int b; int c; A() {} }
  )");
  ASSERT_FALSE(java.diagnostics.hasErrors());
  EXPECT_CONTAINS(java.output, "private int a;");
  EXPECT_CONTAINS(java.output, "public int b;");
  EXPECT_CONTAINS(java.output, "public int c;");
}

TEST(Properties, AutoPropertiesBecomeFields) {
  Result r = translate("csharp", "java", R"(
    class A {
      public int Count { get; set; } = 3;
      public string Name { get; }
      public static int Made { get; private set; }
      public A(string name) { Name = name; Made++; }
    }
    public class P {}
  )");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "public int Count = 3;");
  EXPECT_CONTAINS(r.output, "public final String Name;");
  EXPECT_CONTAINS(r.output, "public static int Made = 0;");
  EXPECT_CONTAINS(r.output, "A.Made++;");
  expectError("csharp", "class A { public int X { get { return 1; } } public A() {} }",
              "properties with bodies");
}

TEST(Classes, NullNeedsAKnownClass) {
  expectError("typescript", "let x = null;", "from null");
  expectError("java", "class A { A() {} } class P { static boolean f() { return null == null; } }",
              "null with null");
  expectError("java", "class A { A() {} } class P { static void f() { int x = null; } }",
              "does not match");
  expectError("java", "class A { A() {} } class P { static void f() { System.out.println(new A()); } }",
              "no portable string form");
}

TEST(Classes, UnhandledCasesAreErrors) {
  expectError("java", "interface I {}", "interfaces");
  expectError("java", "class A { A() {} } class B implements I { B() {} }", "interfaces");
  expectError("java", "class A { A() { this(1); } A(int x) {} }", "constructor chaining");
  expectError("java", "class A { A() {} class B {} }", "nested classes");
  expectError("java", "class A { A() {} } class P { static void f() { A a = new A(1); } }",
              "no constructor of 'A'");
  expectError("java", "class A { A() {} } class P { static void f() { new A().g(); } }",
              "has no method 'g'");
  expectError("csharp", "struct S { public int x; }", "copied by value");
  expectError("csharp", "class A { public A() {} public sealed int F() { return 1; } }",
              "'sealed' methods");
  expectError("csharp", "class A { public A() : this(1) {} public A(int x) {} }",
              "constructor chaining");
  expectError("typescript", "class A { constructor(private x: number) {} }",
              "parameter properties");
  expectError("typescript", "class A { #n = 1; }", "#private");
  expectError("typescript", "class A {} class B implements A {}", "interfaces");

  // TypeScript has one constructor per class.
  Result r = translate("java", "typescript", R"(
    class A { int x; A() {} A(int x) { this.x = x; } }
    class P { static int f() { return new A(2).x; } }
  )");
  EXPECT_TRUE(r.diagnostics.hasErrors());
  EXPECT_TRUE(r.hasMessage("has 2 constructors"));
  Result kept = translate("java", "csharp", R"(
    class A { int x; A() {} A(int x) { this.x = x; } }
    class P { static int f() { return new A(2).x; } }
  )");
  ASSERT_FALSE(kept.diagnostics.hasErrors());
  EXPECT_CONTAINS(kept.output, "public A(int x)");
}

const char *kAnimals = R"(
  abstract class Animal {
    String name;
    Animal(String name) { this.name = name; }
    abstract String sound();
    String speak() { return name + " says " + sound(); }
  }
  class Dog extends Animal {
    Dog(String name) { super(name); }
    String sound() { return "woof"; }
    String speak() { return super.speak() + "!"; }
    void fetch() {}
  }
  class Puppy extends Dog {
    Puppy() { super("pup"); }
    String sound() { return "yip"; }
  }
  public class P {
    static int f(Animal a) {
      if (a instanceof Dog) { ((Dog) a).fetch(); }
      Animal b = new Puppy();
      return a == b ? 1 : 0;
    }
  }
)";

TEST(Inheritance, JavaToCSharpMarksVirtualAndOverride) {
  Result r = translate("java", "csharp", kAnimals);
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "public abstract class Animal");
  EXPECT_CONTAINS(r.output, "public abstract string sound();");
  EXPECT_CONTAINS(r.output, "public virtual string speak()");
  EXPECT_CONTAINS(r.output, "public class Dog : Animal");
  EXPECT_CONTAINS(r.output, "public Dog(string name) : base(name)");
  EXPECT_CONTAINS(r.output, "public override string sound()");
  EXPECT_CONTAINS(r.output, "return base.speak() + \"!\";");
  EXPECT_CONTAINS(r.output, "public Puppy() : base(\"pup\")");
  EXPECT_CONTAINS(r.output, "if (a is Dog)");
  EXPECT_CONTAINS(r.output, "((Dog)a).fetch();");
  // `fetch` is overridden by nothing, so it stays non-virtual.
  EXPECT_CONTAINS(r.output, "public void fetch()");
}

TEST(Inheritance, JavaToTypeScript) {
  Result r = translate("java", "typescript", kAnimals);
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "export abstract class Animal {");
  EXPECT_CONTAINS(r.output, "abstract sound(): string;");
  EXPECT_CONTAINS(r.output, "export class Dog extends Animal {");
  EXPECT_CONTAINS(r.output, "        super(name);");
  EXPECT_CONTAINS(r.output, "override sound(): string {");
  EXPECT_CONTAINS(r.output, "if (a instanceof Dog) {");
  EXPECT_CONTAINS(r.output, "checkedCast(a, Dog).fetch();");
  EXPECT_CONTAINS(r.output, "function checkedCast<T>");
  // Base classes are defined first, since TypeScript evaluates `extends`.
  EXPECT_LT(r.output.find("class Dog"), r.output.find("class Puppy"));
}

TEST(Inheritance, OverridesKeepTheirBaseName) {
  // `size` must be renamed in C#, and the override must follow it.
  Result r = translate("java", "csharp", R"(
    class A { int size; A() {} int size() { return 1; } }
    class B extends A { B() {} int size() { return 2; } }
    public class P { static int f() { A a = new B(); return a.size(); } }
  )");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "public virtual int size_2()");
  EXPECT_CONTAINS(r.output, "public override int size_2()");
}

TEST(Inheritance, CSharpHidingIsAnError) {
  expectError("csharp", R"(
    class A { public A() {} public int F() { return 1; } }
    class B : A { public B() {} public int F() { return 2; } }
  )", "hiding is not supported");
  expectError("csharp", R"(
    class A { public A() {} public int F() { return 1; } }
    class B : A { public B() {} public override int F() { return 2; } }
  )", "not virtual");
}

TEST(Inheritance, RulesAcrossClasses) {
  expectError("java", "class A { int x; A() {} } class B extends A { int x; B() {} }",
              "hides a field");
  expectError("java", "abstract class A { A() {} abstract int f(); } class B extends A { B() {} }",
              "does not implement abstract method 'f'");
  expectError("java", "abstract class A { A() {} } public class P { static void f() { new A(); } }",
              "abstract class");
  expectError("java", "class A { A(int x) {} } class B extends A { }", "needs a constructor");
  expectError("typescript", "class A { constructor(x: number) {} } class B extends A {}",
              "needs a constructor");
  expectError("java", "class A { A() {} } class B { B() {} } public class P { "
                      "static void f(A a) { boolean t = a instanceof B; } }",
              "unrelated classes");
  expectError("typescript", "class A {} class B extends A { constructor() { let x = 1; super(); } }",
              "first statement");
  expectError("java", "class A extends B { A() {} } class B extends A { B() {} }",
              "inheritance cycle");
}

TEST(Inheritance, FieldInitialisationOrderIsWarned) {
  Result r = translate("java", "csharp", R"(
    class A { A() { show(); } void show() {} }
    class B extends A { int x = 5; B() {} void show() { System.out.println(x); } }
  )");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_TRUE(r.hasMessage("run before its base constructor in C#"));
}

TEST(Errors, UnsupportedConstructs) {
  expectError("java", "class A { void f() { int[] x; } }", "unsupported type");
  expectError("java", "class A { void f() { switch (1) { default: break; } } }",
              "unsupported construct");
  expectError("java", "class A { String s; }", "null");
  expectError("java", "class A { void f() { long y = 5L; } }", "unsupported type");
  expectError("java", "class A { public static void main(String[] args) { IO.println(args); } }",
              "unknown identifier 'args'");
  expectError("java", "class A { void f() { System.out.printf(\"x\"); } }",
              "unsupported construct");
  expectError("csharp", "class A { void f() { var s = Console.ReadLine(); } }",
              "unsupported construct");
  expectError("csharp", "class A { void f() { Console.WriteLine(\"{0}\", 1); } }",
              "format strings");
  expectError("typescript", "const f = () => 1;", "unsupported construct");
  expectError("typescript", "function f(): void { function g(): void {} }",
              "unsupported construct");
  expectError("typescript", "function* g(): any { yield 1; }", "unsupported construct");
  expectError("typescript", "let x = 1.5;", "32-bit integer");
  expectError("typescript", "function f(a: number): number { return a || 2; }",
              "non-booleans");
  expectError("typescript", "function f(n: number) { return n > 0 ? 1 + f(n - 1) : 0; }",
              "needs a return type annotation");
  expectError("typescript", "function f(a): void {}", "type annotation");
  expectError("typescript", "if (true) { var x = 1; } console.log(x);", "unknown identifier");
}

TEST(Errors, SyntaxErrors) {
  expectError("java", "class {", "syntax error");
}

TEST(IR, ImportedIRCanBeEmittedLater) {
  Diagnostics diagnostics;
  std::string ir = importToIR("export function f(a: number): number { return a + 1; }", "input",
                              *findLanguage("typescript"), diagnostics);
  ASSERT_FALSE(diagnostics.hasErrors());
  EXPECT_CONTAINS(ir, "grand.func @f");

  EmitOptions options;
  options.className = "Prog";
  std::string java = emitFromIR(ir, *findLanguage("java"), options, diagnostics);
  EXPECT_CONTAINS(java, "public class Prog {");
  EXPECT_CONTAINS(java, "return a + 1;");
}

//===----------------------------------------------------------------------===//
// Features: TypeScript any, C# dynamic, and the planner that removes them
//===----------------------------------------------------------------------===//

TEST(Features, DynamicStaysDynamicWhereSupported) {
  Result cs = translate("typescript", "csharp", R"(
    export function run(): void {
      let x: any = 5;
      x = x + 1;
      console.log(x);
    })");
  ASSERT_FALSE(cs.diagnostics.hasErrors());
  EXPECT_CONTAINS(cs.output, "dynamic x = 5;");
  EXPECT_CONTAINS(cs.output, "x = x + 1;");

  Result ts = translate("csharp", "typescript", R"(class P {
    static void run() { dynamic d = "a"; Console.WriteLine(d + 1); }
  })");
  ASSERT_FALSE(ts.diagnostics.hasErrors());
  EXPECT_CONTAINS(ts.output, "const d: any = \"a\";");
}

TEST(Features, DynamicTypesAreInferredForJava) {
  Result r = translate("typescript", "java", R"(
    function twice(v: any): any { return v * 2; }
    export function run(): void {
      let n: any = 4;
      let s: any = "x";
      console.log(twice(n) + s);
    })");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "public static int twice(int v) {");
  EXPECT_CONTAINS(r.output, "int n = 4;");
  EXPECT_CONTAINS(r.output, "String s = \"x\";");
  EXPECT_LACKS(r.output, "Object");
  EXPECT_TRUE(r.hasMessage("parameter 'v' of 'twice' is declared dynamic and translated as int"));
}

TEST(Features, DynamicObjectsResolveToTheirClass) {
  Result r = translate("typescript", "java", R"(
    class Box {
      size: number = 2;
      grow(by: number): number { this.size += by; return this.size; }
    }
    export function run(): void {
      const b: any = new Box();
      console.log(b.grow(3) + b.size);
    })");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "final Box b = new Box();");
  EXPECT_CONTAINS(r.output, "b.grow(3) + b.size");
}

TEST(Features, CommonBaseClassIsChosen) {
  Result r = translate("typescript", "java", R"(
    class Animal { name(): string { return "animal"; } }
    class Dog extends Animal { override name(): string { return "dog"; } }
    class Cat extends Animal { override name(): string { return "cat"; } }
    export function run(): void {
      let pet: any = new Dog();
      console.log(pet.name());
      pet = new Cat();
      console.log(pet.name());
    })");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "Animal pet = new Dog();");
  EXPECT_CONTAINS(r.output, "pet = new Cat();");
}

TEST(Features, MixedTypesBecomeATaggedClass) {
  PlanTrace trace;
  TranspileRequest request;
  request.source = R"(
    export function run(): void {
      let v: any = 1;
      v = "one";
      console.log(v);
    })";
  request.fileName = "input";
  request.from = findLanguage("typescript");
  request.to = findLanguage("java");
  request.options.className = "Prog";
  request.planTrace = &trace;
  Diagnostics diagnostics;
  std::string output = transpile(request, diagnostics);
  ASSERT_FALSE(diagnostics.hasErrors());
  EXPECT_CONTAINS(output, "class IntOrString {");
  EXPECT_CONTAINS(output, "IntOrString v = IntOrString.ofInt(1);");
  EXPECT_CONTAINS(output, "v.isInt() ? String.valueOf(v.asInt()) : v.asString()");

  std::vector<std::string> steps;
  for (const PlanStep &step : trace.steps)
    steps.push_back(step.lowering);
  EXPECT_NE(std::find(steps.begin(), steps.end(), "infer-dynamic-types"), steps.end());
  EXPECT_NE(std::find(steps.begin(), steps.end(), "union-to-tagged-class"), steps.end());
  EXPECT_TRUE(trace.unsupported.contains(Feature::DynamicType));
}

TEST(Features, TruthinessRemovesDynamicForCSharp) {
  Result r = translate("typescript", "csharp", R"(
    export function run(): void {
      let s: any = "text";
      if (s) { console.log(s); }
    })");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_LACKS(r.output, "dynamic");
  EXPECT_CONTAINS(r.output, "string s = \"text\";");
  EXPECT_CONTAINS(r.output, "if (s != \"\")");
}

TEST(Features, UninferableDynamicValuesAreErrors) {
  Result never = translate("typescript", "java", R"(
    export function run(): void { let x: any; console.log("hi"); })");
  EXPECT_TRUE(never.diagnostics.hasErrors());
  EXPECT_TRUE(never.hasMessage("cannot infer a type for variable 'x'"));

  Result op = translate("typescript", "java", R"(
    export function run(): void { let x: any = 1; console.log(x & 2); })");
  EXPECT_TRUE(op.hasMessage("operator '&' is not supported on dynamic values"));
}

TEST(Features, ConstructorOverloadsHaveNoLowering) {
  Result r = translate("java", "typescript", R"(
    class Q { int a; Q() { a = 1; } Q(int x) { a = x; } }
    class P { static void run() { System.out.println(new Q(2).a); } })");
  EXPECT_TRUE(r.diagnostics.hasErrors());
  EXPECT_TRUE(r.hasMessage("class 'Q' has 2 constructors, but the target language allows only "
                           "one per class"));
}

TEST(Features, DetectionMatchesTheProgram) {
  mlir::MLIRContext context;
  registerGrandDialect(context);
  Diagnostics diagnostics;
  std::string ir = importToIR(R"(
    function f(a: any): any { return a; }
    export function run(): void {
      if (f(1)) { console.log("x"); }
      while (true) { break; console.log("dead"); }
    })",
                              "input", *findLanguage("typescript"), diagnostics);
  ASSERT_FALSE(diagnostics.hasErrors());
  auto module = mlir::parseSourceString<mlir::ModuleOp>(ir, &context);
  ASSERT_TRUE(module);
  FeatureSet found = detectFeatures(*module);
  EXPECT_TRUE(found.contains(Feature::DynamicType));
  EXPECT_TRUE(found.contains(Feature::DynamicTruthiness));
  EXPECT_TRUE(found.contains(Feature::UnreachableCode));
  EXPECT_FALSE(found.contains(Feature::UnionTypes));
  EXPECT_FALSE(found.contains(Feature::Classes));
}

TEST(Features, NullableValuesBecomeNullableClasses) {
  Result r = translate("typescript", "java", R"(
    let best: any = null;
    export function run(): void {
      if (best === null) { best = 4; }
      console.log(best + 1);
      let never: any = null;
      if (never === null) { console.log("empty"); }
    })");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "public static NullableInt best = null;");
  EXPECT_CONTAINS(r.output, "if (best == null) {");
  EXPECT_CONTAINS(r.output, "best = NullableInt.ofInt(4);");
  // TypeScript counts null as 0 in arithmetic.
  EXPECT_CONTAINS(r.output, "best == null ? 0 + 1 : best.asInt() + 1");
  EXPECT_CONTAINS(r.output, "Nothing never = null;");
  EXPECT_CONTAINS(r.output, "class Nothing {");
  EXPECT_LACKS(r.output, "private int tag;");
}

TEST(Features, NullKeepsTheSourceLanguageMeaning) {
  // C# prints null as nothing, and null + 1 is null.
  Result r = translate("csharp", "java", R"(class P {
    static void run() {
      dynamic x = null;
      Console.WriteLine("[" + x + "]");
      x = 2;
      Console.WriteLine(x + 1);
    } })");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "\"[\" + (x == null ? \"\" : String.valueOf(x.asInt())) + \"]\"");
  EXPECT_CONTAINS(r.output, "x == null ? null : NullableInt.ofInt(x.asInt() + 1)");
}

TEST(Features, ShadowedLocalsAreRenamedByALowering) {
  PlanTrace trace;
  TranspileRequest request;
  request.source = R"(
    export function run(): void {
      const x = 1;
      if (x > 0) { const x = 2; console.log(x); }
    })";
  request.fileName = "input";
  request.from = findLanguage("typescript");
  request.to = findLanguage("java");
  request.options.className = "Prog";
  request.planTrace = &trace;
  Diagnostics diagnostics;
  std::string output = transpile(request, diagnostics);
  ASSERT_FALSE(diagnostics.hasErrors());
  EXPECT_CONTAINS(output, "final int x_2 = 2;");
  EXPECT_TRUE(trace.unsupported.contains(Feature::LocalShadowing));
  ASSERT_FALSE(trace.steps.empty());
  bool renamed = false;
  for (const PlanStep &step : trace.steps)
    renamed = renamed || step.lowering == "rename-shadowed-locals";
  EXPECT_TRUE(renamed);

  Result ts = translate("typescript", "typescript", request.source);
  EXPECT_CONTAINS(ts.output, "const x = 2;");
}

TEST(Features, FieldsAndMethodsSharingANameAreSeparated) {
  Result java = translate("java", "java", R"(
    class Counter { int count = 0; int count() { return count; } }
    class P { static void run() { System.out.println(new Counter().count()); } })");
  ASSERT_FALSE(java.diagnostics.hasErrors());
  EXPECT_CONTAINS(java.output, "int count() {");

  Result cs = translate("java", "csharp", R"(
    class Counter { int count = 0; int count() { return count; } }
    class P { static void run() { System.out.println(new Counter().count()); } })");
  ASSERT_FALSE(cs.diagnostics.hasErrors());
  EXPECT_CONTAINS(cs.output, "public int count_2()");
  EXPECT_CONTAINS(cs.output, "new Counter().count_2()");
  EXPECT_TRUE(cs.hasMessage("'Counter.count' is emitted as 'count_2'"));
}

TEST(Features, TypesComeFromUsesWhenNothingIsStored) {
  Result r = translate("typescript", "java", R"(
    class Shape { sides: number = 3; area(): number { return this.sides * 2; } }
    export function describe(shape: any): string { return "area " + shape.area(); }
    export function twice(n: any): any { return n * 2; }
    function loud(s: string): string { return s + "!"; }
    export function shout(x: any): string { return loud(x); }
    export function run(): void { console.log("ok"); })");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "public static String describe(Shape shape) {");
  EXPECT_CONTAINS(r.output, "public static int twice(int n) {");
  EXPECT_CONTAINS(r.output, "public static String shout(String x) {");
  EXPECT_TRUE(r.hasMessage("parameter 'shape' of 'describe' is declared dynamic and translated "
                           "as Shape, inferred from how it is used"));
}

TEST(Features, CallsOnUnrelatedClassesBranchOnTheClass) {
  Result r = translate("typescript", "java", R"(
    class Robot { power: number = 3; name(): string { return "robot"; } }
    class Parrot { power: number = 1; name(): string { return "parrot"; } }
    export function run(): void {
      let thing: any = new Robot();
      console.log(thing.name() + thing.power);
      thing = new Parrot();
      console.log(thing.name());
    })");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "class ParrotOrRobot {");
  EXPECT_CONTAINS(r.output, "thing.isParrot() ? thing.asParrot().name() : thing.asRobot().name()");
  EXPECT_CONTAINS(r.output, "thing.isParrot() ? thing.asParrot().power : thing.asRobot().power");
}

TEST(Features, TypeTestsOnDynamicValues) {
  Result cs = translate("csharp", "typescript", R"(class P {
    static string kind(dynamic v) { return v is int ? "int" : v is string ? "string" : "other"; }
    static void run() { Console.WriteLine(kind(1)); } })");
  ASSERT_FALSE(cs.diagnostics.hasErrors());
  EXPECT_CONTAINS(cs.output, "typeof v === \"number\" ? \"int\"");

  Result ts = translate("typescript", "csharp", R"(
    export function run(): void {
      const v: any = 1;
      console.log(typeof v === "number" ? "number" : "other");
    })");
  ASSERT_FALSE(ts.diagnostics.hasErrors());
  EXPECT_CONTAINS(ts.output, "v is int ? \"number\"");

  // Where the type is inferred, the test becomes a constant or a tag check.
  Result java = translate("typescript", "java", R"(
    export function run(): void {
      let v: any = 1;
      console.log(typeof v === "string" ? "text" : "number");
      v = "s";
    })");
  ASSERT_FALSE(java.diagnostics.hasErrors());
  EXPECT_CONTAINS(java.output, "!v.isInt() ? \"text\" : \"number\"");
}

TEST(Features, TypeTestsNarrowTheValue) {
  Result union_ = translate("typescript", "java", R"(
    function kind(v: any): string {
      if (typeof v === "number") { return "n" + (v + 1); }
      return "other";
    }
    export function run(): void { console.log(kind(1)); console.log(kind(true)); })");
  ASSERT_FALSE(union_.diagnostics.hasErrors());
  EXPECT_CONTAINS(union_.output, "if (v.isInt()) {");
  EXPECT_CONTAINS(union_.output, "return \"n\" + (v.asInt() + 1);");

  Result classes = translate("typescript", "java", R"(
    class Animal { name: string = "a"; }
    class Dog extends Animal { fetch(): string { return "f"; } }
    function play(pet: any): string {
      return pet instanceof Dog ? pet.fetch() : pet.name;
    }
    export function run(): void { console.log(play(new Dog())); console.log(play(new Animal())); })");
  ASSERT_FALSE(classes.diagnostics.hasErrors());
  EXPECT_CONTAINS(classes.output, "pet instanceof Dog ? ((Dog) pet).fetch() : pet.name");

  // An assignment inside the branch ends what the test proved.
  Result reassigned = translate("typescript", "java", R"(
    function f(v: any): string {
      if (typeof v === "number") { v = "s"; return "" + v; }
      return "x";
    }
    export function run(): void { console.log(f(1)); })");
  ASSERT_FALSE(reassigned.diagnostics.hasErrors());
  EXPECT_CONTAINS(reassigned.output, "v.isInt() ? String.valueOf(v.asInt()) : v.asString()");
}

TEST(Features, UseSiteInferenceFollowsStores) {
  Result r = translate("typescript", "java", R"(
    class Account { owner: string = ""; balance: number = 0; }
    export function open(account: any, who: any): void {
      account.owner = who;
      account.balance = 100;
    }
    export function run(): void { console.log("ok"); })");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "public static void open(Account account, String who) {");
}

TEST(Features, NegatedTestsAndEarlyReturnsNarrow) {
  Result elseBranch = translate("typescript", "java", R"(
    function f(v: any): string {
      if (typeof v !== "number") { return "no"; } else { return "n" + (v + 1); }
    }
    export function run(): void { console.log(f(1)); console.log(f(true)); })");
  ASSERT_FALSE(elseBranch.diagnostics.hasErrors());
  EXPECT_CONTAINS(elseBranch.output, "return \"n\" + (v.asInt() + 1);");

  Result orRhs = translate("typescript", "java", R"(
    function f(v: any): boolean { return typeof v !== "number" || v > 3; }
    export function run(): void { console.log(f(1) ? "a" : "b"); console.log(f(true) ? "a" : "b"); })");
  ASSERT_FALSE(orRhs.diagnostics.hasErrors());
  EXPECT_CONTAINS(orRhs.output, "return !v.isInt() || v.asInt() > 3;");

  Result early = translate("typescript", "java", R"(
    function f(v: any): string {
      if (typeof v === "string") { return v; }
      return "n" + (v * 2);
    }
    export function run(): void { console.log(f("s")); console.log(f(4)); })");
  ASSERT_FALSE(early.diagnostics.hasErrors());
  EXPECT_CONTAINS(early.output, "return \"n\" + v.asInt() * 2;");
}

TEST(Features, CompoundAssignmentOnAUnion) {
  Result r = translate("typescript", "java", R"(
    export function run(): void {
      let x: any = 1;
      x = "a";
      x += 1;
      console.log(x);
    })");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "x = x.isInt() ? IntOrString.ofInt(x.asInt() + 1) : "
                            "IntOrString.ofString(x.asString() + 1);");
}

TEST(Features, OrderingAStringAndANumberIsAnError) {
  Result r = translate("typescript", "java", R"(
    export function run(): void {
      let v: any = 5;
      v = "abc";
      console.log(v < 10 ? "small" : "big");
    })");
  EXPECT_TRUE(r.hasMessage("operator 'lt' on a dynamic value that may hold string is not "
                           "supported"));
}

TEST(Features, FieldsAndGlobalsNarrow) {
  Result r = translate("typescript", "java", R"(
    let setting: any = 10;
    class Box {
      content: any = 4;
      describe(): string {
        if (typeof this.content === "number") { return "n" + (this.content * 2); }
        return "other";
      }
    }
    function level(): string {
      if (typeof setting === "number") { return "l" + (setting + 1); }
      return "off";
    }
    export function run(): void {
      const b = new Box();
      b.content = false;
      setting = false;
      console.log(b.describe() + level());
    })");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "return \"n\" + this.content.asInt() * 2;");
  EXPECT_CONTAINS(r.output, "return \"l\" + (setting.asInt() + 1);");
}

TEST(Features, CSharpDynamicEqualityAndTernaries) {
  Result r = translate("typescript", "csharp", R"(
    export function run(): void {
      for (let i = 0; i < 2; i++) {
        let token: any = i == 0 ? "a" : i * 10;
        if (token != "a") { console.log("other"); }
        if (token !== null) { console.log("set"); }
      }
    })");
  ASSERT_FALSE(r.diagnostics.hasErrors());
  EXPECT_CONTAINS(r.output, "dynamic token = i == 0 ? (dynamic)\"a\" : (dynamic)(i * 10);");
  EXPECT_CONTAINS(r.output, "if (!object.Equals(token, \"a\"))");
  EXPECT_CONTAINS(r.output, "if (token != null)");

  // C# reads the conversion back.
  Result back = translate("csharp", "typescript", R"cs(class P {
    static void run() { int i = 1; dynamic v = i == 0 ? (dynamic)"a" : (dynamic)(i * 10);
      Console.WriteLine(v); } })cs");
  ASSERT_FALSE(back.diagnostics.hasErrors());
}

} // namespace
