# 🔧 Compiler Construction Project

[![Build Status](https://img.shields.io/badge/build-passing-brightgreen)](.) 
[![Language](https://img.shields.io/badge/language-C-blue)](.)
[![License](https://img.shields.io/badge/license-MIT-green)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20Windows-lightgrey)](.)

A comprehensive **compiler front-end implementation** for a custom object-oriented programming language with class-based syntax. This project demonstrates the complete compilation pipeline from source code to intermediate code generation, featuring lexical analysis, syntax parsing, semantic validation, and code generation.

## 📋 Table of Contents

- [🔧 Compiler Construction Project](#-compiler-construction-project)
  - [📋 Table of Contents](#-table-of-contents)
  - [🎯 Project Overview](#-project-overview)
  - [✨ Key Features](#-key-features)
  - [🏗️ Architecture](#️-architecture)
  - [📚 Language Syntax](#-language-syntax)
    - [Class Declaration](#class-declaration)
    - [Class Implementation](#class-implementation)
  - [🚀 Quick Start](#-quick-start)
    - [Prerequisites](#prerequisites)
    - [Build Instructions](#build-instructions)
    - [Usage](#usage)
  - [📁 Project Structure](#-project-structure)
  - [🧪 Testing](#-testing)
  - [📊 Output Analysis](#-output-analysis)
  - [🔍 Semantic Analysis Rules](#-semantic-analysis-rules)
    - [Declaration Validation](#declaration-validation)
    - [Type Checking](#type-checking)
    - [Function Validation](#function-validation)
  - [🛠️ Implementation Details](#️-implementation-details)
  - [📈 Future Enhancements](#-future-enhancements)
  - [🤝 Contributing](#-contributing)

## 🎯 Project Overview

This compiler implements the **frontend phases** of compilation for a custom object-oriented language with C-like syntax and Java-like class structure. The compiler processes source code through multiple phases to generate three-address intermediate code, providing comprehensive error reporting and symbol table management.

## ✨ Key Features

- **🔤 Lexical Analysis**: Tokenization with comprehensive symbol table management
- **📝 Syntax Analysis**: Recursive descent parser with AST generation
- **🧠 Semantic Analysis**: Type checking, scope validation, and error reporting
- **⚡ Code Generation**: Three-address intermediate code generation
- **📊 Comprehensive Output**: Detailed logs for each compilation phase
- **🎯 Error Handling**: Informative error messages with line/column tracking
- **🔧 Modular Design**: Clean separation of compilation phases

## 🏗️ Architecture

```
┌─────────────────┐
│   📄 Source     │
│     Code        │
└─────────┬───────┘
          │
          ▼
┌─────────────────┐
│ 🔤 Lexical      │ ✅ Implemented
│    Analysis     │
│   (Scanner)     │
└─────────┬───────┘
          │
          ▼
┌─────────────────┐
│ 📝 Syntax       │ ✅ Implemented  
│   Analysis      │
│   (Parser)      │
└─────────┬───────┘
          │
          ▼
┌─────────────────┐
│ 🧠 Semantic     │ ✅ Implemented
│   Analysis      │
│ (Type Checker)  │
└─────────┬───────┘
          │
          ▼
┌─────────────────┐
│ ⚡ Intermediate │ ✅ Implemented
│ Code Generation │
│ (Three-Address) │
└─────────┬───────┘
          │
          ▼
┌─────────────────┐
│ 🔧 Optimization │ 🔮 Future Work
│    Backend      │
└─────────┬───────┘
          │
          ▼
┌─────────────────┐
│ 💻 Machine      │ 🔮 Future Work
│    Code         │
└─────────────────┘
```

## 📚 Language Syntax

The compiler supports a custom object-oriented language with the following syntax:

### Class Declaration
```cpp
class ClassName {
    public func functionName(param1: type, param2: type) => returnType;
    public constructor();
};
```

### Class Implementation
```cpp
implement ClassName {
    func functionName(param1: type, param2: type) => returnType {
        local variableName : type;
        // Function body
        return value;
    }
}
```

**Supported Types**: `integer`, `float`, `void`

## 🚀 Quick Start

### Prerequisites

- **GCC Compiler** (C11 standard)
- **Flex** (Fast Lexical Analyzer)
- **Make** build system
- **Unix-like environment** (Linux/WSL/macOS)

### Build Instructions

```bash
# Clone the repository
git clone https://github.com/yourusername/compiler-construction.git
cd compiler-construction/compiler

# Build the compiler
make clean all
```

### Usage

```bash
# Compile a source file
./parser test/valid5.txt

# With custom output paths
./parser input.txt code.txt ast.txt derivation.txt semantic.txt symbols.txt

# View compilation results
ls out/
```

## 📁 Project Structure

```
compiler-construction/
├── 📄 README.md                 # This file
├── 🎨 compiler_diagram.xml      # Architecture diagram
└── compiler/                    # Main compiler source
    ├── 🔧 Build System
    │   ├── Makefile             # Build configuration
    │   └── compiler.sh          # Build script
    ├── 🧠 Core Components
    │   ├── main.c               # Entry point
    │   ├── scanner.l            # Lexical analyzer (Flex)
    │   ├── parser.{c,h}         # Syntax parser
    │   ├── ast.{c,h}            # Abstract Syntax Tree
    │   ├── semantic.{c,h}       # Semantic analyzer
    │   ├── symtab.{c,h}         # Symbol table
    │   ├── codegen.{c,h}        # Code generator
    │   └── tokens.{c,h}         # Token definitions
    ├── 🧪 Test Suite
    │   ├── valid1-5.txt         # Valid test cases
    │   ├── invalid1-5.txt       # Invalid test cases
    │   └── codegen_1-5.txt      # Code generation tests
    └── 🔧 Utilities
        ├── utils.h              # Common utilities
        ├── loadtest.sh          # Load testing script
        └── test_fixes.sh        # Test validation script
```

## 🧪 Testing

The project includes comprehensive test suites:

```bash
# Run all tests
./test_fixes.sh

# Test specific cases
./parser test/valid1.txt    # Basic class declaration
./parser test/valid5.txt    # Complex nested functions
./parser test/invalid1.txt  # Error handling tests

# Load testing
./loadtest.sh
```

## 📊 Output Analysis

After compilation, analyze the generated outputs:

| File | Description |
|------|-------------|
| `out/derivation.txt` | Parse tree derivation steps |
| `out/ast_traversal.txt` | Abstract syntax tree traversal log |
| `out/symbol_table.txt` | Symbol table with scope information |
| `out/semantic_errors.txt` | Semantic validation errors |
| `out/generated_code.txt` | Three-address intermediate code |

## 🔍 Semantic Analysis Rules

### Declaration Validation
- ✅ Class redeclaration prevention
- ✅ Function signature validation  
- ✅ Variable scope checking
- ✅ Attribute declaration validation

### Type Checking
- ✅ Assignment type compatibility
- ✅ Function return type validation
- ✅ Parameter type matching
- ✅ Expression type validation

### Function Validation
- ✅ Implementation-declaration consistency
- ✅ Parameter count/name/type matching
- ✅ Return type verification
- ✅ Function call validation

## 🛠️ Implementation Details

- **Scanner**: Built with Flex, supports comprehensive tokenization
- **Parser**: Recursive descent with error recovery
- **AST**: Tree-based intermediate representation
- **Symbol Table**: Hierarchical scope management
- **Code Generator**: Three-address code with basic optimizations
- **Error Handling**: Line/column tracking with descriptive messages

## 📈 Future Enhancements

- 🔮 **Code Optimization**: Dead code elimination, constant folding
- 🔮 **Target Code Generation**: x86/ARM assembly generation  
- 🔮 **Extended Language Features**: Inheritance, polymorphism
- 🔮 **IDE Integration**: Language server protocol support
- 🔮 **Advanced Optimizations**: Loop optimization, register allocation

## 🤝 Contributing

Contributions are welcome! Please feel free to submit issues, fork the repository, and create pull requests for any improvements.

---

**Built with ❤️ for learning compiler construction fundamentals**