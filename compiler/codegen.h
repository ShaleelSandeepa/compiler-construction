#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"
#include "symtab.h"
#include <stdio.h>

// Register allocation scheme types
typedef enum {
    REG_STACK_BASED,    // Stack-based allocation
    REG_TAG_BASED       // Tag-based allocation
} RegisterAllocScheme;

// Memory usage scheme types
typedef enum {
    MEM_STACK_BASED,    // Stack-based memory management
    MEM_TAG_BASED       // Tag-based memory management
} MemoryUsageScheme;

// Instruction types for three-address code
typedef enum {
    OP_ASSIGN,          // x := y
    OP_ADD,             // x := y + z
    OP_SUB,             // x := y - z
    OP_MUL,             // x := y * z
    OP_DIV,             // x := y / z
    OP_AND,             // x := y && z
    OP_OR,              // x := y || z
    OP_NOT,             // x := !y
    OP_EQ,              // x := y == z
    OP_NE,              // x := y != z
    OP_LT,              // x := y < z
    OP_LE,              // x := y <= z
    OP_GT,              // x := y > z
    OP_GE,              // x := y >= z
    OP_GOTO,            // goto label
    OP_IF_FALSE,        // if_false x goto label
    OP_IF_TRUE,         // if_true x goto label
    OP_LABEL,           // label:
    OP_CALL,            // call function, n_params
    OP_PARAM,           // param x
    OP_RETURN,          // return x
    OP_READ,            // read x
    OP_WRITE,           // write x
    OP_LOAD,            // x := array[index]
    OP_STORE,           // array[index] := x
    OP_ALLOC,           // allocate memory
    OP_FREE,            // free memory
    OP_HALT,            // halt program
    OP_COMMENT          // comment line
} OpCode;

// Three-address code instruction
typedef struct Instruction {
    OpCode op;              // Operation code
    char *result;           // Result operand
    char *arg1;             // First argument
    char *arg2;             // Second argument
    char *label;            // Label for jumps/calls
    int line_num;           // Source line number for debugging
    struct Instruction *next; // Next instruction in list
} Instruction;

// Memory allocation entry for tracking variables
typedef struct MemoryEntry {
    char *name;             // Variable name
    char *type;             // Variable type
    int offset;             // Stack offset or tag
    int size;               // Size in bytes
    int is_temp;            // Is temporary variable
    struct MemoryEntry *next;
} MemoryEntry;

// Code generation context
typedef struct CodeGenContext {
    Instruction *code_head;     // Head of instruction list
    Instruction *code_tail;     // Tail for easy appending
    MemoryEntry *memory_head;   // Memory allocation table
    MemoryEntry *memory_tail;   // Tail of memory table
    
    int temp_count;             // Temporary variable counter
    int label_count;            // Label counter
    int stack_offset;           // Current stack offset
    int tag_counter;            // Tag counter for tag-based allocation
    
    RegisterAllocScheme reg_scheme;   // Register allocation scheme
    MemoryUsageScheme mem_scheme;     // Memory usage scheme
    
    Symbol *current_function;   // Current function being processed
    Symbol *current_class;      // Current class being processed
    
    FILE *output_file;          // Output file handle
    int instruction_count;      // Total instruction count
    int error_count;            // Code generation error count
} CodeGenContext;

// Main code generation functions
int generateCode(AstNode *ast, const char *output_file);
void initCodeGenContext(CodeGenContext *ctx, FILE *output, 
                       RegisterAllocScheme reg_scheme, MemoryUsageScheme mem_scheme);
void cleanupCodeGenContext(CodeGenContext *ctx);

// Code generation for AST nodes
void generateStatement(AstNode *node, CodeGenContext *ctx);
void generateExpression(AstNode *node, CodeGenContext *ctx, char **result);
void generateFunctionDef(AstNode *node, CodeGenContext *ctx);
void generateClassDecl(AstNode *node, CodeGenContext *ctx);
void generateImplDef(AstNode *node, CodeGenContext *ctx);

// Instruction emission
void emitInstruction(CodeGenContext *ctx, OpCode op, 
                    const char *result, const char *arg1, const char *arg2);
void emitLabel(CodeGenContext *ctx, const char *label);
void emitComment(CodeGenContext *ctx, const char *comment);

// Memory management
char* allocateTemp(CodeGenContext *ctx);
char* allocateVariable(CodeGenContext *ctx, const char *name, const char *type);
void deallocateTemp(CodeGenContext *ctx, const char *temp);
char* newLabel(CodeGenContext *ctx);

// Output functions
void outputInstructions(CodeGenContext *ctx);
void outputMemoryAllocation(CodeGenContext *ctx);
void outputCodeGenReport(CodeGenContext *ctx);

// Utility functions
const char* opCodeToString(OpCode op);
void codeGenError(CodeGenContext *ctx, const char *fmt, ...);

#endif