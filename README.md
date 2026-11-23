# grand-transpiler

Translates programs between languages through one shared MLIR dialect, `grand`.
A language implements one importer and one emitter, and can then translate to
and from every other registered language. Java, C# and TypeScript are supported
at feature level 1.

```
source -> tree-sitter CST -> importer -> grand IR -> target passes -> emitter -> source
```

## Build

The project is C++17 and builds in an MSYS2 UCRT64 environment:

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{clang,lld,mlir,llvm,cmake,ninja,gtest}
cmake --preset default    # downloads the grammars on first run
cmake --build --preset default
```

Use clang, not GCC. MSYS2's MLIR is built with clang and GCC cannot link it.
CMake stops if the compiler is wrong, or if MLIR is not version 23.

## Usage

```sh
build/tools/grandc/grandc input.java --to typescript -o output.ts
build/tools/grandc/grandc input.ts --to csharp --class Program -o Program.cs
build/tools/grandc/grandc input.cs --emit-ir -o program.mlir
build/tools/grandc/grandc program.mlir --to java -o Program.java
```

Warnings go to stderr. Read them: they state the assumptions behind the output
and list any function that had to be renamed.

## Level 1 features

- Variables, including member variables of the program's class
- Integer arithmetic, bitwise operators, `++`/`--`, compound assignment
- `if`, `while`, `do`, `for`, `break`, `continue`, `?:`
- Functions, recursion, and Java and C# overloads
- `int`, `boolean`, `string`; TypeScript `number` is treated as a 32-bit integer
- Printing, string concatenation, length, equality, conversion to string, and
  TypeScript and C# interpolated strings

Java and C# input may contain one class of static members, whose members act as
globals. Java compact source files and C# top-level statements are accepted.

Not supported: arrays, `long` and other numeric types, `char`, `switch`,
closures and anonymous functions, generators, stdin, command-line arguments.
Each is reported as an error with a location.

## Classes and objects

- Any number of classes with instance fields, one or more constructors, and
  instance methods
- `new`, `this`, field access and assignment through any object, and method
  calls, including chains such as `new Point().move(1, 2).x`
- Objects as variables, parameters, return values and static globals
- Field initialisers, and fields without one, which start at `0`, `false`, `""`
  or `null`
- `final` (Java), `readonly` (C# and TypeScript) fields
- Static fields and static methods, used as `Cls.x` and `Cls.f()`
- `private` and `protected` members and constructors
- C# auto-properties (`{ get; set; }`, `{ get; }`), which become fields
- Single inheritance: `extends` and C# base classes, base constructor calls
  (`super(...)`, `: base(...)`), overriding, `super.m()`/`base.M()`, and
  abstract classes and methods. Objects of a derived class can be used wherever
  a base class is expected
- Type tests and casts: `instanceof`/`is`, `(C) x` and TypeScript's `x as C`

Methods are virtual, as in Java and TypeScript. A method with the name and
parameter types of a base class method overrides it, and the output marks it:
`@Override` in Java, `virtual` and `override` in C#, `override` in TypeScript.
C# input must use `virtual`/`abstract` and `override`, since a C# method that
only repeats a base method's signature hides it instead.
- `null` for object types, and `==`/`!=` on objects, which compare references.
  In TypeScript, `T | null` annotations, `x!`, and an object used as a condition
  (`while (node)`) are accepted

One Java or C# class holds the program, and its static members become the
module's functions and globals, as in level 1. It is the class named by
`--class`, else the only class, else the only one with `main`/`Main`, else the
only public one, else the only one with only static members. If the program
class also has objects (a constructor, or a `new` of it), its instance members
form a class as well. When the target's program class has that class's name, the
two are printed as one class. Every other class keeps its static members.

In Java and C#, a bare name inside a method may refer to a field or method of
the class. Output always writes `this.` or the class name, so the meaning is the
same in every language.

### Unhandled class features

These are reported as errors rather than translated:

| Feature | Error |
|---|---|
| Interfaces: `implements`, C# base lists naming an interface | interfaces are not supported yet |
| C# method hiding: a method repeating a base method's signature without `override`, or `new` | hiding is not supported |
| `sealed` methods (C#) | not supported |
| A field that hides a base class field of the same name | not supported |
| A TypeScript subclass without a constructor whose base constructor takes parameters (TypeScript inherits it; Java and C# do not) | declare a constructor |
| `super(...)` anywhere but the first statement of a TypeScript constructor | must be the first statement |
| `instanceof` and `is` patterns that bind a variable (`x instanceof C c`, `x is C c`) | not supported |
| Static constructors and initialiser blocks | not supported |
| Constructor chaining within a class: `this(...)`, `: this(...)` | not supported yet |
| Several constructors in one class when translating to TypeScript, which allows only one | the target language allows only one per class |
| Nested, inner, anonymous and generic classes | not supported |
| C# properties with `get`/`set` bodies, or expression-bodied | use a field or `{ get; set; }` |
| C# `struct` and `record`, which are copied by value | not supported |
| TypeScript parameter properties (`constructor(private x: number)`) | declare the field and assign it in the constructor |
| TypeScript accessors, `async` and generator methods, overload signatures | not supported |
| TypeScript `#private` members | use the `private` keyword |
| `this` or an instance member inside a static method; a static method called on an object | as in the error |
| TypeScript `undefined` | only `null` is supported |
| Printing an object or converting it to a string | objects have no portable string form |
| A `null` whose class cannot be inferred (`let x = null`, `null == null`) | needs an annotation |

## Calling translated code

Programs are driven by separate code that calls their functions, so emitted
names and visibility are a contract:

- Function names are kept exactly, including in C#.
- Java and C# emit one public class of `public static` members. Java's class
  name comes from the `-o` file name, or from `--class` for either language.
- TypeScript exports its functions and globals. Importing the module runs any
  top-level statements.
- Classes with objects follow the program class. In Java they are
  package-private, since a file may hold one public class. In C# they are
  `public class`, and in TypeScript `export class`, emitted before the code that
  uses them. Members keep their `private` or `protected` access and are
  otherwise public.

Any rename forced by a reserved word or a TypeScript overload produces a warning
naming the old and new names. So do renames forced by class rules: a class named
like the Java or C# program class, a member named like its class, or a field and
method that share a name (Java allows this, C# and TypeScript do not).

## Behaviour that is not preserved

| Difference | What happens |
|---|---|
| 32-bit overflow vs doubles | Assumed not to occur; warned about when crossing to or from TypeScript |
| TypeScript bare `/` | Assumed to divide exactly, with a warning. Use `Math.trunc(a / b)` for integer division |
| Division by zero | Throws in Java and C#, not in TypeScript |
| Java `==` on strings | Treated as value equality, with a warning |
| Uninitialised string field | `null` in Java and C#, but `""` in translated TypeScript. Only visible if read before it is assigned |
| Uninitialised TypeScript field | `undefined` in the source; translated as the type's default |
| Dereferencing `null` | Throws in every language, with a different exception and message |
| TypeScript null checking | Output is not checked with `strictNullChecks`; fields that start as `null` are typed `T \| null`, other object types are plain `T` |
| Java `protected` and package access | Both let other classes in the file use a member, so they translate as public |
| C# property accessors | `{ get; private set; }` becomes a public field; only the compiler enforced the private setter |
| Static initialisation order | TypeScript runs static initialisers when the class is defined; Java and C# run them before first use. Only visible if an initialiser has side effects |
| Field initialisers and the base constructor | C# runs a derived class's field initialisers before the base constructor; Java and TypeScript run them after. Warned about when a base constructor calls a method |
| TypeScript `as` | Unchecked in TypeScript, checked when translated. Casts into TypeScript go through a generated `checkedCast` helper, which throws like Java and C# |
| Comments | Dropped |

C# prints booleans as `True`/`False`. That text is preserved: translated code
prints what the source would have printed, using a small ternary if needed.

## Tests

```sh
ctest --preset default -LE e2e   # unit and golden tests
ctest --preset default           # also runs the differential E2E suite
```

- `tests/unit`: dialect verifiers, translation behaviour and diagnostics.
- `tests/programs/<feature>`: one program in each language, plus the expected
  output of every translation under `golden/`. After an intended output change,
  run `grand_unit_tests` with `GRAND_UPDATE_GOLDEN=1` and review the diff.
- `tests/e2e/run_e2e.py`: compiles and runs each source and each translation
  through a driver, and compares stdout, including round trips. It needs
  `javac`, `dotnet` (a .NET 8 SDK) and `node`, and it runs TypeScript with
  Node's type stripping, so it does not type-check TypeScript output.

`testing/` is the preferred runtime suite. From that folder, run:

```sh
python test.py                  # every program and language pair
python test.py fibonacci java   # one program, translating to one target
```

It needs `javac`, `dotnet` (a .NET 8 SDK) and `node`. Each program contains only
plain functions. For every source and target, `test.py` builds a folder under
`testing/results/<program>/` holding the code, that language's driver, and an
`Entry` file made from `testing/templates`. The driver passes command-line
integers to the function named under `entry` in `config.json` and prints the
result. Transpiled classes are named `Program`, and transpiled functions keep the
name they have in their source language.

## Code layout

| Path | Contents |
|---|---|
| `include/grand/Dialect/Grand.td` | The dialect's types and ops |
| `include/grand/Import`, `lib/Import` | Importer shared by the C-style grammars |
| `lib/Passes/Legalize.cpp` | Target passes: unreachable code, discarded expressions, naming |
| `include/grand/Emit`, `lib/Emit` | Emitter shared by curly-brace languages |
| `languages/<language>/` | One importer and plugin per language |
| `tools/grandc` | Command-line tool |
| `third_party` | Vendored tree-sitter core; grammars are fetched at pinned commits |

## Adding a language

1. Add `languages/<name>/` with an importer and a `LanguagePlugin` that provides
   a `TargetProfile` and an emitter. C-style languages can subclass
   `CStyleImporter` and `CLikeEmitter`; others implement the plugin directly.
2. List the plugin in `languages/Languages.cpp` and the sources in
   `languages/CMakeLists.txt`.
3. Add the language to `RUNNERS` and `LANGUAGES` in `tests/e2e/run_e2e.py`, and
   a `Prog.<ext>` to each program in `tests/programs`.

Later features with no meaning in the core belong in extension dialects beside
`grand`, so target passes can decide per language how to lower or reject them.
