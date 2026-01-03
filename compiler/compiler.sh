#!/bin/bash

# Code Generation Test Script for Compiler Design Project
# Test3 Directory - Complete Compiler with Code Generation

echo "=== Compiler Construction Project - Code Generation Phase ==="
echo "Test3 Directory - Lexical, Syntax, Semantic Analysis + Code Generation"
echo ""

# Create output directory if it doesn't exist
mkdir -p out

# Clean previous builds
echo "Cleaning previous builds..."
make clean 2>/dev/null || echo "No previous build to clean"

# Build the compiler
echo ""
echo "Building compiler with code generation..."
make

if [ $? -eq 0 ]; then
    echo ""
    echo "✓ Build successful!"
    echo ""
    echo "Testing with valid input files..."
    echo ""
    
    # Test with valid files
    for i in 1 2 3 4 5; do
        if [ -f "test/valid${i}.txt" ]; then
            echo "--- Testing valid${i}.txt ---"
            ./parser test/valid${i}.txt out/derivation_${i}.txt out/ast_${i}.txt out/code_${i}.txt
            echo ""
            
            # Show generated code if successful
            if [ -f "out/code_${i}.txt" ]; then
                echo "Generated code preview for valid${i}.txt:"
                head -30 out/code_${i}.txt
                echo ""
            fi
        fi
    done
    
    # Test with demo file if it exists
    if [ -f "test/codegen_demo.txt" ]; then
        echo "--- Testing codegen_demo.txt ---"
        ./parser test/codegen_demo.txt out/demo_derivation.txt out/demo_ast.txt out/demo_code.txt
        echo ""
        
        if [ -f "out/demo_code.txt" ]; then
            echo "Generated code for demo:"
            cat out/demo_code.txt
            echo ""
        fi
    fi
    
    echo ""
    echo "=== Code Generation Implementation Summary ==="
    echo ""
    echo "✓ Created codegen.h - Code generation interface"
    echo "✓ Created codegen.c - Three-address code generation"
    echo "✓ Updated main.c - Added code generation phase"
    echo "✓ Updated parser.h/.c - Integrated with parsing pipeline" 
    echo "✓ Updated Makefile - Added codegen compilation"
    echo ""
    echo "Features implemented:"
    echo "- Register allocation scheme: Stack-based and Tag-based"
    echo "- Memory usage scheme: Stack-based and Tag-based" 
    echo "- Three-address code generation"
    echo "- AST traversal with semantic actions"
    echo "- Memory allocation tracking"
    echo "- Instruction generation for:"
    echo "  * Arithmetic expressions"
    echo "  * Assignment statements"
    echo "  * Function calls"
    echo "  * Control flow (if, while)"
    echo "  * I/O operations (read, write)"
    echo ""
    echo "Output files generated:"
    echo "- Derivation trace"
    echo "- AST traversal log"
    echo "- Symbol table"
    echo "- Generated three-address code"
    echo "- Memory allocation table"
    echo ""
else
    echo ""
    echo "✗ Build failed. Please check for compilation errors."
    echo ""
    echo "Common issues to check:"
    echo "- Make sure all header files are present"
    echo "- Check if flex/bison tools are available"
    echo "- Verify GCC is properly installed"
    echo ""
    echo "Manual compilation command:"
    echo "gcc -Wall -Wextra -std=c11 -O2 -o parser lex.yy.o tokens.o parser.o main.o ast.o symtab.o semantic.o codegen.o"
fi

echo ""
echo "Test script completed."