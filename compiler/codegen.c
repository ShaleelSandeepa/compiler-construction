#include "codegen.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

// Forward declarations for internal functions
static void generateProg(AstNode *node, CodeGenContext *ctx);
static void generateAssignment(AstNode *node, CodeGenContext *ctx);
static void generateFunctionCall(AstNode *node, CodeGenContext *ctx, char **result);
static void generateIfStatement(AstNode *node, CodeGenContext *ctx);
static void generateWhileStatement(AstNode *node, CodeGenContext *ctx);
static void generateReturnStatement(AstNode *node, CodeGenContext *ctx);
static void generateReadStatement(AstNode *node, CodeGenContext *ctx);
static void generateWriteStatement(AstNode *node, CodeGenContext *ctx);
static void generateArithmeticExpression(AstNode *node, CodeGenContext *ctx, char **result);
static void generateVariable(AstNode *node, CodeGenContext *ctx, char **result);
static void generateLiteral(AstNode *node, CodeGenContext *ctx, char **result);
static void generateBinaryOp(AstNode *node, CodeGenContext *ctx, char **result);
static OpCode tokenToOpCode(int token_type);

// Main code generation entry point
int generateCode(AstNode *ast, const char *output_file) {
    if (!ast) {
        fprintf(stderr, "Error: No AST provided for code generation\n");
        return 1;
    }

    FILE *output = fopen(output_file ? output_file : "out/generated_code.txt", "w");
    if (!output) {
        fprintf(stderr, "Error: Failed to open code output file: %s\n", 
                output_file ? output_file : "out/generated_code.txt");
        return 1;
    }

    CodeGenContext ctx;
    // Initialize with stack-based allocation schemes (can be changed as needed)
    initCodeGenContext(&ctx, output, REG_STACK_BASED, MEM_STACK_BASED);

    fprintf(stdout, "\n=== CODE GENERATION PHASE ===\n");
    fprintf(stdout, "Register allocation scheme: %s\n", 
            ctx.reg_scheme == REG_STACK_BASED ? "Stack-based" : "Tag-based");
    fprintf(stdout, "Memory usage scheme: %s\n", 
            ctx.mem_scheme == MEM_STACK_BASED ? "Stack-based" : "Tag-based");

    // Generate code for the entire program
    generateProg(ast, &ctx);

    // Output results
    outputCodeGenReport(&ctx);
    outputInstructions(&ctx);
    outputMemoryAllocation(&ctx);

    int error_count = ctx.error_count;
    cleanupCodeGenContext(&ctx);
    fclose(output);

    if (error_count == 0) {
        fprintf(stdout, "Code generation completed successfully!\n");
        fprintf(stdout, "Generated code written to: %s\n", 
                output_file ? output_file : "out/generated_code.txt");
    } else {
        fprintf(stdout, "Code generation finished with %d error(s)\n", error_count);
    }

    return error_count;
}

// Initialize code generation context
void initCodeGenContext(CodeGenContext *ctx, FILE *output, 
                       RegisterAllocScheme reg_scheme, MemoryUsageScheme mem_scheme) {
    ctx->code_head = NULL;
    ctx->code_tail = NULL;
    ctx->memory_head = NULL;
    ctx->memory_tail = NULL;
    
    ctx->temp_count = 0;
    ctx->label_count = 0;
    ctx->stack_offset = 0;
    ctx->tag_counter = 0;
    
    ctx->reg_scheme = reg_scheme;
    ctx->mem_scheme = mem_scheme;
    
    ctx->current_function = NULL;
    ctx->current_class = NULL;
    
    ctx->output_file = output;
    ctx->instruction_count = 0;
    ctx->error_count = 0;
}

// Cleanup code generation context
void cleanupCodeGenContext(CodeGenContext *ctx) {
    // Free instruction list
    Instruction *instr = ctx->code_head;
    while (instr) {
        Instruction *next = instr->next;
        free(instr->result);
        free(instr->arg1);
        free(instr->arg2);
        free(instr->label);
        free(instr);
        instr = next;
    }

    // Free memory allocation table
    MemoryEntry *mem = ctx->memory_head;
    while (mem) {
        MemoryEntry *next = mem->next;
        free(mem->name);
        free(mem->type);
        free(mem);
        mem = next;
    }
}

// Generate code for the main program node
static void generateProg(AstNode *node, CodeGenContext *ctx) {
    if (!node || node->kind != AST_PROG) {
        codeGenError(ctx, "Invalid program node");
        return;
    }

    emitComment(ctx, "=== PROGRAM START ===");
    
    // Process all children AND their siblings (parser uses sibling-linked lists)
    for (int i = 0; i < node->childCount; i++) {
        AstNode *child = node->children[i];
        
        // Traverse the sibling chain
        while (child) {
            switch (child->kind) {
                case AST_CLASS_DECL:
                    generateClassDecl(child, ctx);
                    break;
                case AST_IMPL_DEF:
                    generateImplDef(child, ctx);
                    break;
                case AST_FUNC_DEF:
                    generateFunctionDef(child, ctx);
                    break;
                default:
                    // Handle other top-level constructs
                    break;
            }
            child = child->sibling;
        }
    }
    
    emitInstruction(ctx, OP_HALT, NULL, NULL, NULL);
    emitComment(ctx, "=== PROGRAM END ===");
}

// Generate code for class declarations
void generateClassDecl(AstNode *node, CodeGenContext *ctx) {
    if (!node || node->kind != AST_CLASS_DECL) return;
    
    // For now, class declarations just generate comments
    // In a full implementation, this would handle vtable setup, etc.
    char comment[512];  // Increased buffer size to accommodate longer names
    if (node->childCount > 0 && node->children[0]->kind == AST_ID) {
        // Safely format the comment with bounds checking
        int written = snprintf(comment, sizeof(comment), "Class declaration: %.450s", 
                node->children[0]->tok.lexeme);
        if (written >= 0 && written < (int)sizeof(comment)) {
            emitComment(ctx, comment);
        } else {
            emitComment(ctx, "Class declaration: <name too long>");
        }
    }
}

// Generate code for class implementations
void generateImplDef(AstNode *node, CodeGenContext *ctx) {
    if (!node || node->kind != AST_IMPL_DEF) return;
    
    // The class name is in the token of the IMPL_DEF node itself
    char comment[512];
    int written = snprintf(comment, sizeof(comment), "Implementation: %.450s", node->tok.lexeme);
    if (written >= 0 && written < (int)sizeof(comment)) {
        emitComment(ctx, comment);
    } else {
        emitComment(ctx, "Implementation: <name too long>");
    }
    
    ctx->current_class = node->sym; // Set current class context
    
    // Process all function definitions in the implementation
    // funcDefList returns sibling-linked nodes as children
    for (int i = 0; i < node->childCount; i++) {
        AstNode *funcDef = node->children[i];
        while (funcDef) {
            if (funcDef->kind == AST_FUNC_DEF) {
                generateFunctionDef(funcDef, ctx);
            }
            funcDef = funcDef->sibling;
        }
    }
    
    ctx->current_class = NULL; // Reset class context
}

// Generate code for function definitions
void generateFunctionDef(AstNode *node, CodeGenContext *ctx) {
    if (!node || node->kind != AST_FUNC_DEF) return;
    
    // Find function name from func_head
    char *func_name = NULL;
    AstNode *func_head = NULL;
    
    // First child should be AST_FUNC_HEAD
    if (node->childCount > 0 && node->children[0]->kind == AST_FUNC_HEAD) {
        func_head = node->children[0];
        
        // Function name is in the token of func_head itself
        if (func_head->tok.lexeme[0] != '\0') {
            func_name = func_head->tok.lexeme;
        }
        
        // Or it might be stored as an ID child (for regular functions)
        if (!func_name || strcmp(func_name, "func") == 0 || strcmp(func_name, "constructor") == 0) {
            for (int j = 0; j < func_head->childCount; j++) {
                if (func_head->children[j]->kind == AST_ID) {
                    func_name = func_head->children[j]->tok.lexeme;
                    break;
                }
            }
        }
    }
    
    if (!func_name) {
        codeGenError(ctx, "Function definition missing name");
        return;
    }
    
    // Generate function label and setup
    ctx->current_function = node->sym;
    emitLabel(ctx, func_name);
    
    char comment[512];
    int written = snprintf(comment, sizeof(comment), "Function: %.450s", func_name);
    if (written >= 0 && written < (int)sizeof(comment)) {
        emitComment(ctx, comment);
    } else {
        emitComment(ctx, "Function: <name too long>");
    }
    
    // Allocate memory for function parameters
    // Parameters are stored as sibling-linked F_PARAMS nodes
    if (func_head) {
        for (int j = 0; j < func_head->childCount; j++) {
            AstNode *param = func_head->children[j];
            
            // Traverse the sibling chain of F_PARAMS nodes
            while (param && param->kind == AST_F_PARAMS) {
                // Parameter name is in the F_PARAMS node's token
                char *param_name = param->tok.lexeme;
                char *param_type = NULL;
                
                // TYPE is a child of F_PARAMS
                for (int k = 0; k < param->childCount; k++) {
                    if (param->children[k]->kind == AST_TYPE) {
                        param_type = param->children[k]->tok.lexeme;
                        break;
                    }
                }
                
                if (param_name && param_name[0] != '\0' && param_type) {
                    allocateVariable(ctx, param_name, param_type);
                }
                
                // Move to the next parameter in the sibling chain
                param = param->sibling;
            }
        }
    }
    
    // Process function body: children after func_head are statements/declarations
    // They are returned as sibling-linked lists from varDeclOrStmtList
    int has_explicit_return = 0;
    for (int i = 1; i < node->childCount; i++) {
        AstNode *stmt = node->children[i];
        while (stmt) {
            if (stmt->kind == AST_RETURN_STMT) {
                has_explicit_return = 1;
            }
            generateStatement(stmt, ctx);
            stmt = stmt->sibling;
        }
    }
    
    // Only add return if function doesn't already have one
    if (!has_explicit_return) {
        // Default return for void functions
        emitInstruction(ctx, OP_RETURN, NULL, NULL, NULL);
    }
    
    ctx->current_function = NULL;
}

// Generate code for statements
void generateStatement(AstNode *node, CodeGenContext *ctx) {
    if (!node) return;
    
    switch (node->kind) {
        case AST_ASSIGN:
            generateAssignment(node, ctx);
            break;
        case AST_IF_STMT:
            generateIfStatement(node, ctx);
            break;
        case AST_WHILE_STMT:
            generateWhileStatement(node, ctx);
            break;
        case AST_RETURN_STMT:
            generateReturnStatement(node, ctx);
            break;
        case AST_READ_STMT:
            generateReadStatement(node, ctx);
            break;
        case AST_WRITE_STMT:
            generateWriteStatement(node, ctx);
            break;
        case AST_F_CALL: {
            char *temp_result;
            generateFunctionCall(node, ctx, &temp_result);
            break;
        }
        case AST_VAR_DECL:
        case AST_LOCAL_VAR_DECL:
            // Variable declarations - allocate memory for them
            {
                char *var_name = node->tok.lexeme;  // Variable name is in the node's token
                char *var_type = NULL;
                
                // Find the type child
                for (int i = 0; i < node->childCount; i++) {
                    if (node->children[i]->kind == AST_TYPE) {
                        var_type = node->children[i]->tok.lexeme;
                        break;
                    }
                }
                
                if (var_name && var_name[0] != '\0' && var_type) {
                    allocateVariable(ctx, var_name, var_type);
                }
            }
            break;
        case AST_STAT_BLOCK:
        case AST_BLOCK:
            // Process all statements in block (including siblings)
            for (int i = 0; i < node->childCount; i++) {
                AstNode *stmt = node->children[i];
                while (stmt) {
                    generateStatement(stmt, ctx);
                    stmt = stmt->sibling;
                }
            }
            break;
        default:
            // Handle other statement types or recurse into children
            for (int i = 0; i < node->childCount; i++) {
                AstNode *child = node->children[i];
                while (child) {
                    generateStatement(child, ctx);
                    child = child->sibling;
                }
            }
            break;
    }
}

// Generate assignment statements
static void generateAssignment(AstNode *node, CodeGenContext *ctx) {
    if (!node || node->kind != AST_ASSIGN || node->childCount < 2) {
        codeGenError(ctx, "Invalid assignment statement");
        return;
    }
    
    // Get left-hand side (variable)
    AstNode *lhs = node->children[0];
    AstNode *rhs = node->children[1];
    
    char *lhs_result = NULL;
    char *rhs_result = NULL;
    
    // Generate code for right-hand side expression first
    generateExpression(rhs, ctx, &rhs_result);
    
    // Generate code for left-hand side variable
    if (lhs->kind == AST_VARIABLE) {
        generateVariable(lhs, ctx, &lhs_result);
    } else {
        codeGenError(ctx, "Left-hand side of assignment must be a variable");
        return;
    }
    
    if (lhs_result && rhs_result) {
        // If rhs is a literal, first assign to temp, then to variable
        if (rhs->kind == AST_INTLIT || rhs->kind == AST_FLOATLIT) {
            char *temp = allocateTemp(ctx);
            emitInstruction(ctx, OP_ASSIGN, temp, rhs_result, NULL);
            emitInstruction(ctx, OP_ASSIGN, lhs_result, temp, NULL);
        } else {
            emitInstruction(ctx, OP_ASSIGN, lhs_result, rhs_result, NULL);
        }
    }
}

// Generate expressions and return result location
void generateExpression(AstNode *node, CodeGenContext *ctx, char **result) {
    if (!node || !result) return;
    
    switch (node->kind) {
        case AST_INTLIT:
        case AST_FLOATLIT:
            generateLiteral(node, ctx, result);
            break;
        case AST_ID:
        case AST_VARIABLE:
            generateVariable(node, ctx, result);
            break;
        case AST_BINOP:
        case AST_ARITH_EXPR:
        case AST_TERM:
            generateBinaryOp(node, ctx, result);
            break;
        case AST_F_CALL:
            generateFunctionCall(node, ctx, result);
            break;
        default:
            // Try to handle as arithmetic expression
            generateArithmeticExpression(node, ctx, result);
            break;
    }
}

// Generate binary operations
static void generateBinaryOp(AstNode *node, CodeGenContext *ctx, char **result) {
    if (!node || node->kind != AST_BINOP) {
        *result = NULL;
        return;
    }
    
    // Parser structure after arithExpr sets children[0]:
    // children[0] = LEFT operand (set by arithExpr/term directly)
    // children[1] = RIGHT operand (added by addChild in _prime)
    // children[2] = nested BINOP (if exists, added by addChild in _prime)
    
    char *left_result = NULL;
    char *right_result = NULL;
    
    // Parser now correctly builds: child[0] = left operand, child[1] = right operand
    
    // Get left operand from child[0]
    if (node->childCount > 0) {
        generateExpression(node->children[0], ctx, &left_result);
    }
    
    // Get right operand from child[1]
    if (node->childCount > 1) {
        generateExpression(node->children[1], ctx, &right_result);
    }
    
    // Generate this operation: result := left op right
    if (left_result && right_result) {
        *result = allocateTemp(ctx);
        OpCode op = tokenToOpCode(node->op);
        emitInstruction(ctx, op, *result, left_result, right_result);
    } else if (left_result) {
        *result = left_result;
    } else if (right_result) {
        *result = right_result;
    } else {
        *result = NULL;
        return;
    }
    
    // If there's a nested operation in child[2], the result becomes the left operand for it
    if (node->childCount > 2 && node->children[2] && node->children[2]->kind == AST_BINOP) {
        AstNode *nested = node->children[2];
        
        // The nested BINOP has:
        // children[0] should be our result (but parser may not have set it correctly)
        // children[1] is the next operand
        char *nested_right = NULL;
        
        if (nested->childCount > 1) {
            generateExpression(nested->children[1], ctx, &nested_right);
        }
        
        if (*result && nested_right) {
            char *final_result = allocateTemp(ctx);
            OpCode nested_op = tokenToOpCode(nested->op);
            emitInstruction(ctx, nested_op, final_result, *result, nested_right);
            *result = final_result;
            
            // Continue with further nested operations
            if (nested->childCount > 2 && nested->children[2]) {
                char *continuation = NULL;
                generateBinaryOp(nested->children[2], ctx, &continuation);
                if (continuation) {
                    *result = continuation;
                }
            }
        }
    }
}

// Generate arithmetic expressions
static void generateArithmeticExpression(AstNode *node, CodeGenContext *ctx, char **result) {
    if (!node) {
        *result = NULL;
        return;
    }
    
    // If it's a simple operand, delegate to appropriate handler
    if (node->childCount == 1) {
        generateExpression(node->children[0], ctx, result);
        return;
    }
    
    // If it has multiple children, it's likely a binary operation
    if (node->childCount >= 2) {
        generateBinaryOp(node, ctx, result);
        return;
    }
    
    *result = NULL;
}

// Generate variable references
static void generateVariable(AstNode *node, CodeGenContext *ctx, char **result) {
    (void)ctx;  // Unused parameter
    
    if (!node) {
        *result = NULL;
        return;
    }
    
    if (node->kind == AST_ID) {
        *result = strdup(node->tok.lexeme);
        return;
    }
    
    if (node->kind == AST_VARIABLE) {
        // VARIABLE node has ID/SELF as first child, with potential siblings for nesting
        if (node->childCount > 0) {
            AstNode *idNode = node->children[0];
            if (idNode->kind == AST_ID || idNode->kind == AST_SELF) {
                // For now, just use the first identifier
                // Full implementation would handle member access, array indices, etc.
                *result = strdup(idNode->tok.lexeme);
                return;
            }
        }
    }
    
    *result = NULL;
}

// Generate literal values
static void generateLiteral(AstNode *node, CodeGenContext *ctx, char **result) {
    (void)ctx;  // Unused parameter
    
    if (!node) {
        *result = NULL;
        return;
    }
    
    *result = strdup(node->tok.lexeme);
}

// Generate function calls
static void generateFunctionCall(AstNode *node, CodeGenContext *ctx, char **result) {
    if (!node || node->kind != AST_F_CALL) {
        *result = NULL;
        return;
    }
    
    // Find function name and parameters
    char *func_name = NULL;
    AstNode *params = NULL;
    
    for (int i = 0; i < node->childCount; i++) {
        if (node->children[i]->kind == AST_ID) {
            func_name = node->children[i]->tok.lexeme;
        } else if (node->children[i]->kind == AST_A_PARAMS) {
            params = node->children[i];
        }
    }
    
    if (!func_name) {
        codeGenError(ctx, "Function call missing name");
        *result = NULL;
        return;
    }
    
    // Generate parameters (aParams returns sibling-linked nodes)
    int param_count = 0;
    if (params) {
        AstNode *param = params;
        while (param) {
            // Each A_PARAMS node has the expression as its child
            if (param->childCount > 0) {
                char *param_result = NULL;
                generateExpression(param->children[0], ctx, &param_result);
                if (param_result) {
                    emitInstruction(ctx, OP_PARAM, param_result, NULL, NULL);
                    param_count++;
                }
            }
            param = param->sibling;
        }
    }
    
    // Generate call instruction
    *result = allocateTemp(ctx);
    char param_str[32];  // Increased size for safety
    int written = snprintf(param_str, sizeof(param_str), "%d", param_count);
    if (written >= 0 && written < (int)sizeof(param_str)) {
        emitInstruction(ctx, OP_CALL, *result, func_name, param_str);
    } else {
        emitInstruction(ctx, OP_CALL, *result, func_name, "0");
    }
}

// Generate if statements
static void generateIfStatement(AstNode *node, CodeGenContext *ctx) {
    if (!node || node->kind != AST_IF_STMT) return;
    
    char *else_label = newLabel(ctx);
    char *end_label = newLabel(ctx);
    
    // Structure: child[0] = condition, child[1] = THEN node, child[2] = ELSE node
    AstNode *condition = NULL;
    AstNode *then_node = NULL;
    AstNode *else_node = NULL;
    
    if (node->childCount > 0) condition = node->children[0];
    if (node->childCount > 1) then_node = node->children[1];
    if (node->childCount > 2) else_node = node->children[2];
    
    // Generate condition
    if (condition) {
        char *cond_result = NULL;
        generateExpression(condition, ctx, &cond_result);
        if (cond_result) {
            emitInstruction(ctx, OP_IF_FALSE, NULL, cond_result, else_label);
        }
    }
    
    // Generate then block (THEN node wraps the statement(s))
    if (then_node && then_node->kind == AST_THEN) {
        // Process all children and their siblings
        for (int i = 0; i < then_node->childCount; i++) {
            AstNode *stmt = then_node->children[i];
            while (stmt) {
                generateStatement(stmt, ctx);
                stmt = stmt->sibling;
            }
        }
    } else if (then_node) {
        generateStatement(then_node, ctx);
    }
    
    emitInstruction(ctx, OP_GOTO, NULL, end_label, NULL);
    emitLabel(ctx, else_label);
    
    // Generate else block (ELSE node wraps the statement(s))
    if (else_node && else_node->kind == AST_ELSE) {
        // Process all children and their siblings
        for (int i = 0; i < else_node->childCount; i++) {
            AstNode *stmt = else_node->children[i];
            while (stmt) {
                generateStatement(stmt, ctx);
                stmt = stmt->sibling;
            }
        }
    } else if (else_node) {
        generateStatement(else_node, ctx);
    }
    
    emitLabel(ctx, end_label);
}

// Generate while statements
static void generateWhileStatement(AstNode *node, CodeGenContext *ctx) {
    if (!node || node->kind != AST_WHILE_STMT) return;
    
    char *loop_label = newLabel(ctx);
    char *end_label = newLabel(ctx);
    
    emitLabel(ctx, loop_label);
    
    // child[0] = condition, child[1] = BLOCK node with statements
    AstNode *condition = NULL;
    AstNode *body_block = NULL;
    
    if (node->childCount > 0) condition = node->children[0];
    if (node->childCount > 1) body_block = node->children[1];
    
    // Generate condition
    if (condition) {
        char *cond_result = NULL;
        generateExpression(condition, ctx, &cond_result);
        if (cond_result) {
            emitInstruction(ctx, OP_IF_FALSE, NULL, cond_result, end_label);
        }
    }
    
    // Generate loop body (BLOCK node contains statements as children with siblings)
    if (body_block && body_block->kind == AST_BLOCK) {
        for (int i = 0; i < body_block->childCount; i++) {
            AstNode *stmt = body_block->children[i];
            while (stmt) {
                generateStatement(stmt, ctx);
                stmt = stmt->sibling;
            }
        }
    } else if (body_block) {
        generateStatement(body_block, ctx);
    }
    
    emitInstruction(ctx, OP_GOTO, NULL, loop_label, NULL);
    emitLabel(ctx, end_label);
}

// Generate return statements
static void generateReturnStatement(AstNode *node, CodeGenContext *ctx) {
    if (!node || node->kind != AST_RETURN_STMT) return;
    
    if (node->childCount > 0) {
        char *return_result = NULL;
        generateExpression(node->children[0], ctx, &return_result);
        emitInstruction(ctx, OP_RETURN, return_result, NULL, NULL);
    } else {
        emitInstruction(ctx, OP_RETURN, NULL, NULL, NULL);
    }
}

// Generate read statements
static void generateReadStatement(AstNode *node, CodeGenContext *ctx) {
    if (!node || node->kind != AST_READ_STMT) return;
    
    if (node->childCount > 0) {
        char *var_result = NULL;
        generateVariable(node->children[0], ctx, &var_result);
        if (var_result) {
            emitInstruction(ctx, OP_READ, var_result, NULL, NULL);
        }
    }
}

// Generate write statements
static void generateWriteStatement(AstNode *node, CodeGenContext *ctx) {
    if (!node || node->kind != AST_WRITE_STMT) return;
    
    if (node->childCount > 0) {
        char *expr_result = NULL;
        generateExpression(node->children[0], ctx, &expr_result);
        if (expr_result) {
            emitInstruction(ctx, OP_WRITE, expr_result, NULL, NULL);
        }
    }
}

// Emit an instruction
void emitInstruction(CodeGenContext *ctx, OpCode op, 
                    const char *result, const char *arg1, const char *arg2) {
    Instruction *instr = malloc(sizeof(Instruction));
    if (!instr) {
        codeGenError(ctx, "Memory allocation failed for instruction");
        return;
    }
    
    instr->op = op;
    instr->result = result ? strdup(result) : NULL;
    instr->arg1 = arg1 ? strdup(arg1) : NULL;
    instr->arg2 = arg2 ? strdup(arg2) : NULL;
    instr->label = NULL;
    instr->line_num = 0; // Could be enhanced to track source line
    instr->next = NULL;
    
    if (!ctx->code_head) {
        ctx->code_head = ctx->code_tail = instr;
    } else {
        ctx->code_tail->next = instr;
        ctx->code_tail = instr;
    }
    
    ctx->instruction_count++;
}

// Emit a label
void emitLabel(CodeGenContext *ctx, const char *label) {
    Instruction *instr = malloc(sizeof(Instruction));
    if (!instr) {
        codeGenError(ctx, "Memory allocation failed for label");
        return;
    }
    
    instr->op = OP_LABEL;
    instr->result = NULL;
    instr->arg1 = NULL;
    instr->arg2 = NULL;
    instr->label = strdup(label);
    instr->line_num = 0;
    instr->next = NULL;
    
    if (!ctx->code_head) {
        ctx->code_head = ctx->code_tail = instr;
    } else {
        ctx->code_tail->next = instr;
        ctx->code_tail = instr;
    }
    
    ctx->instruction_count++;
}

// Emit a comment
void emitComment(CodeGenContext *ctx, const char *comment) {
    Instruction *instr = malloc(sizeof(Instruction));
    if (!instr) {
        codeGenError(ctx, "Memory allocation failed for comment");
        return;
    }
    
    instr->op = OP_COMMENT;
    instr->result = NULL;
    instr->arg1 = comment ? strdup(comment) : NULL;
    instr->arg2 = NULL;
    instr->label = NULL;
    instr->line_num = 0;
    instr->next = NULL;
    
    if (!ctx->code_head) {
        ctx->code_head = ctx->code_tail = instr;
    } else {
        ctx->code_tail->next = instr;
        ctx->code_tail = instr;
    }
}

// Allocate a temporary variable
char* allocateTemp(CodeGenContext *ctx) {
    char *temp = malloc(32);  // Increased size for safety
    if (!temp) {
        codeGenError(ctx, "Memory allocation failed for temporary");
        return NULL;
    }
    
    int written = snprintf(temp, 32, "t%d", ctx->temp_count++);
    if (written < 0 || written >= 32) {
        // Fallback if temp number is too large
        strcpy(temp, "t_ERROR");
    }
    
    // Add to memory allocation table
    MemoryEntry *entry = malloc(sizeof(MemoryEntry));
    if (entry) {
        entry->name = strdup(temp);
        entry->type = strdup("temp");
        entry->is_temp = 1;
        
        if (ctx->mem_scheme == MEM_STACK_BASED) {
            entry->offset = ctx->stack_offset;
            ctx->stack_offset += 4; // Assume 4 bytes per temp
            entry->size = 4;
        } else {
            entry->offset = ctx->tag_counter++;
            entry->size = 4;
        }
        
        entry->next = NULL;
        
        if (!ctx->memory_head) {
            ctx->memory_head = ctx->memory_tail = entry;
        } else {
            ctx->memory_tail->next = entry;
            ctx->memory_tail = entry;
        }
    }
    
    return temp;
}

// Allocate a variable
char* allocateVariable(CodeGenContext *ctx, const char *name, const char *type) {
    MemoryEntry *entry = malloc(sizeof(MemoryEntry));
    if (!entry) {
        codeGenError(ctx, "Memory allocation failed for variable");
        return NULL;
    }
    
    entry->name = strdup(name);
    entry->type = strdup(type);
    entry->is_temp = 0;
    
    // Determine size based on type
    int size = 4; // Default size
    if (type) {
        if (strcmp(type, "integer") == 0) size = 4;
        else if (strcmp(type, "float") == 0) size = 8;
        else if (strstr(type, "array")) size = 40; // Assume array size
    }
    
    if (ctx->mem_scheme == MEM_STACK_BASED) {
        entry->offset = ctx->stack_offset;
        ctx->stack_offset += size;
        entry->size = size;
    } else {
        entry->offset = ctx->tag_counter++;
        entry->size = size;
    }
    
    entry->next = NULL;
    
    if (!ctx->memory_head) {
        ctx->memory_head = ctx->memory_tail = entry;
    } else {
        ctx->memory_tail->next = entry;
        ctx->memory_tail = entry;
    }
    
    return strdup(name);
}

// Generate a new label
char* newLabel(CodeGenContext *ctx) {
    char *label = malloc(32);  // Increased size for safety
    if (!label) {
        codeGenError(ctx, "Memory allocation failed for label");
        return NULL;
    }
    
    int written = snprintf(label, 32, "L%d", ctx->label_count++);
    if (written < 0 || written >= 32) {
        // Fallback if label number is too large
        strcpy(label, "L_ERROR");
    }
    return label;
}

// Convert token type to operation code
static OpCode tokenToOpCode(int token_type) {
    switch (token_type) {
        case T_PLUS: return OP_ADD;
        case T_MINUS: return OP_SUB;
        case T_STAR: return OP_MUL;
        case T_SLASH: return OP_DIV;
        case T_AND: return OP_AND;
        case T_OR: return OP_OR;
        case T_EQ: return OP_EQ;
        case T_NE: return OP_NE;
        case T_LT: return OP_LT;
        case T_LE: return OP_LE;
        case T_GT: return OP_GT;
        case T_GE: return OP_GE;
        default: return OP_ASSIGN;
    }
}

// Output all generated instructions
void outputInstructions(CodeGenContext *ctx) {
    fprintf(ctx->output_file, "\n=== GENERATED THREE-ADDRESS CODE ===\n\n");
    
    int line_num = 1;
    Instruction *instr = ctx->code_head;
    
    while (instr) {
        if (instr->op == OP_LABEL) {
            fprintf(ctx->output_file, "%s:\n", instr->label);
        } else if (instr->op == OP_COMMENT) {
            fprintf(ctx->output_file, "; %s\n", instr->arg1 ? instr->arg1 : "");
        } else {
            fprintf(ctx->output_file, "%3d: ", line_num++);
            
            switch (instr->op) {
                case OP_ASSIGN:
                    fprintf(ctx->output_file, "%s := %s", 
                           instr->result, instr->arg1);
                    break;
                case OP_ADD:
                    fprintf(ctx->output_file, "%s := %s + %s", 
                           instr->result, instr->arg1, instr->arg2);
                    break;
                case OP_SUB:
                    fprintf(ctx->output_file, "%s := %s - %s", 
                           instr->result, instr->arg1, instr->arg2);
                    break;
                case OP_MUL:
                    fprintf(ctx->output_file, "%s := %s * %s", 
                           instr->result, instr->arg1, instr->arg2);
                    break;
                case OP_DIV:
                    fprintf(ctx->output_file, "%s := %s / %s", 
                           instr->result, instr->arg1, instr->arg2);
                    break;
                case OP_AND:
                    fprintf(ctx->output_file, "%s := %s && %s", 
                           instr->result, instr->arg1, instr->arg2);
                    break;
                case OP_OR:
                    fprintf(ctx->output_file, "%s := %s || %s", 
                           instr->result, instr->arg1, instr->arg2);
                    break;
                case OP_NOT:
                    fprintf(ctx->output_file, "%s := !%s", 
                           instr->result, instr->arg1);
                    break;
                case OP_EQ:
                    fprintf(ctx->output_file, "%s := %s == %s", 
                           instr->result, instr->arg1, instr->arg2);
                    break;
                case OP_NE:
                    fprintf(ctx->output_file, "%s := %s != %s", 
                           instr->result, instr->arg1, instr->arg2);
                    break;
                case OP_LT:
                    fprintf(ctx->output_file, "%s := %s < %s", 
                           instr->result, instr->arg1, instr->arg2);
                    break;
                case OP_LE:
                    fprintf(ctx->output_file, "%s := %s <= %s", 
                           instr->result, instr->arg1, instr->arg2);
                    break;
                case OP_GT:
                    fprintf(ctx->output_file, "%s := %s > %s", 
                           instr->result, instr->arg1, instr->arg2);
                    break;
                case OP_GE:
                    fprintf(ctx->output_file, "%s := %s >= %s", 
                           instr->result, instr->arg1, instr->arg2);
                    break;
                case OP_GOTO:
                    fprintf(ctx->output_file, "goto %s", instr->arg1);
                    break;
                case OP_IF_FALSE:
                    fprintf(ctx->output_file, "if_false %s goto %s", 
                           instr->arg1, instr->arg2);
                    break;
                case OP_IF_TRUE:
                    fprintf(ctx->output_file, "if_true %s goto %s", 
                           instr->arg1, instr->arg2);
                    break;
                case OP_CALL:
                    fprintf(ctx->output_file, "%s := call %s, %s", 
                           instr->result, instr->arg1, instr->arg2);
                    break;
                case OP_PARAM:
                    fprintf(ctx->output_file, "param %s", instr->result);
                    break;
                case OP_RETURN:
                    if (instr->result) {
                        fprintf(ctx->output_file, "return %s", instr->result);
                    } else {
                        fprintf(ctx->output_file, "return");
                    }
                    break;
                case OP_READ:
                    fprintf(ctx->output_file, "read %s", instr->result);
                    break;
                case OP_WRITE:
                    fprintf(ctx->output_file, "write %s", instr->result);
                    break;
                case OP_HALT:
                    fprintf(ctx->output_file, "halt");
                    break;
                default:
                    fprintf(ctx->output_file, "UNKNOWN_OP_%d", instr->op);
                    break;
            }
            fprintf(ctx->output_file, "\n");
        }
        
        instr = instr->next;
    }
}

// Output memory allocation information
void outputMemoryAllocation(CodeGenContext *ctx) {
    fprintf(ctx->output_file, "\n=== MEMORY ALLOCATION TABLE ===\n\n");
    fprintf(ctx->output_file, "Register Allocation Scheme: %s\n", 
            ctx->reg_scheme == REG_STACK_BASED ? "Stack-based" : "Tag-based");
    fprintf(ctx->output_file, "Memory Usage Scheme: %s\n\n", 
            ctx->mem_scheme == MEM_STACK_BASED ? "Stack-based" : "Tag-based");
    
    fprintf(ctx->output_file, "%-15s %-10s %-10s %-6s %s\n", 
            "Variable", "Type", "Offset/Tag", "Size", "Category");
    fprintf(ctx->output_file, "%-15s %-10s %-10s %-6s %s\n", 
            "--------", "----", "----------", "----", "--------");
    
    MemoryEntry *entry = ctx->memory_head;
    while (entry) {
        fprintf(ctx->output_file, "%-15s %-10s %-10d %-6d %s\n",
                entry->name,
                entry->type,
                entry->offset,
                entry->size,
                entry->is_temp ? "temp" : "variable");
        entry = entry->next;
    }
    
    fprintf(ctx->output_file, "\nTotal stack space used: %d bytes\n", ctx->stack_offset);
    fprintf(ctx->output_file, "Total temporary variables: %d\n", ctx->temp_count);
    fprintf(ctx->output_file, "Total labels generated: %d\n", ctx->label_count);
}

// Output code generation report
void outputCodeGenReport(CodeGenContext *ctx) {
    fprintf(ctx->output_file, "=== CODE GENERATION REPORT ===\n\n");
    fprintf(ctx->output_file, "Total instructions generated: %d\n", ctx->instruction_count);
    fprintf(ctx->output_file, "Code generation errors: %d\n", ctx->error_count);
    
    // Count different types of semantic actions
    int assignments = 0, calls = 0, jumps = 0;
    Instruction *instr = ctx->code_head;
    while (instr) {
        switch (instr->op) {
            case OP_ASSIGN: assignments++; break;
            case OP_CALL: calls++; break;
            case OP_GOTO: case OP_IF_FALSE: case OP_IF_TRUE: jumps++; break;
            default: break;
        }
        instr = instr->next;
    }
    
    fprintf(ctx->output_file, "\nSemantic Actions Summary:\n");
    fprintf(ctx->output_file, "- Assignment operations: %d\n", assignments);
    fprintf(ctx->output_file, "- Function calls: %d\n", calls);
    fprintf(ctx->output_file, "- Jump/branch operations: %d\n", jumps);
    
    fprintf(ctx->output_file, "\nPurpose of each phase in code generation:\n");
    fprintf(ctx->output_file, "1. AST traversal: Maps semantic actions to AST nodes\n");
    fprintf(ctx->output_file, "2. Instruction generation: Converts high-level constructs to three-address code\n");
    fprintf(ctx->output_file, "3. Memory allocation: Assigns memory locations using %s scheme\n", 
            ctx->mem_scheme == MEM_STACK_BASED ? "stack-based" : "tag-based");
    fprintf(ctx->output_file, "4. Register allocation: Manages temporary variables using %s scheme\n",
            ctx->reg_scheme == REG_STACK_BASED ? "stack-based" : "tag-based");
}

// Convert operation code to string
const char* opCodeToString(OpCode op) {
    switch (op) {
        case OP_ASSIGN: return "ASSIGN";
        case OP_ADD: return "ADD";
        case OP_SUB: return "SUB";
        case OP_MUL: return "MUL";
        case OP_DIV: return "DIV";
        case OP_AND: return "AND";
        case OP_OR: return "OR";
        case OP_NOT: return "NOT";
        case OP_EQ: return "EQ";
        case OP_NE: return "NE";
        case OP_LT: return "LT";
        case OP_LE: return "LE";
        case OP_GT: return "GT";
        case OP_GE: return "GE";
        case OP_GOTO: return "GOTO";
        case OP_IF_FALSE: return "IF_FALSE";
        case OP_IF_TRUE: return "IF_TRUE";
        case OP_LABEL: return "LABEL";
        case OP_CALL: return "CALL";
        case OP_PARAM: return "PARAM";
        case OP_RETURN: return "RETURN";
        case OP_READ: return "read";
        case OP_WRITE: return "WRITE";
        case OP_LOAD: return "LOAD";
        case OP_STORE: return "STORE";
        case OP_ALLOC: return "ALLOC";
        case OP_FREE: return "FREE";
        case OP_HALT: return "HALT";
        case OP_COMMENT: return "COMMENT";
        default: return "UNKNOWN";
    }
}

// Report code generation error
void codeGenError(CodeGenContext *ctx, const char *fmt, ...) {
    fprintf(stderr, "Code generation error: ");
    
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    
    fprintf(stderr, "\n");
    ctx->error_count++;
}