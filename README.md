# RPAL20

A C++ implementation of an interpreter for **RPAL** (Right-reference Pedagogical Algorithmic Language), built as a classic multi-phase pipeline:

```
Source (.rpal) → Lexer → Parser (AST) → Standardizer (ST) → CSE Machine → Output
```

## Project Structure

| File | Description |
|---|---|
| `lexer.h` / `lexer.cpp` | Tokenizes RPAL source into a stream of tokens |
| `parser.h` / `parser.cpp` | Recursive-descent parser that builds an Abstract Syntax Tree (AST) |
| `AST.h` / `AST.cpp` | AST node definitions and printing utilities |
| `standardizer.h` / `standardizer.cpp` | Converts the AST into a Standardized Tree (ST) |
| `CSE.h` / `CSE.cpp` | Control Stack Environment (CSE) machine that evaluates the standardized tree |
| `main.cpp` | Entry point wiring the phases together |
| `Makefile` | Build configuration |
| `rpal_test_programs/` | Sample RPAL programs (`rpal_XX`) with expected outputs (`output XX.test`) |
| `reprogramminglanguagestathread/` | Additional sample programs with AST and final-output traces |
| `Project Report.pdf` | Written project report |

## Building

Requires `g++` with C++17 support.

```bash
make
```

This produces an executable named `rpal20`.

To clean build artifacts:

```bash
make clean
```

## Usage

```bash
./rpal20 <filename>          # Lex, parse, standardize, and evaluate the program
./rpal20 -ast <filename>     # Lex and parse only, printing the AST
```

### Example

```bash
./rpal20 rpal_test_programs/rpal_01
```

Given `rpal_test_programs/rpal_01`:

```
let x = 1 and y = 2
in Print (x+y)
```

Output:

```
3
```

## Testing

The `rpal_test_programs/` directory contains numbered RPAL programs (`rpal_01` … `rpal_67`) alongside their expected outputs (`output01.test` … `output67.test`). You can run a program and diff it against the expected output, e.g.:

```bash
./rpal20 rpal_test_programs/rpal_01 | diff - rpal_test_programs/output01.test
```
