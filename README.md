# grand-transpiler

Translates programs between languages through one shared MLIR dialect, `grand`.
A language implements one importer and one emitter, and can then translate to
and from every other registered language. Java, C# and TypeScript are supported
at feature level 1.

```
source -> tree-sitter CST -> importer -> grand IR -> feature lowerings -> naming -> emitter -> source
```

Between import and printing, grand IR is rewritten until it only uses features
the target language supports; see [Features and lowerings](#features-and-lowerings).

## Build

The project is C++17 and builds in an MSYS2 UCRT64 environment:

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-{clang,lld,mlir,llvm,cmake,ninja,gtest,curl}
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
build/tools/grandc/grandc input.ts --to java --show-plan   # also list the lowerings applied
build/tools/grandc/grandc --features                       # which language supports what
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

## Dynamic values: TypeScript `any`, C# `dynamic`

TypeScript `any`, C# `dynamic` and Java `Object` become grand's `any` type.
Java code uses such a value as Java requires: `x instanceof Integer`, casts
such as `(Integer) x`, `(String) x` or `(Object) x`, `x.equals(y)` and
`x.toString()`. C# may write `(dynamic) x` and `(object) x`. It is allowed on
variables, parameters, return types, fields and globals. A dynamic value can be:

- used with `+ - * / %`, `< <= > >=` and `== != === !==`. `+` concatenates
  when either side is a string. Compound assignment and `++`/`--` also work.
- printed, concatenated and interpolated.
- read and written through a field (`x.f`), or used to call a method (`x.m()`).
- used as a condition. In TypeScript this follows truthiness; in C# the value
  must hold a bool. TypeScript's value-returning `a && b` and `a || b` work
  when `a` is a variable or field: `left || 9` is `left` unless it is falsy.
- measured with `s.length` (TypeScript) or `s.Length` (C#) when it holds a
  string.
- converted to a typed variable: `const n: number = x`, `int n = d`.
- tested for a type: C# `x is int` and `x is C`, TypeScript `typeof x === "number"`
  and `x instanceof C`.

TypeScript keeps `any` and C# keeps `dynamic`. Java has neither, so for Java
the type a dynamic value really holds is inferred from the whole program:

| What the value holds | Java output |
|---|---|
| Always one type | That type: `let n: any = 4` becomes `int n = 4` |
| Objects of several classes with a common base class | The base class |
| Several types, such as numbers and strings | A generated tagged class, such as `IntOrString`, with `ofInt`, `isInt` and `asInt`. Operators on it branch on the type it holds |
| One of int, string or bool, and sometimes `null` | A wrapper class such as `NullableInt`, where `null` is a null reference: `if (best == null)` |
| Several types, and sometimes `null` | A tagged class such as `IntOrString`, which may be `null` |
| Only ever `null` | The empty class `Nothing`, always `null` |
| Objects of unrelated classes, such as a `Robot` and a `Parrot` that both have `name()` | A tagged class such as `ParrotOrRobot`; a method call or field read branches on the class |
| Objects and other values, such as a number, a string or a `Point` | A tagged class such as `IntOrStringOrPoint` |
| Objects of classes with a common base, and other values | The base class stands for them: a `Dog`, a `Cat` or a number is `IntOrAnimal` |
| Objects of unrelated classes in values that flow into each other, such as the fields and parameters of an expression tree | One tagged class for all of them: each union of classes takes the widest union of classes that holds it, so values pass between fields and parameters without being converted |
| Nothing at all, such as a parameter of a function no code in the file calls | The type its uses imply: the class that has every method and field used on it, the type it is passed or assigned as, or `int` if it is used in arithmetic other than `+` |

Operators keep the source language's meaning for `null`. In TypeScript, `null`
prints as `null` and counts as 0 in arithmetic. In C#, it prints as nothing,
makes arithmetic `null`, and makes comparisons false. A tagged class that may be
`null` is only ever `null` as itself: wrapping a null object gives `null`, so
`v === null` is `v == null`. A union and the same union with `null` share one
class.

An operator or member that only some of the types a value may hold support
assumes it holds one of those, since the source program fails on the others:
`a * b` on numbers or strings multiplies the numbers, and `x.next` on a
string or a `Node` reads the `Node`'s field. A warning says where this
happens.

Type tests narrow a value, as TypeScript and C# do: inside `if (typeof v ===
"number") { ... }` reads of `v` hold a number (`v.asInt()`), and inside
`if (pet instanceof Dog)` they are a `Dog`. A value is narrowed by:

- the branch a test guards: `if` and `else`, the arms of `?:`, the right side
  of `&&` and `||`, and a `while` body. Tests combine through `&&`, `||` and
  `!`, so `if (a instanceof Point && typeof b === "number")` narrows both.
- an earlier `if (test) return ...;` for the code after it, and a `while (test)`
  without `break` for the code after the loop.
- failed tests adding up: in `if (v instanceof Point) ... else if (typeof v ===
  "number") ... else ...`, the last branch knows `v` is neither, and a union
  branches only on what is left.
- the value just assigned, in straight-line code: after `v = "text"`, `v` is a
  string.
- comparisons with `null`: `x !== null` rules out `null`, and after
  `if (x === null) { x = 10; }` the value is not `null`.
- every concrete subclass of an abstract class being ruled out, which rules
  out the abstract class.

The value must be a local, a global, or a field reached from `this` or from
such a location (`s.value`, as TypeScript narrows it), and must not be assigned
between the test and the read, or anywhere in a loop around it. A read is cast
to a derived class only when it uses a member the base class lacks.

C# has no truthiness. TypeScript that tests a dynamic value with `if (x)` is
therefore translated to C# through the same inference, rather than as
`dynamic`. `grandc --show-plan` prints the steps taken. A warning names each
declaration and the type it was given.

Reported as errors when the target lacks dynamic values:

- A dynamic variable that is never given a value and whose uses imply no
  single type
- A field assigned through a value that may hold unrelated classes that each
  declare it
- A field or method used on a value that holds no object
- `length` used on a value that may hold a string or an object
- `<`, `<=`, `>` or `>=` between a value that may hold a string and a number:
  TypeScript converts the string to a number at run time
- An operator that no type the value may hold supports, such as `&` or `-` on
  a string

Not preserved:

- Members of dynamic values are found by name. `length` and `Length` are a
  string's length in the other language, unless a class declares a member of
  that name.
- C# finds members of a `dynamic` value at run time, so it can only reach
  members that are public from the calling code.
- C#'s `==` on two `dynamic` values throws when their run-time types have no
  operator, such as an int and a string, where TypeScript's `===` is simply
  false. Translations to C# compare dynamic values with `object.Equals(a, b)`,
  and convert the arms of a `?:` of different types with `(dynamic)`.
- A tagged class's `asX()` cannot throw, since grand has no way to throw.
  Using a value as a type it does not hold is not detected; a warning says
  where this could happen.

## Features and lowerings

A *feature* is something a grand program can use that some languages lack.
Each language lists the features it supports in its `TargetProfile`. A
*lowering* is a rewrite of grand IR that removes some features, and may add
others. Before a program is printed, the planner:

1. detects which features the program uses;
2. finds the cheapest sequence of lowerings that leaves only features the
   target supports. This is a shortest-path search over sets of features;
3. applies the first lowering to a copy of the program, then detects the
   features again and plans from there. A lowering that does not apply to the
   program is skipped and another path is tried. If no path exists, every
   unsupported feature is reported as an error.

`grandc --features` prints this table:

| Feature | Java | C# | TypeScript | Removed by |
|---|---|---|---|---|
| `classes` | yes | yes | yes | |
| `dynamic-type` | | yes | yes | `infer-dynamic-types` |
| `dynamic-truthiness` | | | yes | `infer-dynamic-types` |
| `union-types` | | | | `union-to-tagged-class` |
| `function-overloads` | yes | yes | | `rename-overloads` |
| `constructor-overloads` | yes | yes | | none, so an error |
| `top-level-statements` | | | yes | `top-level-to-main` |
| `unreachable-code` | | | | `remove-unreachable-code` |
| `discarded-expressions` | | | | `remove-discarded-expressions` |
| `local-shadowing` | | | yes | `rename-shadowed-locals` |
| `shared-member-names` | yes | | | `rename-shared-member-names` |

`local-shadowing` is a local declared in a nested block with the name of a
local of an enclosing block. `shared-member-names` is a field and a method of
one class with the same name.

A language's profile has two other kinds of entries, which are not features:

- **Naming**: reserved words, how to escape them, and whether functions live
  in a class that shares their namespace.
- **Meaning**: how bools and `null` print, whether `null` counts as 0 in
  arithmetic, whether numbers are doubles, and when field initialisers run.
  These are used both ways. As a target, a difference from the source produces
  a warning. As a source, they define what typed code must do in place of a
  dynamic operation.

For example, a TypeScript variable that holds both numbers and strings reaches
Java through `infer-dynamic-types` (dynamic-type → union-types) and then
`union-to-tagged-class` (union-types → classes).

To add a feature:

1. Add it to `enum class Feature` in `include/grand/Features/Feature.h`.
2. Give it a row in `allFeatures()` in `lib/Features/Features.cpp`, with a
   detector and, optionally, a function that reports located errors when
   nothing can remove it.
3. Add it to the `features` of each language that supports it, in
   `languages/<language>/<Language>Plugin.cpp`.

To add a lowering, write a function that returns a `Lowering` in a new file in
`lib/Lowerings/`. Give it the features it removes, the features it may add, a
cost and the rewrite. Then list it in `allLowerings()` in
`lib/Lowerings/Registry.cpp`. A rewrite that does not apply to a program
returns failure without reporting an error, and the planner tries another
path.

## LLM pass

`--llm-pass` adds one step after translation. It asks Claude to rewrite the
printed program as a developer of the target language would write it, for
example replacing a generated `NullableInt` with `Integer`, or removing
redundant temporaries.

```sh
export ANTHROPIC_API_KEY=...   # or ANTHROPIC_AUTH_TOKEN
build/tools/grandc/grandc input.ts --to java --class Prog --llm-pass -o Prog.java
build/tools/grandc/grandc input.ts --to java --llm-pass --llm-model claude-sonnet-5-5 --llm-effort medium
```

The pass needs a Claude API key from the environment; see
[Claude API credentials](#claude-api-credentials). `grandc` reads only
`ANTHROPIC_API_KEY` or `ANTHROPIC_AUTH_TOKEN` (and `ANTHROPIC_BASE_URL`), not
an `ant auth login` sign-in. Translation without `--llm-pass` needs no
credentials or network.

It runs one rewrite (`IdiomPassOptions::cycles`). The model is
`claude-opus-5-5` at effort `high` unless the flags say otherwise. The request
uses structured outputs, so the reply is the whole file plus a list of the
changes made. If the model declines, a server-side fallback retries the request
on another model.

The rewrite is kept only if two deterministic checks pass:

- It parses with the target's tree-sitter grammar.
- It still has every name that drivers call: the functions, globals, classes
  and public members that the source program also declares, and the program
  class and its entry point. Helpers the translator generated, such as
  `IntOrString`, are not required, so the model may replace them.

Otherwise, or if the call fails (no credentials, a network error, a refusal, a
reply cut off at `max_tokens`), the translation is printed unchanged, with a
warning saying why. Each change the model reports is printed as a warning.

The checks do not prove that behaviour is unchanged. The prompt requires it,
but run the program, or `tests/e2e/run_e2e.py`, before relying on a rewrite.
Each run costs one API request, and its output can differ from run to run.

The pass is in `lib/Post`. It depends only on the `LlmClient` interface, so
tests use a fake client and need no network.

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
| Field initialisers and the base constructor | C# runs a derived class's field initialisers before the base constructor; Java and TypeScript run them after. Warned about when a base constructor calls a method. An initialiser that reads `this`, which C# forbids, becomes an assignment at the start of each C# constructor, where Java and TypeScript would run it |
| TypeScript `as` | Unchecked in TypeScript, checked when translated. Casts into TypeScript go through a generated `checkedCast` helper, which throws like Java and C# |
| Comments | Dropped |
| Dynamic values translated to Java | Given the type inferred from their uses. See [Dynamic values](#dynamic-values-typescript-any-c-dynamic) |
| A dynamic value that holds a bool, printed in C# from TypeScript or the reverse | Prints `True` in C# and `true` in TypeScript, with a warning |

C# prints booleans as `True`/`False`. That text is preserved: translated code
prints what the source would have printed, using a small ternary if needed.

## Tests

```sh
ctest --preset default -LE e2e   # unit and golden tests
ctest --preset default           # also runs the differential E2E suite
```

- `tests/unit`: dialect verifiers, translation behaviour and diagnostics.
- `tests/programs/<feature>`: one program in each language, plus the expected
  output of every translation under `golden/`. `dyn_*` programs use dynamic
  values; `big_*` and `dyn_big_*` are larger programs that do a real job, such
  as an interpreter, a spreadsheet, a stack machine or a bank ledger. After an intended output change,
  run `grand_unit_tests` with `GRAND_UPDATE_GOLDEN=1` and review the diff.
- `tests/e2e/run_e2e.py`: compiles and runs each source and each translation,
  and compares what they print, including round trips back to the source
  language. It needs `javac`, `dotnet` (a .NET 8 SDK) and `node`, and it runs
  TypeScript with Node's type stripping, so it does not type-check TypeScript
  output. The whole suite of about 240 programs takes under a minute because
  everything is batched: translations go through `grandc --batch`; every Java
  unit gets its own package and every C# unit its own namespace, so each
  language compiles in a few large batches and runs in one process that records
  each unit's output. A batch that fails to compile is built again without the
  units the compiler's errors name, and those are compiled on their own, so
  the failure is reported against its program without rebuilding the rest one
  by one. `E2E_JOBS` sets how many processes
  run at once (one per CPU by default). Name programs to run only those:
  `python tests/e2e/run_e2e.py build/tools/grandc/grandc tests/programs dyn_union_add`.

## Runtime suite (`testing/`)

`testing/` is the preferred runtime suite. It translates each program in
`testing/config.json` to every other language, compiles and runs the source and
the translation on the same inputs, and compares what they print. Programs
contain only plain functions. For every source and target, `test.py` builds a
folder under `testing/results/<program>/` holding the code, that language's
driver, and an `Entry` file made from `testing/templates`. The driver passes
command-line integers to the function named under `entry` in `config.json` and
prints the result. Transpiled classes are named `Program`, and transpiled
functions keep the name they have in their source language.

### Setup

1. **Build `grandc`** as in [Build](#build). `config.json` runs
   `../build/tools/grandc/grandc` and adds `C:/msys64/ucrt64/bin` to `PATH` for
   it. If MSYS2 is installed elsewhere, change `transpiler.path`.
2. **Install the language toolchains** and make sure each is on `PATH` in the
   terminal you run the tests from (`where.exe javac`, and so on):
   - a JDK, for `javac` and `java`
   - the .NET 8 SDK, for `dotnet`
   - Node.js 22.18 or later (or 23.6+), which runs `.ts` files directly
3. **Create a Python environment** (Python 3.10 or later) at the repository
   root and install the packages in `testing/requirements.txt`: `psutil`
   (memory and CPU figures), `openpyxl` (Excel output), `gspread` (Google
   Sheets output) and `anthropic` (the LLM backend):

   ```powershell
   python -m venv .venv
   .venv\Scripts\Activate.ps1          # Git Bash: source .venv/Scripts/activate
   pip install -r testing/requirements.txt
   ```

   Run every command below from `testing/` with this environment active.

`experiment.py` checks for every tool it needs before it starts and stops with a
list of what is missing, so a missing tool never costs a half-finished run.

### Running tests

```sh
python test.py                         # every program and language pair
python test.py fibonacci java          # one program, translating to one target
python test.py fibonacci --source cs   # only C# as the source
python test.py --no-perf               # run each input once, no measurements
```

### Experiments

`experiment.py` runs the same tests with performance measurement on (warm-up and
measured runs per input, from `performance` in `config.json`) and records the
results:

```sh
python experiment.py all programs from java to all
python experiment.py fibonacci from c# to java --note "after loop fix"
python experiment.py --from java --to c# --program fizzbuzz --runs 10
```

Each experiment is appended to `testing/experiments/experiments.xlsx`
(`--output` to change it, `--no-sheet` to skip it, `--open` to open it after).
The workbook has a `Runs` sheet (one row per program and language pair), a
`Cases` sheet (one row per input) and a `Dashboard` comparing language pairs.
Ratios are translation / source: `2.00` means the translation takes twice as
long or uses twice the memory. Type an experiment ID in the dashboard's yellow
filter cell to show one run; wildcards work, so `llm-*` shows every LLM run.
Close the workbook in Excel before an experiment, or the results go to a copy
named after the experiment.

### Google Sheets

Experiments can also go to a Google spreadsheet, one `Experiment N` tab each,
plus an `Experiments Log` tab with one summary row per experiment. It is turned
on by `google_sheets.enabled` in `config.json`, or `--gsheet` for one run;
`--no-gsheet` skips it. A failed upload only prints a warning, since the Excel
file already has the results.

The script signs in as a Google *service account*, so it needs no browser. Once:

1. In the [Google Cloud console](https://console.cloud.google.com), pick or
   create a project and enable the **Google Sheets API** for it.
2. Under *IAM & Admin → Service accounts*, create a service account, then
   *Keys → Add key → JSON*. Save the file as `testing/service_account.json`.
   It is a password: it is in `.gitignore`, so never commit or share it.
3. Open the spreadsheet in Google Sheets and **share** it, as Editor, with the
   service account's address (`client_email` in the JSON file, ending in
   `iam.gserviceaccount.com`).
4. Put the spreadsheet's ID, the part of its URL between `/d/` and `/edit`, or
   the whole URL, in `config.json`:

   ```json
   "google_sheets": {
     "enabled": true,
     "spreadsheet": "1AbC...xyz",
     "credentials_file": "service_account.json"
   }
   ```

`could not write to Google Sheets: <Response [404]>` means the spreadsheet was
not found: the ID is wrong, or the sheet is not shared with the service
account. A 403 means the Sheets API is not enabled for the project.

### Translating with Claude instead of `grandc`

To compare `grandc` with an LLM, the suite can have Claude translate each
program instead. Everything after translation is the same: the translation is
built, run, compared and measured like `grandc`'s output.

```sh
python experiment.py all programs from java to all --backend llm
python experiment.py fibonacci from c# to java --backend llm --llm-model claude-sonnet-5-5 --llm-effort medium
python test.py fibonacci java --backend llm
```

It needs [Claude API credentials](#claude-api-credentials). Settings are in the
`llm` section of `config.json`, and `transpiler_backend` sets the default
backend (`grand` or `llm`):

| Setting | Default | Meaning |
|---|---|---|
| `model` | `claude-opus-5-5` | Model that translates |
| `effort` | `high` | `low`, `medium`, `high`, `xhigh` or `max` |
| `max_tokens` | `32000` | Longest reply allowed; a longer one fails the pair |
| `fallbacks` | `"default"` | If the model declines a request, the API retries it on another model. `null` keeps every pair on the configured model |

Each program and language pair is one API request, which is billed. The model
receives the source file, the class or module name and function the driver
calls, and the drivers of both languages, which is the same contract `grandc`
works to. It replies with the whole file (`llm_transpile.py`). The model that
answered and the tokens used are printed for each pair, with totals at the end.
The transpile time recorded for an LLM run is the API's response time.

LLM experiment IDs start with `llm-` and `grandc` ones with `exp-`, and the
`Transpiler` column of the workbook and the Google spreadsheet names the backend
and model, so the two can be filtered apart. Output can differ from run to run,
so repeat an LLM experiment before drawing conclusions from one run.

To measure `grandc` with its [LLM pass](#llm-pass) instead, add `"--llm-pass"`
to `transpiler.command` in `config.json`. Those runs are labelled
`grandc + llm-pass`, and need `ANTHROPIC_API_KEY` as described below.

## Claude API credentials

The [LLM pass](#llm-pass) and the suite's LLM backend call the Claude API, which
needs an Anthropic Console account (separate from a claude.ai subscription, and
billed per token).

1. At [console.anthropic.com](https://console.anthropic.com), open
   *Settings → API Keys → Create Key*, and copy the key (`sk-ant-...`). It is
   shown once.
2. Put it in the environment, never in `config.json` or another tracked file.
   On Windows, for every new terminal:

   ```powershell
   setx ANTHROPIC_API_KEY "sk-ant-..."
   ```

   `setx` applies only to terminals opened afterwards, so reopen the terminal
   (or restart VS Code). For the current terminal only:
   `$env:ANTHROPIC_API_KEY = "sk-ant-..."` in PowerShell, or
   `export ANTHROPIC_API_KEY=sk-ant-...` in Git Bash or MSYS2.
3. Check it in a new terminal with `echo $env:ANTHROPIC_API_KEY`.

The Python suite also accepts a browser sign-in made with `ant auth login`
(the Anthropic CLI) in place of a key; `grandc` does not. `experiment.py
--backend llm` checks the credentials and model name before it starts.

## Code layout

| Path | Contents |
|---|---|
| `include/grand/Dialect/Grand.td` | The dialect's types and ops |
| `include/grand/Import`, `lib/Import` | Importer shared by the C-style grammars |
| `include/grand/Features`, `lib/Features` | The feature table, its detectors, and the planner |
| `include/grand/Lowerings`, `lib/Lowerings` | One lowering per file, the registry, and shared IR helpers |
| `lib/Passes/Legalize.cpp` | Naming for the target, and warnings about differences in meaning |
| `include/grand/Emit`, `lib/Emit` | Emitter shared by curly-brace languages |
| `include/grand/Post`, `lib/Post` | The LLM pass after translation and its Claude API client |
| `languages/<language>/` | One importer and plugin per language |
| `tools/grandc` | Command-line tool |
| `third_party` | Vendored tree-sitter core; grammars are fetched at pinned commits |

## Adding a language

1. Add `languages/<name>/` with an importer and a `LanguagePlugin` that provides
   a `TargetProfile` and an emitter. C-style languages can subclass
   `CStyleImporter` and `CLikeEmitter`; others implement the plugin directly.
   The profile's `features` lists what the language can print; the planner
   lowers everything else before the emitter sees it.
2. List the plugin in `languages/Languages.cpp` and the sources in
   `languages/CMakeLists.txt`.
3. Add the language to `RUNNERS` and `LANGUAGES` in `tests/e2e/run_e2e.py`, and
   a `Prog.<ext>` to each program in `tests/programs`.

A new language construct gets a feature, the ops that express it, an
emitter for each language that supports it, and lowerings for those that do
not.
