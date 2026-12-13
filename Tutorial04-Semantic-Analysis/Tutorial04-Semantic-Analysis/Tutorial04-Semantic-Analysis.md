---
title: "Tutorial 4: Semantic Analysis with a Visitor"
lang: en
---

# Tutorial 4: Semantic analysis with a Visitor

**Compiladores I (CCC501) · UNITEC · Q4 2026 · Unit 4 · About 60 minutes**

In the lesson *Análisis semántico* you saw that a program can have correct
syntax and still make no sense. `var ok = 1 + true;` is a good example. In
this tutorial you write the main parts of a **type checker** for *Tiny*, a very
small language. The result is a program, `tiny-check`, that reads a Tiny file
and reports **every** semantic error in one run.

## What you will build

At the end, `tiny-check` finds the five errors of the in-class exercise
(slide 37), sorted by position:

```text
$ ./build/tiny-check examples/class_exercise.tiny
examples/class_exercise.tiny:5:1: error: cannot assign 'int' to 'ok' of type 'bool'
examples/class_exercise.tiny:6:5: error: condition of 'if' must be 'bool', got 'int'
examples/class_exercise.tiny:7:18: error: branches of '?:' have different types: 'int' and 'bool'
examples/class_exercise.tiny:8:7: error: undeclared variable 'missing'
examples/class_exercise.tiny:9:1: error: 'break' outside of a loop
```

It can also show the tree **decorated** with the type of every expression
(slide 7, "AST + tipos"):

```text
$ ./build/tiny-check --types examples/trace.tiny
Program
  VarDecl y
    Int 2 : int
  VarDecl x
    Int 4 : int
  Print
    Binary * : int
      Binary + : int
        Ident y : int
        Ident x : int
      Int 3 : int
```

You build it in this order:

| Step | What you build | Slides (deck 04) | Time |
|---|---|---|---|
| 0 | Build the starter and look around | 28–33 | 5 min |
| 1 | A first visitor: count how often each variable is read | 31–36 | 10 min |
| 2 | Symbols, type inference and decorations | 7, 12, 15, 18, 21 | 20 min |
| 3 | From a typing rule to code: the `?:` operator | 19–22 | 10 min |
| 4 | An inherited attribute: `break` outside a loop | 11 | 10 min |
| — | Try it out | 26, 37 | 5 min |

## How this tutorial works

**Guidance level: Standard.** For each task you get the goal, the rules, the
exact error messages and, sometimes, a short code snippet (a signature, one
line, or a C++ idiom). The logic itself is described in words: **you write
it**. Type the code yourself and run the checkpoint at the end of each step
before you go on.

You edit **only two files**: `src/UseCounter.cpp` and `src/TypeChecker.cpp`.
Everything else is provided, because it is not what this lesson is about:

| Provided part | Why it is provided |
|---|---|
| `src/Lexer.*`, `src/Parser.*` | Lexing and parsing were Units 1–3. The parser builds the AST for you. |
| `src/Ast.hpp`, `src/Visitor.hpp`, `src/TreeWalker.hpp` | The node classes and the visitor interface from the slides. You read them; you do not change them. |
| `src/Diagnostics.hpp` | Collects errors and prints them sorted by position. |
| `src/Main.cpp` | The command line and the exit codes. |
| `tests/` | One test per checkpoint. Each test compares the output with an expected file. |
| `TypeChecker.cpp`: literals, unary and binary operators, `print`, `if`, `while`, blocks | The operator rules are the table of slide 20 and the code of slide 33. They are ready, so you can focus on the new ideas. |

## The Tiny language

Here is a complete Tiny program:

```text
var limit = 10;                       // the type of limit is inferred: int
var total = 0;
var i = 1;
while (true) {
    if (i > limit) {
        break;
    }
    var even = i - i / 2 * 2 == 0;    // bool
    total = total + (even ? i : 0);   // ?: chooses one of two values
    i = i + 1;
}
print total;
```

These are its static rules (what the checker must enforce):

- There are two types, `int` and `bool`, with **no** implicit conversions.
- `var x = e;` declares `x`. There is no type keyword: the type of `x` is the
  type of `e`. This is **type inference** (slide 18).
- There is **one scope**: every variable is global, even inside `{ }`. A name
  must be declared **before** it is used, and only **once**.
- `x = e;` needs `e` to have the type of `x`.
- `print e;` accepts an `int` or a `bool`.
- The condition of `if` and `while` must be `bool`.
- `c ? a : b` needs a `bool` condition and two branches of the same type.
- `break;` is only valid inside a `while`.
- Operators follow slide 20: `+ - * /` take `int` and give `int`; `< <= > >=`
  take `int` and give `bool`; `== !=` take two values of the same type and give
  `bool`; unary `-` takes `int`; `!` takes `bool`.

The full grammar is at the top of `src/Parser.hpp`. Comments start with `//`.

The provided code already reports these errors (yours come later, in each step):

| Rule | Message | Location |
|---|---|---|
| Operators | `operator '+' requires 'int' operands, got 'int' and 'bool'` | The binary node |
| Operators | `operator '==' requires operands of the same type, got 'int' and 'bool'` | The binary node |
| Operators | `operator '!' requires a 'bool' operand, got 'int'` | The operator |
| Conditions | `condition of 'if' must be 'bool', got 'int'` (also `'while'`) | The condition |

Every message is printed as `file:line:column: error: message`. A binary node
is located at the first token of its left operand. The comment at the top of
`src/Ast.hpp` lists the location of every node.

## Step 0. Build and look around (5 min)

You need CMake 3.20 or newer and a C++20 compiler (the same as Lab 2). From the
folder of this tutorial:

```sh
cd tiny-check
cmake -S . -B build
cmake --build build
./build/tiny-check --ast examples/trace.tiny
```

The last command parses the file and prints the AST, with no checking:

```text
Program
  VarDecl y
    Int 2
  VarDecl x
    Int 4
  Print
    Binary *
      Binary +
        Ident y
        Ident x
      Int 3
```

Now run the checker itself:

```sh
./build/tiny-check examples/trace.tiny
echo $?
```

It prints `TODO: Step 2b: TypeChecker::visit(const VarDecl&)` and exits with
code 4. That is correct: you have not written that part yet. The exit codes are:

| Exit | Meaning |
|---:|---|
| 0 | No errors (or `--ast` / `--uses` finished) |
| 1 | Syntax error: the checker does not run |
| 2 | One or more semantic errors |
| 4 | The program reached a `TODO` you have not written yet |
| 64 | Bad command line, or the file cannot be opened |

On Windows with Visual Studio, the program is in `build\Debug\tiny-check.exe`.

Take two minutes to read these files. They are the two patterns of slides
28–36:

- `src/Ast.hpp`: every node has `dump()`, a **virtual method** (pattern A: the
  operation lives inside the node). Every node also has a one-line `accept()`.
- `src/Visitor.hpp`: one `visit()` per node class (pattern B: the operation
  lives in a separate class).
- `src/TypeChecker.cpp`: find `visit(const BinaryExpr&)`. It is the code of
  slide 33: two recursive calls (the premises), then the result (the
  conclusion), and `Type::Error` to stop cascades.

**Checkpoint.** `--ast` prints the tree above. `ctest --test-dir build` runs 14
tests and all of them fail with `TODO`. They will pass one step at a time.

## Step 1. A first visitor: count variable reads (10 min)

**Goal:** `tiny-check --uses FILE` prints how many times each variable is
*read*, that is, how many `Ident` nodes use each name. For example, for this
program:

```text
var x = 1;
var y = x + x;
x = y * 2;
print x + y;
```

the output is `x: 3` and `y: 2`. Line 3 *writes* `x`. That is an `Assign`, not
an `Ident`, so it does not count.

This is a new **operation** on the AST. With the Visitor pattern you add it as
a new class, and you edit **zero** node classes (slide 34).

### 1a. Declare the class

Open `src/UseCounter.cpp`. Write a class `UseCounter` that derives from
`TreeWalker`. `TreeWalker` (in `src/TreeWalker.hpp`) is a visitor whose
`visit()` methods only visit the children. So your class inherits the whole
walk and overrides only the node it cares about:

```cpp
class UseCounter : public TreeWalker {
public:
    using TreeWalker::visit;                  // keep the other overloads visible
    void visit(const Ident& e) override;
    std::map<std::string, int> counts;        // name -> number of reads
};
```

About the `using` line: when a class declares one `visit` overload, it
*hides* the other overloads it inherits, and some compilers warn about it.
`using` makes them visible again.

### 1b. Count one read

Write the body of `visit(const Ident& e)`: add 1 to the count of `e.name`.
With a `std::map`, `counts[key]` creates the entry with the value `0` the
first time you use a key.

### 1c. Run the visitor

Complete `countUses()`. It creates a `UseCounter`, asks the program to accept
it, and returns the counts. Use `program.accept(counter)`, not a direct call.
This is the double dispatch of slide 32:

1. `Program::accept` calls `counter.visit(const Program&)`, which is
   `TreeWalker`'s version.
2. That `visit` calls `accept` on each statement, and each statement visits
   its children.
3. Every `Ident` in the tree ends up calling **your** `visit(const Ident&)`.

Remove the `todo(...)` line when you are done.

**Pitfall.** If you write `void visit(Ident& e)` (without `const`), the method
never runs: it is a different overload. `override` turns this mistake into a
compiler error. Always write it.

**Checkpoint.** From `tiny-check/`:

```sh
cmake --build build
./build/tiny-check --uses tests/cases/step1/uses.tiny
ctest --test-dir build -L step1 --output-on-failure
```

The first command prints `x: 3` and `y: 2`. The second command reports
`100% tests passed` for 2 tests. Notice that you did not touch `Ast.hpp`.

## Step 2. Symbols, type inference and decorations (20 min)

Now the real checker. Remember slide 12: during semantic analysis the symbol
table stores **metadata**, never values. A Tiny symbol has two pieces of
metadata. Both are already declared in `src/TypeChecker.hpp`:

```cpp
struct Symbol {
    Type type;                  // inferred from the initializer
    SourceLocation declaredAt;  // the location of the VarDecl
};
std::unordered_map<std::string, Symbol> symbols_;   // Γ: one scope only
```

There is one more member to know. `accept()` returns `void`, so every
`visit()` of an expression leaves its type in `result_` (slide 33). The helper
`check(e)` visits `e` and returns that type.

### 2a. Decorate the tree

Find `TypeChecker::check()` in `src/TypeChecker.cpp`. After `e.accept(*this)`,
`result_` holds the type of `e`. Store it in the node: every `Expr` has a field
`type` for this (`std::optional<Type>`, empty until the checker fills it).
This is how the AST becomes "AST + types" (slide 7): later phases can read
the type without computing it again.

`type` is declared `mutable` in `Ast.hpp`. The checker visits a `const` tree,
but it may still write this annotation.

**Checkpoint.** Literals and operators are already provided, so you can test
this alone:

```sh
cmake --build build
./build/tiny-check --types tests/cases/step2/types_literals.tiny
```

Every expression line ends with a type. For example, the first statement
prints `Binary * : int`. Before 2a, it printed `Binary * : ?`.

### 2b. Declare and use a variable

You write two methods. They are the two halves of every symbol table:
**declare** and **look up**.

**`visit(const Ident& e)`** reads a variable. Its rule is T-VAR (slide 21):

```text
    Γ(x) = T
  ------------   (T-VAR)
    Γ ⊢ x : T
```

- If `e.name` is in `symbols_`, the result is the symbol's type.
- If it is not, report `undeclared variable 'b'` (with the real name) at
  `e.loc()`, and the result is `Type::Error`.

A C++ reminder for searching a map without inserting anything:

```cpp
auto it = symbols_.find(e.name);
if (it == symbols_.end()) { /* not declared */ }
// otherwise it->second is the Symbol
```

**`visit(const VarDecl& s)`** declares a variable. The order of the work is
important:

1. **First** check the initializer with `check(*s.init)`. Its type becomes the
   variable's type. This is type inference: a **synthesized** attribute goes
   up from the initializer to the declaration (slide 18).
2. **Then** look for `s.name` in `symbols_`. If it is already there, report
   `'x' was already declared at 1:5` at `s.loc()`. The `1:5` is the
   `declaredAt` of the old symbol: use `toString(SourceLocation)` from
   `src/SourceLocation.hpp` to format it. Do **not** change the old symbol:
   the first declaration wins.
3. Otherwise add a `Symbol` with the inferred type and `s.loc()`.

Why initializer first? `var x = x + 1;` must report `undeclared variable 'x'`,
because `x` does not exist while its own initializer runs (slide 15).

Also declare the variable when the initializer's type is `Type::Error`. If you
skip it, every later use of the name adds an "undeclared" error: a cascade.

**Checkpoint.** `trace.tiny` and `infer.tiny` should now check without `TODO`:

```sh
cmake --build build
./build/tiny-check --types tests/cases/step2/infer.tiny
```

Compare the output with `tests/cases/step2/infer.out`. Look at
`VarDecl total`: its initializer is `Binary * : int`, so `total` is an `int`.
Then `Ident total : int` in the next statement shows that the inferred type
came back through the symbol table.

### 2c. Check an assignment

Write `visit(const Assign& s)`. The rule is T-ASSIGN (slide 21):

```text
    Γ(x) = T      Γ ⊢ e : T
  --------------------------   (T-ASSIGN)
        Γ ⊢ x = e  ok
```

- Always check the value `s.value`, even when the variable is unknown. The
  two problems are independent, so you report both.
- If `s.name` is not declared, report `undeclared variable 'c'` at `s.loc()`.
- If both types are known (neither is `Type::Error`) and they are different,
  report `cannot assign 'bool' to 'x' of type 'int'` at `s.loc()`. The value's
  type comes first, then the name, then the variable's type.
- If one of the types is `Type::Error`, say nothing: that error was already
  reported somewhere else.

**Checkpoint.**

```sh
cmake --build build
ctest --test-dir build -L step2 --output-on-failure
```

All 7 Step 2 tests pass. Look at one of them by hand. `cascade.tiny` is the
example of slide 26:

```sh
./build/tiny-check tests/cases/step2/cascade.tiny
```

```text
tests/cases/step2/cascade.tiny:1:9: error: operator '+' requires 'int' operands, got 'int' and 'bool'
```

The file has two lines, `var a = 1 + true + 2;` and `print a * 2;`, and you get
**one** message. `1 + true` is `Error`, so the second `+` stays silent. `a` is
declared with type `Error`, so `a * 2` stays silent too.

## Step 3. From a typing rule to code: `?:` (10 min)

Slide 22 says: *read the rules ≈ write the checker*. Each premise becomes a
recursive call on a child, the conditions on the types become `if`s, and the
conclusion becomes the result. You now do this for a rule that is not in the
slides. Here is the rule for `c ? a : b`:

```text
    Γ ⊢ c : bool      Γ ⊢ a : T      Γ ⊢ b : T
  --------------------------------------------   (T-COND)
              Γ ⊢ c ? a : b : T
```

The same letter `T` appears in two premises, as in T-EQ (slide 21): both
branches must have the **same** type, whatever it is.

Write `visit(const CondExpr& e)` in `src/TypeChecker.cpp`. The node has the
children `e.cond`, `e.thenExpr` and `e.elseExpr`. The first two premises look
like this:

```cpp
bool condOk = requireBool(*e.cond, "'?:'");  // premise 1 (reports its own error)
Type thenType = check(*e.thenExpr);          // premise 2
```

Then complete the rule:

- Premise 3: check `e.elseExpr`. Always check all three children, even if
  premise 1 failed. Their errors are independent.
- If a branch is `Type::Error`, the result is `Type::Error`, with no new
  message.
- If the branches have different types, report
  `branches of '?:' have different types: 'int' and 'bool'` (the `then` type
  first) at `e.elseExpr->loc()`, the branch that does not match. The result
  is `Type::Error`.
- Conclusion: if all three premises hold, the result is `T`. If any premise
  failed (including the condition), the result is `Type::Error`.

`requireBool` already formats the condition error as
`condition of '?:' must be 'bool', got 'int'`.

**Pitfall.** `result_` changes on **every** `check()` call, because each child
writes its own type there. Keep each child's type in a local variable, and
assign `result_` once, at the very end.

**Checkpoint.**

```sh
cmake --build build
ctest --test-dir build -L step3 --output-on-failure
./build/tiny-check tests/cases/step3/cond_errors.tiny
```

The 3 tests pass, and the last command prints exactly three errors. Line 4 is
`var c = x > 1 ? y : 2;`. It reports only `undeclared variable 'y'`, not a
branch mismatch, because the `then` branch is `Error`.

## Step 4. An inherited attribute: `break` outside a loop (10 min)

So far every attribute was **synthesized**: a type goes *up* from the children
to the parent (post-order). "Am I inside a loop?" is different. Slide 11 asks
exactly this question, and the answer is: **inherited**. The information comes
*down* from an ancestor, the `while`, to a `break` deep inside its body.

You keep an inherited attribute in a member of the checker. You set it before
you visit the children, and you restore it after. The header already has one
for you:

```cpp
int loopDepth_ = 0;   // how many loops enclose the current node
```

### 4a. Enter and leave a loop

In `visit(const While& s)`, the body is inside one more loop. Increase
`loopDepth_` just before the body is visited and decrease it just after. The
condition check stays as it is.

### 4b. Check `break`

Write `visit(const Break& s)`. If `loopDepth_` is `0`, report
`'break' outside of a loop` at `s.loc()`. Otherwise there is nothing to do.

**Pitfall.** Why a counter and not `bool inLoop_`? Look at this:

```text
while (i < 10) {
    while (true) { break; }
    if (i == 5) { break; }    // still inside the outer loop
    i = i + 1;
}
```

With a `bool`, the inner loop sets it back to `false` when it ends. Then the
second `break` looks like an error, but it is not. A counter (or saving and
restoring the old value) handles nested loops.

**Checkpoint.** Run all tests:

```sh
cmake --build build
ctest --test-dir build -L step4 --output-on-failure
ctest --test-dir build
```

The last command reports `100% tests passed, 0 tests failed out of 14`.

## Try it out

Run these from `tiny-check/`. Use `echo $?` right after a command to see its
exit code.

| Command | Expected result | Exit |
|---|---|---:|
| `./build/tiny-check examples/valid.tiny` | `no errors` | 0 |
| `./build/tiny-check examples/class_exercise.tiny` | The five errors shown at the top of this tutorial | 2 |
| `./build/tiny-check --types examples/trace.tiny` | The decorated tree shown at the top | 0 |
| `./build/tiny-check --uses examples/valid.tiny` | `big: 1`, `even: 1`, `i: 5`, `limit: 1`, `total: 4` | 0 |
| `./build/tiny-check examples/syntax_error.tiny` | `examples/syntax_error.tiny:2:1: syntax error: expected ';', found 'print'` | 1 |

Before you run `class_exercise.tiny`, try to predict each error and its
column, as in the class exercise. With a syntax error, the checker never
runs: the parser stops first (slide 7).

## Troubleshooting

- **`TODO: Step ...` and exit code 4.** The program reached a function that
  still calls `todo(...)`. Finish it and delete the `todo` line. A test can
  also show this when it needs a later step: almost every test after Step 1
  needs your `VarDecl` from Step 2b.
- **A test fails and shows "expected" and "actual" blocks.** Compare them line
  by line. Most failures are a small difference in the message text (quotes,
  word order) or in the location.
- **Right message, wrong column.** Check which location you used: `e.loc()`
  (the expression), `s.loc()` (the statement), or `e.elseExpr->loc()` (only
  for the branch mismatch).
- **An extra `undeclared variable 'a'` after another error.** You did not
  declare the variable when its initializer had type `Error` (Step 2b).
- **Two messages for one mistake.** Some rule reports an error even though an
  operand is already `Error`. Return `Type::Error` silently in that case.
- **`--uses` prints nothing.** Your `visit(const Ident&)` is not an override of
  the interface. Check the `const`, the `&` and the `override` keyword.
- **My code or the provided code?** If `--ast` prints the right tree, the
  lexer and parser are fine. The provided parts pass every test with a
  correct solution. If only the tests of your current step fail, look at the
  function of that step.

## Challenges

Try these after the tutorial, in order of difficulty.

1. **Write the rules (easy).** Write T-WHILE and T-BREAK in the notation of
   slide 19. To express "inside a loop", add the depth to the context:
   `Γ; d ⊢ s ok`. *It works when* your T-WHILE checks its body with `d + 1`
   and your T-BREAK has the premise `d > 0`.
2. **Unused variables (easy).** After checking, print
   `warning: variable 'x' is never read` for every symbol that does not
   appear in `countUses()`. Use its `declaredAt`. *Hint:* add a `warning()`
   to `Diagnostics`, and do not change the exit code for warnings. *It works
   when* a file with only `var x = 1;` prints one warning and exits with 0.
3. **Unreachable code (medium).** This is practice 1 of slide 38. Warn about
   a statement that comes after a `break` in the same block. *Hint:* in
   `visit(const Block&)`, remember whether the previous statement was a
   `Break` (`dynamic_cast` works on the statement). *It works when*
   `while (true) { break; print 1; }` warns at `print`.
4. **The other side of the expression problem (medium).** Add a statement
   `assert e;` that requires a `bool`. Count every file the compiler makes
   you change: lexer, parser, `Ast.hpp`, `Visitor.hpp`, `TreeWalker.hpp`,
   `TypeChecker`. Compare with Step 1, where you changed none (slide 36).
   *It works when* `assert 1 < 2;` gives `no errors` and `assert 3;` gives
   `condition of 'assert' must be 'bool', got 'int'`.

## Check your understanding

- `var a = 1 + true;` has an AST but fails here. Which phase rejects it, and why
  can't the grammar do it (slide 8)?
- Which attributes in your checker are synthesized, and which are inherited?
  Where does each one live in the code?
- Why must `VarDecl` check its initializer *before* it declares the name?
- What does the `Symbol` store, and what does it never store? What will the
  interpreter store instead (Tutorial 5)?
- To add `UseCounter` you changed zero node classes. What would you change to
  add a new kind of node?
