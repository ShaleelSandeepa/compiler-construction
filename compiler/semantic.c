#include "semantic.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdbool.h>

// Main semantic analysis entry point
int performSemanticAnalysis(AstNode *ast, const char *symtab_out, const char *error_out) {
    if (!ast) {
        fprintf(stderr, "No AST provided for semantic analysis\n");
        printf("No AST provided for semantic analysis\n");
        return 1;
    }

    // Initialize semantic context
    SemanticContext ctx;
    ctx.globalScope = createSymTable(NULL);
    ctx.currentScope = ctx.globalScope;
    ctx.currentClass = NULL;
    ctx.currentFunction = NULL;
    ctx.errorCount = 0;
    
    // Open output files
    ctx.errorFile = fopen(error_out ? error_out : "out/semantic_errors.txt", "w");
    ctx.symtabFile = fopen(symtab_out ? symtab_out : "out/symbol_table.txt", "w");
    
    if (!ctx.errorFile || !ctx.symtabFile) {
        fprintf(stderr, "Failed to open semantic output files\n");
        printf("Failed to open semantic output files\n");
        return 1;
    }

    globalSymTab = ctx.globalScope; // Set global pointer

    
    printf("Phase 1: Building symbol tables...\n");
    fprintf(ctx.symtabFile, "=== SYMBOL TABLE GENERATION PHASE ===\n\n");
    fprintf(ctx.errorFile, "=== SEMANTIC CHECKING PHASE ===\n\n");
    
    // Phase 1: Build symbol tables
    buildSymbolTables(ast, &ctx);
    
    printf("Phase 2: Performing semantic checking...\n");
    
    // Phase 2: Semantic checking and type checking
    performSemanticChecking(ast, &ctx);
    
    // Output final symbol table
    fprintf(ctx.symtabFile, "\n=== FINAL SYMBOL TABLE ===\n");
    outputSymbolTable(ctx.globalScope, ctx.symtabFile, 0);
        
    // Cleanup
    fclose(ctx.errorFile);
    fclose(ctx.symtabFile);
    
    return ctx.errorCount;
}

// Phase 1: Symbol table generation
void buildSymbolTables(AstNode *node, SemanticContext *ctx) {
    if (!node) return;
    
    switch (node->kind) {
        case AST_PROG:
            // Process all top-level declarations
            for (int i = 0; i < node->childCount; i++) {
                fprintf(ctx->symtabFile, "Processing top-level declaration: %s\n", kind_name(node->children[i]->kind));
                buildSymbolTables(node->children[i], ctx);
            }
            break;
            
        case AST_CLASS_DECL:
            buildClassDecl(node, ctx);
            break;
            
        case AST_FUNC_DEF:
            buildFuncDef(node, ctx);
            break;
        case AST_IMPL_DEF:
            buildImplDef(node, ctx);
            break;    
        case AST_FUNC_DECL:
            // Handle function declarations (without body)
            buildFuncDecl(node, ctx);
            break;
            
        case AST_VAR_DECL:
        case AST_LOCAL_VAR_DECL:
            buildVarDecl(node, ctx);
            break;
            
        case AST_ASSIGN:
            // Check assignment during symbol table building phase
            checkAssignmentVariables(node, ctx);
            break;
            
        case AST_ATTRIBUTE_DECL:
            buildAttributeDecl(node, ctx);
            break;
        case AST_F_CALL:
            buildFuncCall(node, ctx);
            break;    
        default:
            // Traverse children for other node types
            for (int i = 0; i < node->childCount; i++) {
                buildSymbolTables(node->children[i], ctx);
            }
            break;
    }
    
    // Process siblings
    if (node->sibling) {
        // Avoid duplicate processing of switch case nodes
        if(node->sibling->kind != AST_FUNC_DECL) { 
            fprintf(ctx->symtabFile, "Processing sibling of kind: %s\n", kind_name(node->sibling->kind));
            buildSymbolTables(node->sibling, ctx);
        }
    }
}

void buildClassDecl(AstNode *node, SemanticContext *ctx) {
    const char *className = node->tok.lexeme;
    
    // Create class type
    Type *classType = createType(TYPE_CLASS, className, NULL, 0);
    
    // Insert class symbol
    Symbol *classSym = insertSymbol(ctx->currentScope, className, SYM_CLASS, 
                                   classType, 1, node->tok.line, node->tok.col);
    
    // when declare a class, check the class is already declared.
    if (!classSym) {
        semanticError(ctx, node->tok.line, node->tok.col, 
                     "Class '%s' already declared", className);
        return;
    }
    
    // Create member symbol table
    classSym->members = createSymTable(ctx->currentScope);
    
    // Process inheritance (ISA)
    if (node->childCount > 0 && node->children[0] && node->children[0]->kind == AST_ISA) {
        AstNode *isaNode = node->children[0];
        // Handle inheritance - store parent class names
        classSym->parentCount = 1; // Simplified for first parent
        classSym->parents = malloc(sizeof(char*));
        classSym->parents[0] = strdup(isaNode->tok.lexeme);
        
        // Process additional parents from id list
        AstNode *idList = isaNode->childCount > 0 ? isaNode->children[0] : NULL;
        int parentCount = 1;
        AstNode *current = idList;
        while (current) {
            parentCount++;
            current = current->sibling;
        }
        
        classSym->parents = realloc(classSym->parents, sizeof(char*) * parentCount);
        classSym->parentCount = parentCount;
        
        current = idList;
        int idx = 1;
        while (current && idx < parentCount) {
            classSym->parents[idx] = strdup(current->tok.lexeme);
            current = current->sibling;
            idx++;
        }
    }
    
    // Set current context
    SymTable *prevScope = ctx->currentScope;
    Symbol *prevClass = ctx->currentClass;
    ctx->currentScope = classSym->members;
    ctx->currentClass = classSym;
    
    fprintf(ctx->symtabFile, "Entering class '%s' scope\n", className);
    
    // Process member declarations - handle both direct children and their siblings
    for (int i = 0; i < node->childCount; i++) {
        if (node->children[i] && node->children[i]->kind != AST_ISA) {
            AstNode *memberNode = node->children[i];
            
            // Process this member and all its siblings
            while (memberNode) {
                buildSymbolTables(memberNode, ctx);
                memberNode = memberNode->sibling;
            }
        }
    }
    
    // Restore context
    ctx->currentScope = prevScope;
    ctx->currentClass = prevClass;
    
    fprintf(ctx->symtabFile, "Exiting class '%s' scope\n", className);
}

void buildFuncDef(AstNode *node, SemanticContext *ctx) {
    if (node->childCount < 1) return;
    
    AstNode *funcHead = node->children[0];
    if (!funcHead || funcHead->kind != AST_FUNC_HEAD) return;
    
    const char *funcName = funcHead->tok.lexeme;
    bool isConstructor = (funcHead->tok.type == T_CONSTRUCT);
    
    // Determine return type
    Type *returnType = NULL;
    if (isConstructor) {
        if (ctx->currentClass) {
            returnType = createType(TYPE_CLASS, ctx->currentClass->name, NULL, 0);
        } else {
            returnType = createType(TYPE_VOID, NULL, NULL, 0);
        }
    } else {
        for(int i = 0; i < funcHead->childCount; i++) {
            if (funcHead->children[i] && funcHead->children[i]->kind == AST_TYPE) {
                returnType = funcHead->children[i]->type;
                break;
            }
        }
        if (!returnType) {
            returnType = createType(TYPE_VOID, NULL, NULL, 0);
        }
    }
    
    // Insert function symbol
    Symbol *funcSym = insertSymbol(ctx->currentScope, funcName, SYM_FUNC, 
                                  returnType, 1, funcHead->tok.line, funcHead->tok.col);
    // check the function is already defined in the implementation.
    if (!funcSym) {
        semanticError(ctx, funcHead->tok.line, funcHead->tok.col,
                     "Function '%s' already defined", funcName);
        return;
    }
    
    // Create function scope for local variables
    funcSym->members = createSymTable(ctx->currentScope);
    
    // Process parameters and add to function scope
    SymTable *prevScope = ctx->currentScope;
    Symbol *prevFunction = ctx->currentFunction;
    ctx->currentScope = funcSym->members;
    ctx->currentFunction = funcSym;
    
    if (funcHead->childCount > 0 && funcHead->children[0]) {
        AstNode *params = funcHead->children[0];
        if (params->kind == AST_F_PARAMS) {
            int paramCount = 0;
            AstNode *current = params;
            
            while (current) {
                paramCount++;
                current = current->sibling;
            }
            
            funcSym->params = malloc(sizeof(Symbol*) * paramCount);
            funcSym->paramCount = paramCount;
            
            current = params;
            int idx = 0;
            
            while (current && idx < paramCount) {
                const char *paramName = current->tok.lexeme;
                Type *paramType = NULL;
                
                if (current->childCount > 0 && current->children[0]->kind == AST_TYPE) {
                    paramType = current->children[0]->type;
                }
                
                // Add parameter to function's local scope
                Symbol *paramSym = insertSymbol(ctx->currentScope, paramName, SYM_PARAM,
                                              paramType, 1, current->tok.line, current->tok.col);
                funcSym->params[idx] = paramSym;
                
                current = current->sibling;
                idx++;
            }
        }
    }
    
    fprintf(ctx->symtabFile, "Entering function '%s' scope\n", funcName);
    
    // Process function body - this will add local variables to funcSym->members
    if (node->childCount > 1 && node->children[1]) {
        buildSymbolTables(node->children[1], ctx);
    }
    
    ctx->currentScope = prevScope;
    ctx->currentFunction = prevFunction;
    
    fprintf(ctx->symtabFile, "Exiting function '%s' scope\n", funcName);
}

void buildImplDef(AstNode *node, SemanticContext *ctx) {
    if (node->childCount < 1) return;
    
    const char *className = node->tok.lexeme;
    
    Symbol *classSym = lookupSymbol(ctx->globalScope, className, 0);
    // validate if implementation for undeclared class.
    if (!classSym || classSym->kind != SYM_CLASS) {
        semanticError(ctx, node->tok.line, node->tok.col,
                     "Implementation for undeclared class '%s'", className);
        return;
    }
    
    Type *implType = createType(TYPE_CLASS, className, NULL, 0);
    
    char *implName = malloc(strlen(className) + 6);
    sprintf(implName, "%s", className);
    
    Symbol *implSym = insertSymbol(ctx->globalScope, implName, SYM_IMPLEMENT, 
                                   implType, 1, node->tok.line, node->tok.col);
    // check the implementation of class is already exists.
    if (!implSym) {
        semanticError(ctx, node->tok.line, node->tok.col, 
                     "Implementation for class '%s' already exists", className);
        free(implName);
        return;
    }
    
    implSym->members = createSymTable(ctx->globalScope);
    
    SymTable *prevScope = ctx->currentScope;
    Symbol *prevClass = ctx->currentClass;
    ctx->currentScope = implSym->members;
    ctx->currentClass = classSym;
    
    fprintf(ctx->symtabFile, "Entering implementation scope for class '%s'\n", className);
    
    // Process function definitions
    for (int i = 0; i < node->childCount; i++) {
        if (node->children[i]) {
            AstNode *current = node->children[i];
            while (current) {
                if (current->kind == AST_FUNC_DEF) {
                    fprintf(ctx->symtabFile, "Processing function definition in implementation\n");
                    
                    if (current->childCount > 0 && current->children[0]->kind == AST_FUNC_HEAD) {
                        AstNode *funcHead = current->children[0];
                        const char *funcName = funcHead->tok.lexeme;
                        
                        Symbol *classFuncSym = lookupSymbol(classSym->members, funcName, 1);
                        
                        if (classFuncSym && classFuncSym->kind == SYM_F_DECL) {
                            fprintf(ctx->symtabFile, "Found matching function declaration '%s' in class '%s'\n", funcName, className);
                            
                            // FIRST: Validate parameters BEFORE creating implementation symbol
                            bool paramValidationFailed = false;
                            
                            // Count implementation parameters
                            int implParamCount = 0;
                            AstNode *implParams = NULL;
                            
                            // Find parameters in funcHead
                            if (funcHead->childCount > 0 && funcHead->children[0]) {
                                if (funcHead->children[0]->kind == AST_F_PARAMS) {
                                    implParams = funcHead->children[0];
                                    AstNode *temp = implParams;
                                    while (temp) {
                                        implParamCount++;
                                        temp = temp->sibling;
                                    }
                                }
                            }
                            
                            fprintf(ctx->symtabFile, "Implementation has %d parameters, declaration has %d\n", 
                                    implParamCount, classFuncSym->paramCount);
                            
                            // Check parameter count
                            if (implParamCount != classFuncSym->paramCount) {
                                // check the parameter count of function definition with function declaration.
                                semanticError(ctx, funcHead->tok.line, funcHead->tok.col,
                                    "Parameter count mismatch in implementation of '%s': expected %d, got %d",
                                    funcName, classFuncSym->paramCount, implParamCount);
                                paramValidationFailed = true;
                            }
                            
                            // Check parameter types
                            if (implParams && !paramValidationFailed) {
                                AstNode *currentParam = implParams;
                                int paramIdx = 0;
                                
                                while (currentParam && paramIdx < classFuncSym->paramCount) {
                                    // Get parameter type from implementation
                                    Type *implParamType = NULL;
                                    if (currentParam->childCount > 0 && currentParam->children[0]->kind == AST_TYPE) {
                                        implParamType = currentParam->children[0]->type;
                                    }
                                    
                                    // Get parameter type from declaration
                                    Type *declParamType = classFuncSym->params[paramIdx]->type;
                                    
                                    fprintf(ctx->symtabFile, "  Checking param %d ('%s'): impl type='%s' vs decl type='%s'\n",
                                            paramIdx, 
                                            currentParam->tok.lexeme,
                                            implParamType ? typeToString(implParamType) : "NULL",
                                            declParamType ? typeToString(declParamType) : "NULL");
                                    
                                    // Check parameter name matches
                                    const char *implParamName = currentParam->tok.lexeme;
                                    const char *declParamName = classFuncSym->params[paramIdx]->name;
                                    
                                    if (strcmp(implParamName, declParamName) != 0) {
                                        // check the parameter name of function definition with function declaration.
                                        semanticError(ctx, currentParam->tok.line, currentParam->tok.col,
                                            "Parameter %d name mismatch in implementation of '%s': expected '%s', got '%s'",
                                            paramIdx + 1, funcName, declParamName, implParamName);
                                        paramValidationFailed = true;
                                    }
                                    
                                    // Check parameter type matches - FIXED: Check both types exist first
                                    if (implParamType && declParamType) {
                                        if (strcmp(typeToString(implParamType), typeToString(declParamType)) != 0) {
                                            // check the parameter type of function definition with function declaration.
                                            semanticError(ctx, currentParam->tok.line, currentParam->tok.col,
                                                "Parameter %d ('%s') type mismatch in implementation of '%s': expected '%s', got '%s'",
                                                paramIdx + 1, implParamName, funcName, 
                                                typeToString(declParamType), 
                                                typeToString(implParamType));
                                            paramValidationFailed = true;
                                        } else {
                                            fprintf(ctx->symtabFile, "  Parameter %d types match: %s\n", 
                                                    paramIdx, typeToString(implParamType));
                                        }
                                    } else {
                                        // One of the types is missing
                                        if (!implParamType) {
                                            // check the parameter type is missing in function definition.
                                            semanticError(ctx, currentParam->tok.line, currentParam->tok.col,
                                                "Parameter %d ('%s') missing type in implementation of '%s'",
                                                paramIdx + 1, implParamName, funcName);
                                            paramValidationFailed = true;
                                        }
                                        if (!declParamType) {
                                            fprintf(ctx->symtabFile, "  WARNING: Declaration parameter %d has no type\n", paramIdx);
                                        }
                                    }
                                    
                                    currentParam = currentParam->sibling;
                                    paramIdx++;
                                }
                            }
                            
                            // Get return type
                            Type *returnType = NULL;
                            
                            if(funcHead->tok.type == T_CONSTRUCT) {
                                returnType = createType(TYPE_CLASS, className, NULL, 0);
                                fprintf(ctx->symtabFile, "Constructor detected, using class type '%s'\n", className);
                            } else {
                                // Find the return type node
                                for(int j = 0; j < funcHead->childCount; j++) {
                                    if(funcHead->children[j] && funcHead->children[j]->kind == AST_TYPE) {
                                        returnType = funcHead->children[j]->type;
                                        fprintf(ctx->symtabFile, "Found return type at child %d: '%s'\n", 
                                                j, typeToString(returnType));
                                        break;
                                    }
                                }
                                
                                if (!returnType) {
                                    returnType = createType(TYPE_VOID, NULL, NULL, 0);
                                    fprintf(ctx->symtabFile, "No return type found, defaulting to void\n");
                                }
                                
                                // Check return type with declaration
                                if (returnType->kind != classFuncSym->type->kind) {
                                    // check the function definition return type with declared return type.
                                    semanticError(ctx, funcHead->tok.line, funcHead->tok.col,
                                        "Return type '%s' mismatch with function declaration type '%s' for function '%s' in class '%s'", 
                                        typeToString(returnType), typeToString(classFuncSym->type), funcName, className);
                                    paramValidationFailed = true;
                                }
                            }
                            
                            // Only create implementation function if validation passed
                            if (!paramValidationFailed) {
                                Symbol *implFuncSym = insertSymbol(ctx->currentScope, funcName, SYM_FUNC,
                                            returnType, 1, funcHead->tok.line, funcHead->tok.col);
                                
                                if (implFuncSym) {
                                    // Create function scope for local variables
                                    implFuncSym->members = createSymTable(ctx->currentScope);
                                    
                                    // Copy parameter information from declaration
                                    implFuncSym->paramCount = classFuncSym->paramCount;
                                    if (classFuncSym->paramCount > 0) {
                                        implFuncSym->params = malloc(sizeof(Symbol*) * classFuncSym->paramCount);
                                        
                                        // Add parameters to function's local scope
                                        for (int j = 0; j < classFuncSym->paramCount; j++) {
                                            Symbol *paramSym = insertSymbol(implFuncSym->members, 
                                                                          classFuncSym->params[j]->name, 
                                                                          SYM_PARAM,
                                                                          classFuncSym->params[j]->type, 
                                                                          1,
                                                                          classFuncSym->params[j]->line, 
                                                                          classFuncSym->params[j]->col);
                                            implFuncSym->params[j] = paramSym;
                                        }
                                    }
                                    
                                    fprintf(ctx->symtabFile, "Created implementation function '%s' with %d parameters with return type '%s'\n", 
                                            funcName, implFuncSym->paramCount, typeToString(returnType));
                                    
                                    // Process function body with proper scope
                                    SymTable *prevFuncScope = ctx->currentScope;
                                    Symbol *prevFunction = ctx->currentFunction;
                                    ctx->currentScope = implFuncSym->members;
                                    ctx->currentFunction = implFuncSym;
                                    
                                    fprintf(ctx->symtabFile, "Entering function '%s' implementation scope\n", funcName);
                                    
                                    if (current->childCount > 1 && current->children[1]) {
                                        buildSymbolTables(current->children[1], ctx);
                                    }
                                    
                                    fprintf(ctx->symtabFile, "Exiting function '%s' implementation scope\n", funcName);
                                    
                                    ctx->currentScope = prevFuncScope;
                                    ctx->currentFunction = prevFunction;
                                } else {
                                    semanticError(ctx, funcHead->tok.line, funcHead->tok.col,
                                                 "Failed to create implementation for function '%s'", funcName);
                                }
                            } else {
                                fprintf(ctx->symtabFile, "Skipping implementation creation due to validation errors\n");
                            }
                        } else {
                            // validate if function definition for undeclared function.
                            semanticError(ctx, funcHead->tok.line, funcHead->tok.col,
                                         "Implementation of undeclared function '%s' in class '%s'", 
                                         funcName, className);
                        }
                    }
                } else {
                    buildSymbolTables(current, ctx);
                }
                current = current->sibling;
            }
        }
    }
    
    ctx->currentScope = prevScope;
    ctx->currentClass = prevClass;
    
    fprintf(ctx->symtabFile, "Exiting implementation scope for class '%s'\n", className);
    
    free(implName);
}

void buildVarDecl(AstNode *node, SemanticContext *ctx) {
    const char *varName = node->tok.lexeme;
    Type *varType = NULL;
    
    // Get type from type node
    for(int i = 0; i < node->childCount; i++) {
        if (node->children[i] && node->children[i]->kind == AST_TYPE) {
            varType = node->children[i]->type;
            break;
        }
    }

    // Handle array dimensions and sizes
    int arrayDims = 0;
    int *arraySizes = NULL;
    
    // Find the array size list node (it could be at different positions)
    AstNode *sizeList = NULL;
    for(int i = 0; i < node->childCount; i++) {
        if (node->children[i] && node->children[i]->kind == AST_ARRAY_SIZE) {
            sizeList = node->children[i];
            break;
        }
    }
    
    if (sizeList) {
        // First pass: count dimensions
        AstNode *current = sizeList;
        while (current && current->kind == AST_ARRAY_SIZE) {
            arrayDims++;
            current = current->sibling;
        }
        
        // Allocate array for sizes
        if (arrayDims > 0) {
            arraySizes = (int *)malloc(sizeof(int) * arrayDims);
            
            // Second pass: extract sizes
            current = sizeList;
            int idx = 0;
            while (current && current->kind == AST_ARRAY_SIZE && idx < arrayDims) {
                // Check if array size node has a child (the integer literal)
                if (current->childCount > 0 && current->children[0]) {
                    AstNode *sizeNode = current->children[0];
                    if (sizeNode->kind == AST_PRIMARY && sizeNode->tok.type == T_INTLIT) {
                        // Convert the lexeme to integer
                        arraySizes[idx] = atoi(sizeNode->tok.lexeme);
                        fprintf(ctx->symtabFile, "  Array dimension %d: size = %d\n", idx, arraySizes[idx]);
                    } else {
                        // Empty brackets []
                        arraySizes[idx] = 0;
                        fprintf(ctx->symtabFile, "  Array dimension %d: unsized []\n", idx);
                    }
                } else {
                    // Empty brackets []
                    arraySizes[idx] = 0;
                    fprintf(ctx->symtabFile, "  Array dimension %d: unsized []\n", idx);
                }
                current = current->sibling;
                idx++;
            }
        }
    }
    
    if (arrayDims > 0) {
        Type *arrayType = createType(TYPE_ARRAY, NULL, varType, arrayDims);
        // Store the actual sizes
        arrayType->arraySize = arraySizes;
        varType = arrayType;
        
        fprintf(ctx->symtabFile, "  Created array type with %d dimensions\n", arrayDims);
    }

    if(node->kind == AST_LOCAL_VAR_DECL || node->kind == AST_VAR_DECL){
        // Local variable declarations are not public
        // Global variable declarations are public
        int isPublic = (node->kind == AST_VAR_DECL) ? 1 : 0;
        // Insert variable symbol
        Symbol *varSym = insertSymbol(ctx->currentScope, varName, SYM_VAR,
            varType, isPublic, node->tok.line, node->tok.col);

        if (!varSym) {
            // when declare a variable, check the variable is already declared.
            semanticError(ctx, node->tok.line, node->tok.col,
            "Variable '%s' already declared", varName);
        } else {
            fprintf(ctx->symtabFile, "Declared variable '%s' of type '%s'\n", 
            varName, typeToString(varType));
        }

    } else if(node->kind == AST_ATTRIBUTE_DECL){
        // Attributes are public by default
        // Insert attribute symbol
        Symbol *attrSym = insertSymbol(ctx->currentScope, varName, SYM_ATTRIBUTE,
            varType, 1, node->tok.line, node->tok.col);
        if (!attrSym) {
            // when declare an attribute, check the attribute is already declared.
            semanticError(ctx, node->tok.line, node->tok.col,
            "Attribute '%s' already declared", varName);
        } else {
            fprintf(ctx->symtabFile, "Declared attribute '%s' of type '%s'\n",
            varName, typeToString(varType));
        }
    }
}

void buildAttributeDecl(AstNode *node, SemanticContext *ctx) {
    buildVarDecl(node, ctx); // Same logic as variable declaration
}

void buildFuncCall(AstNode *node, SemanticContext *ctx) {
    const char *funcName = node->tok.lexeme;

    fprintf(ctx->symtabFile, "Processing function call to '%s'...\n", funcName);
    
    // Look up the function in the symbol table to verify it exists
    Symbol *funcSym = lookupSymbol(ctx->currentScope, funcName, 0);
    
    if (!funcSym || (funcSym->kind != SYM_FUNC && funcSym->kind != SYM_F_DECL)) {
        // Don't error here during symbol table building - defer to semantic checking phase
        fprintf(ctx->symtabFile, "Function '%s' not found in current scope (will check in semantic phase)\n", funcName);
    } else {
        fprintf(ctx->symtabFile, "Found function '%s' with type '%s'\n", funcName, typeToString(funcSym->type));
        // Store reference to the function symbol for later type checking
            // Insert function call symbol
        Symbol *funcCallSym = insertSymbol(ctx->currentScope, funcName, SYM_F_CALL,
            NULL, 1, node->tok.line, node->tok.col);

        if (funcCallSym) {
            funcCallSym->type = funcSym->type; // Set return type
            fprintf(ctx->symtabFile, "Created function call symbol for '%s' with return type '%s'\n", 
                funcName, typeToString(funcCallSym->type));
        }

        for (int i = 0; i < node->childCount; i++) {
            if (node->children[i] && node->children[i]->kind == AST_A_PARAMS) {
                fprintf(ctx->symtabFile, "Processing argument %d for function call '%s'\n", i, funcName);
                buildSymbolTables(node->children[i], ctx);
            }
        }
        
        // Process arguments - store them in the function symbol, NOT in current scope
        if (node->childCount > 0 && node->children[1]) {
            AstNode *args = node->children[1];
            if (args->kind == AST_A_PARAMS) {
                int argCount = 0;
                AstNode *current = args;
                
                while (current) {
                    argCount++;
                    current = current->sibling;
                }
                
                funcCallSym->params = malloc(sizeof(Symbol*) * argCount);
                funcCallSym->paramCount = argCount;
                
                current = args;
                int idx = 0;
                
                while (current && idx < argCount) {
                    const char *argName = current->tok.lexeme;
                    Type *argType = NULL;
                    
                    if (current->childCount > 0 && current->children[0]->kind == AST_TYPE) {
                        argType = current->children[0]->type;
                    }
                    
                    // Create argument symbol WITHOUT inserting into scope
                    // Just store in the function call's params array
                    Symbol *argSym = (Symbol *)malloc(sizeof(Symbol));
                    argSym->name = strdup(argName);
                    argSym->kind = SYM_VAR; // Arguments are treated as variables
                    argSym->type = argType;
                    argSym->isPublic = 1;
                    argSym->line = current->tok.line;
                    argSym->col = current->tok.col;
                    argSym->params = NULL;
                    argSym->paramCount = 0;
                    argSym->parents = NULL;
                    argSym->parentCount = 0;
                    argSym->members = NULL;
                    argSym->next = NULL;
                    
                    funcCallSym->params[idx] = argSym;
                    
                    current = current->sibling;
                    idx++;
                }
            }
        }
    }
    
    fprintf(ctx->symtabFile, "Completed processing function call '%s'\n", funcName);
}
void buildFuncDecl(AstNode *node, SemanticContext *ctx) {

    if (node->childCount < 1) return;
    
    AstNode *funcHead = node->children[1];
    if (!funcHead || funcHead->kind != AST_FUNC_HEAD) return;

    fprintf(ctx->symtabFile, "Processing function declaration......\n");
    
    const char *funcName = funcHead->tok.lexeme;
    bool isConstructor = (funcHead->tok.type == T_CONSTRUCT);
    
    // Determine return type
    Type *returnType = NULL;
    if (isConstructor) {
        fprintf(ctx->symtabFile, "  declaring constructor '%s'...\n", funcName);
        // Constructor returns the class type
        if (ctx->currentClass) {
            returnType = createType(TYPE_CLASS, ctx->currentClass->name, NULL, 0);
        } else {
            returnType = createType(TYPE_VOID, NULL, NULL, 0);
        }
    } else {
        fprintf(ctx->symtabFile, "  declaring function '%s'...\n", funcName);
        // Check for return type in function head
        for(int i = 0; i < funcHead->childCount; i++) {
            if (funcHead->children[i] && funcHead->children[i]->kind == AST_TYPE) {
                returnType = funcHead->children[i]->type;
                break;
            }
        }
        if (!returnType) {
            returnType = createType(TYPE_VOID, NULL, NULL, 0);
        }
    }
    
    // Insert function symbol
    Symbol *funcSym = insertSymbol(ctx->currentScope, funcName, SYM_F_DECL, 
                                  returnType, 1, node->tok.line, node->tok.col);
    // when declare a function, check the function is already declared.
    if (!funcSym) {
        semanticError(ctx, node->tok.line, node->tok.col,
                     "  Function '%s' already declared", funcName);
        return;
    }
    
    // Process parameters - store them in the function symbol, NOT in current scope
    if (funcHead->childCount > 0 && funcHead->children[0]) {
        AstNode *params = funcHead->children[0];
        if (params->kind == AST_F_PARAMS) {
            int paramCount = 0;
            AstNode *current = params;
            
            while (current) {
                paramCount++;
                current = current->sibling;
            }
            
            funcSym->params = malloc(sizeof(Symbol*) * paramCount);
            funcSym->paramCount = paramCount;
            
            current = params;
            int idx = 0;
            
            while (current && idx < paramCount) {
                const char *paramName = current->tok.lexeme;
                Type *paramType = NULL;
                
                if (current->childCount > 0 && current->children[0]->kind == AST_TYPE) {
                    paramType = current->children[0]->type;
                }
                
                // Create parameter symbol WITHOUT inserting into scope
                // Just store in the function's params array
                Symbol *paramSym = (Symbol *)malloc(sizeof(Symbol));
                paramSym->name = strdup(paramName);
                paramSym->kind = SYM_PARAM;
                paramSym->type = paramType;
                paramSym->isPublic = 1;
                paramSym->line = current->tok.line;
                paramSym->col = current->tok.col;
                paramSym->params = NULL;
                paramSym->paramCount = 0;
                paramSym->parents = NULL;
                paramSym->parentCount = 0;
                paramSym->members = NULL;
                paramSym->next = NULL;
                
                funcSym->params[idx] = paramSym;
                
                current = current->sibling;
                idx++;
            }
        }
    }
    
    fprintf(ctx->symtabFile, "  Declared function '%s' with %d parameters with return type '%s'\n", 
            funcName, funcSym->paramCount, typeToString(returnType));
}

// Check if variables in assignment are declared
void checkAssignmentVariables(AstNode *node, SemanticContext *ctx) {
    if (!node || node->childCount < 2) return;
    
    AstNode *lhs = node->children[0];
    
    // Check if left-hand side variable is declared
    if (lhs->kind == AST_VARIABLE && lhs->childCount > 0 && lhs->children[0]->kind == AST_ID) {
        const char *varName = lhs->children[0]->tok.lexeme;
        Symbol *sym = lookupVariableInScope(varName, ctx);
        if (!sym) {
            // check the variable is undeclared.
            semanticError(ctx, lhs->children[0]->tok.line, lhs->children[0]->tok.col,
                         "Undeclared variable '%s' in assignment", varName);
        }
    } else if (lhs->kind == AST_ID) {
        const char *varName = lhs->tok.lexeme;
        Symbol *sym = lookupVariableInScope(varName, ctx);
        if (!sym) {
            // check the variable is undeclared.
            semanticError(ctx, lhs->tok.line, lhs->tok.col,
                         "Undeclared variable '%s' in assignment", varName);
        }
    }
}

// Phase 2: Semantic checking and type checking
void performSemanticChecking(AstNode *node, SemanticContext *ctx) {
    if (!node) return;
    
    switch (node->kind) {
        case AST_FUNC_DEF:
        case AST_FUNC_DECL:
            // Need to enter function scope for semantic checking
            AstNode *funcHead = NULL;
            
            // Find the function head - it might be the first child or second child (after visibility)
            if (node->childCount >= 1) {
                if (node->children[0]->kind == AST_FUNC_HEAD) {
                    funcHead = node->children[0];
                } else if (node->childCount >= 2 && node->children[1]->kind == AST_FUNC_HEAD) {
                    funcHead = node->children[1]; // Skip visibility modifier
                }
            }
            
            if (funcHead) {
                const char *funcName = funcHead->tok.lexeme;                
                
                // Find the function symbol
                Symbol *funcSym = lookupFunctionInScope(funcName, ctx);
                if (!funcSym) {
                    // Try looking in the global scope if not found in current scope
                    funcSym = lookupSymbol(ctx->globalScope, funcName, 0);
                    if (funcSym && funcSym->kind != SYM_FUNC) {
                        funcSym = NULL; // Not a function
                    }
                }
                if (funcSym) {
                    // Create temporary scope with parameters
                    SymTable *funcScope = createSymTable(ctx->currentScope);
                    
                    // Add parameters to scope
                    for (int i = 0; i < funcSym->paramCount; i++) {
                        insertSymbol(funcScope, funcSym->params[i]->name, SYM_PARAM,
                                   funcSym->params[i]->type, 1, 
                                   funcSym->params[i]->line, funcSym->params[i]->col);
                    }
                    
                    SymTable *prevScope = ctx->currentScope;
                    Symbol *prevFunction = ctx->currentFunction;
                    ctx->currentScope = funcScope;
                    ctx->currentFunction = funcSym;
                    
                    // Check function body - FIRST process local declarations
                    if (node->childCount > 1) {
                        // First pass: process all local variable declarations
                        processLocalDeclarations(node->children[1], ctx);
                        // Second pass: do semantic checking
                        performSemanticChecking(node->children[1], ctx);
                    }

                    if(funcSym->type->kind != node->type->kind){
                        // return type mismatch in function declaration with the definition.
                        semanticError(ctx, node->tok.line, node->tok.col,
                                     "Return type mismatch in function '%s': declared %s but found %s",
                                     funcName, typeToString(funcSym->type), typeToString(node->type));
                    }
                    
                    ctx->currentScope = prevScope;
                    ctx->currentFunction = prevFunction;
                }
            } else {
                // Still process children in case there are statements to check
                for (int i = 0; i < node->childCount; i++) {
                    performSemanticChecking(node->children[i], ctx);
                }
            }
            break;
            
        case AST_LOCAL_VAR_DECL:
            // Process local variable declaration during semantic checking
            buildVarDecl(node, ctx);
            break;
            
        case AST_ASSIGN:
            checkAssignmentVariables(node, ctx);
            break;
            
        case AST_VARIABLE:
            checkVariable(node, ctx);
            break;
            
        case AST_RETURN_STMT:
            checkReturnStmt(node, ctx);
            break;
            
        case AST_BINOP:
        case AST_UNOP:
        case AST_INTLIT:
        case AST_FLOATLIT:
            checkExpression(node, ctx);
            break;
        case AST_F_CALL:
            checkFunctionCall(node, ctx);
            break;
            
        case AST_STAT_BLOCK:
        case AST_STATEMENT:
        case AST_SIMPLE_STMT:
        case AST_EXPR:
        case AST_ARITH_EXPR:
        case AST_TERM:
        case AST_FACTOR:
        case AST_PRIMARY:
        case AST_LIST:
            // Process containers that may contain assignments
            for (int i = 0; i < node->childCount; i++) {
                performSemanticChecking(node->children[i], ctx);
            }
            break;
            
        default:
            // Traverse children
            for (int i = 0; i < node->childCount; i++) {
                performSemanticChecking(node->children[i], ctx);
            }
            break;
    }
    
    // Process siblings
    if (node->sibling) {
        performSemanticChecking(node->sibling, ctx);
    }
}

// Add this new helper function
void processLocalDeclarations(AstNode *node, SemanticContext *ctx) {
    if (!node) return;
    
    if (node->kind == AST_VAR_DECL) {
        buildVarDecl(node, ctx);
    }
    
    // Process children
    for (int i = 0; i < node->childCount; i++) {
        processLocalDeclarations(node->children[i], ctx);
    }
    
    // Process siblings
    if (node->sibling) {
        processLocalDeclarations(node->sibling, ctx);
    }
}

void checkAssignment(AstNode *node, SemanticContext *ctx) {
    if (node->childCount < 2) return;
    
    AstNode *lhs = node->children[0];
    AstNode *rhs = node->children[1];
    
    Type *lhsType = getExpressionType(lhs, ctx);
    Type *rhsType = getExpressionType(rhs, ctx);
    
    if (lhsType && rhsType) {
        if (!areTypesCompatible(lhsType, rhsType)) {
            // check the type mismatch in assignment operation.
            semanticError(ctx, node->tok.line, node->tok.col,
                         "Type mismatch in assignment: cannot assign %s to %s",
                         typeToString(rhsType), typeToString(lhsType));
        }
    }
    
    // Continue checking children
    performSemanticChecking(lhs, ctx);
    performSemanticChecking(rhs, ctx);
}

void checkFunctionCall(AstNode *node, SemanticContext *ctx) {
    const char *funcName = node->tok.lexeme;
    Symbol *funcSym = lookupFunctionInScope(funcName, ctx);
    
    if (!funcSym) {
        // check the function is declared when it is calling.
        semanticError(ctx, node->tok.line, node->tok.col,
                     "Undeclared function '%s'", funcName);
        return;
    }
    
    // Check argument types
    int argCount = 0;
    AstNode *argNode = NULL;
    if (node->childCount > 0) {
        argNode = node->children[0];
    }
    
    while (argNode) {
        argCount++;
        argNode = argNode->sibling;
    }
    
    if (argCount != funcSym->paramCount) {
        // check the argument count missmatch in function calling.
        semanticError(ctx, node->tok.line, node->tok.col,
                     "Argument count mismatch in call to '%s': expected %d, got %d",
                     funcName, funcSym->paramCount, argCount);
        return;
    }
    
    // Check each argument type
    argNode = node->children[0];
    for (int i = 0; i < funcSym->paramCount; i++) {
        Type *argType = getExpressionType(argNode, ctx);
        Type *paramType = funcSym->params[i]->type;
        
        if (!areTypesCompatible(paramType, argType)) {
            // check the type mismatch for argument when function calling.
            semanticError(ctx, node->tok.line, node->tok.col,
                         "Type mismatch for argument %d in call to '%s': expected %s, got %s",
                         i + 1, funcName, typeToString(paramType), typeToString(argType));
        }
        
        argNode = argNode->sibling;
    }
}

void checkVariable(AstNode *node, SemanticContext *ctx) {
    if (node->childCount < 1) return;
    
    AstNode *idNode = node->children[0];
    
    // Handle both direct ID nodes and SELF nodes
    if (idNode->kind == AST_ID) {
        const char *varName = idNode->tok.lexeme;
        Symbol *sym = lookupVariableInScope(varName, ctx);
        
        if (!sym) {
            // check the variable is undeclared.
            semanticError(ctx, idNode->tok.line, idNode->tok.col,
                         "Undeclared variable '%s'", varName);
        } else {
            node->sym = sym;
            node->type = sym->type;
        }
    } else if (idNode->kind == AST_SELF) {
        // Handle self references - need access to current class
        if (!ctx->currentClass) {
            semanticError(ctx, idNode->tok.line, idNode->tok.col,
                         "'self' used outside of class context");
        } else {
            node->sym = ctx->currentClass;
            node->type = ctx->currentClass->type;
        }
    }
    
    // Check other parts of the variable (indices, member access)
    for (int i = 0; i < node->childCount; i++) {
        performSemanticChecking(node->children[i], ctx);
    }
}

void checkReturnStmt(AstNode *node, SemanticContext *ctx) {
    if (!ctx->currentFunction) {
        semanticError(ctx, node->tok.line, node->tok.col,
                     "Return statement outside of function");
        return;
    }
    
    Type *expectedType = ctx->currentFunction->type;
    Type *actualType = NULL;
    
    if (node->childCount > 0 && node->children[0]) {
        actualType = getExpressionType(node->children[0], ctx);
        performSemanticChecking(node->children[0], ctx);
    } else {
        actualType = createType(TYPE_VOID, NULL, NULL, 0);
    }
    
    if (expectedType && actualType) {
        if (!areTypesCompatible(expectedType, actualType)) {
            semanticError(ctx, node->tok.line, node->tok.col,
                         "Return type mismatch: expected %s, got %s",
                         typeToString(expectedType), typeToString(actualType));
        }
    }
}

void checkExpression(AstNode *node, SemanticContext *ctx) {
    // Set the type for this expression node
    node->type = getExpressionType(node, ctx);
    
    // Continue checking children
    for (int i = 0; i < node->childCount; i++) {
        performSemanticChecking(node->children[i], ctx);
    }
}

// Helper functions
Type* getExpressionType(AstNode *node, SemanticContext *ctx) {
    if (!node) return NULL;
    
    switch (node->kind) {
        case AST_INTLIT:
            return createType(TYPE_INT, NULL, NULL, 0);
            
        case AST_FLOATLIT:
            return createType(TYPE_FLOAT, NULL, NULL, 0);
            
        case AST_VARIABLE:
            if (node->sym) {
                return node->sym->type;
            }
            // Try to resolve variable
            if (node->childCount > 0 && node->children[0]->kind == AST_ID) {
                Symbol *sym = lookupVariableInScope(node->children[0]->tok.lexeme, ctx);
                if (sym) {
                    node->sym = sym;
                    return sym->type;
                } else {
                    // Report error for undeclared variable
                    semanticError(ctx, node->children[0]->tok.line, node->children[0]->tok.col,
                                 "Undeclared variable '%s'", node->children[0]->tok.lexeme);
                }
            }
            return NULL;
            
        case AST_BINOP:
            // For arithmetic operations, return the common type
            if (node->childCount >= 2) {
                Type *left = getExpressionType(node->children[0], ctx);
                Type *right = getExpressionType(node->children[1], ctx);
                
                if (left && right) {
                    if (left->kind == TYPE_FLOAT || right->kind == TYPE_FLOAT) {
                        return createType(TYPE_FLOAT, NULL, NULL, 0);
                    } else if (left->kind == TYPE_INT && right->kind == TYPE_INT) {
                        return createType(TYPE_INT, NULL, NULL, 0);
                    }
                }
            }
            return NULL;
            
        case AST_ID:
            // Handle direct ID references (variables without AST_VARIABLE wrapper)
            {
                Symbol *sym = lookupVariableInScope(node->tok.lexeme, ctx);
                if (sym) {
                    node->sym = sym;
                    return sym->type;
                } else {
                    // Report error for undeclared variable
                    semanticError(ctx, node->tok.line, node->tok.col,
                                 "Undeclared variable '%s'", node->tok.lexeme);
                }
            }
            return NULL;
            
        default:
            return NULL;
    }
}

Symbol* lookupVariableInScope(const char *name, SemanticContext *ctx) {
    return lookupSymbol(ctx->currentScope, name, 0);
}

Symbol* lookupFunctionInScope(const char *name, SemanticContext *ctx) {
    Symbol *sym = lookupSymbol(ctx->currentScope, name, 0);
    if (sym && sym->kind == SYM_FUNC) {
        return sym;
    }
    return NULL;
}

void semanticError(SemanticContext *ctx, int line, int col, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    
    fprintf(ctx->errorFile, "Semantic error at line %d, col %d: ", line, col);
    vfprintf(ctx->errorFile, fmt, args);
    fprintf(ctx->errorFile, "\n");
    
    ctx->errorCount++;
    va_end(args);
}

void outputSymbolTable(SymTable *table, FILE *out, int depth) {
    if (!table || !table->symbols) {
        return;
    }
    
    // Print table header with title
    for (int i = 0; i < depth; i++) {
        fprintf(out, "  ");
    }
    fprintf(out, "╔══════════════════════════════════════════════════════════════════════════════════════╗\n");
    
    for (int i = 0; i < depth; i++) {
        fprintf(out, "  ");
    }
    fprintf(out, "║                                     SYMBOL TABLE                                     ║\n");
    
    for (int i = 0; i < depth; i++) {
        fprintf(out, "  ");
    }
    fprintf(out, "╠═════════════════════╦══════════╦═════════════════╦════════╦══════╦═════╦═════════════╣\n");
    
    for (int i = 0; i < depth; i++) {
        fprintf(out, "  ");
    }
    fprintf(out, "║ %-19s ║ %-8s ║ %-15s ║ %-6s ║ %-4s ║ %-3s ║ %-11s ║\n", 
            "Symbol Name", "Kind", "Type", "Public", "Line", "Col", "Additional");
    
    for (int i = 0; i < depth; i++) {
        fprintf(out, "  ");
    }
    fprintf(out, "╠═════════════════════╬══════════╬═════════════════╬════════╬══════╬═════╬═════════════╣\n");
    
    Symbol *sym = table->symbols;
    while (sym) {
        for (int i = 0; i < depth; i++) {
            fprintf(out, "  ");
        }
        
        // Get symbol kind string
        const char *kindStr = sym_name(sym->kind);
        
        // Get type string
        char *typeStr = sym->type ? typeToString(sym->type) : strdup("unknown");
        
        // Additional info based on symbol kind
        char additionalInfo[12] = "";
        if (sym->kind == SYM_FUNC || sym->kind == SYM_F_DECL) {
            snprintf(additionalInfo, sizeof(additionalInfo), "%d params", sym->paramCount);
        } else if(sym->kind == SYM_F_CALL) {
            snprintf(additionalInfo, sizeof(additionalInfo), "%d args", sym->paramCount);
        } else if (sym->kind == SYM_CLASS) {
            snprintf(additionalInfo, sizeof(additionalInfo), "%d parents", sym->parentCount);
        } else {
            strncpy(additionalInfo, " - " , sizeof(additionalInfo));
            snprintf(additionalInfo + 4, sizeof(additionalInfo) - 4, " ");
        }
        
        // Truncate strings if too long
        char truncName[20], truncKind[9], truncType[16];
        snprintf(truncName, sizeof(truncName), "%.19s", sym->name);
        snprintf(truncKind, sizeof(truncKind), "%.8s", kindStr);
        snprintf(truncType, sizeof(truncType), "%.15s", typeStr);
        
        fprintf(out, "║ %-19s ║ %-8s ║ %-15s ║ %-6s ║ %4d ║ %3d ║ %-11s ║\n",
                truncName, truncKind, truncType, 
                sym->isPublic ? "Yes" : "No", sym->line, sym->col, additionalInfo);
        
        free(typeStr);
        
        // Print function parameters
        if ((sym->kind == SYM_FUNC || sym->kind == SYM_F_DECL) && sym->paramCount > 0) {
            for (int j = 0; j < sym->paramCount; j++) {
                for (int i = 0; i < depth; i++) {
                    fprintf(out, "  ");
                }
                
                char *paramTypeStr = sym->params[j]->type ? typeToString(sym->params[j]->type) : strdup("unknown");
                char truncParamName[24], truncParamType[18];
                snprintf(truncParamName, sizeof(truncParamName), "  └─ %-14s", sym->params[j]->name);
                snprintf(truncParamType, sizeof(truncParamType), "%-15s", paramTypeStr);

                char paramCol[12];
                snprintf(paramCol, sizeof(paramCol), " - ");
                
                fprintf(out, "║ %-19s ║ %-8s ║ %-15s ║ %-6s ║ %4d ║ %3d ║ %-11s ║\n",
                        truncParamName, "Param", truncParamType, 
                        sym->params[j]->isPublic ? "Yes" : "No", 
                        sym->params[j]->line, sym->params[j]->col, paramCol);
                
                free(paramTypeStr);
            }
        }
        
        // Print class inheritance info
        if (sym->kind == SYM_CLASS && sym->parentCount > 0) {
            for (int j = 0; j < sym->parentCount; j++) {
                for (int i = 0; i < depth; i++) {
                    fprintf(out, "  ");
                }
                
                char truncParentName[20];
                snprintf(truncParentName, sizeof(truncParentName), "  isa %.12s", sym->parents[j]);

                fprintf(out, "║ %-19s ║ %-8s ║ %-15s ║ %-6s ║ %-4s ║ %-3s  %-11s ║\n",
                        truncParentName, "Parent", "class", "N/A", "-", "-", "inheritance");
            }
        }
        
        sym = sym->next;
    }
    
    // Print table footer
    for (int i = 0; i < depth; i++) {
        fprintf(out, "  ");
    }
    fprintf(out, "╚═════════════════════╩══════════╩═════════════════╩════════╩══════╩═════╩═════════════╝\n");
    
    // Print class member tables
    sym = table->symbols;
    while (sym) {
        if ((sym->kind == SYM_CLASS||sym->kind == SYM_IMPLEMENT||sym->kind==SYM_FUNC) && sym->members) {
            for (int i = 0; i < depth; i++) {
                fprintf(out, "  ");
            }
            fprintf(out, "\n");
            for (int i = 0; i < depth; i++) {
                fprintf(out, "  ");
            }
            if(sym->kind == SYM_CLASS) {
                fprintf(out, "┌─ Members of class '%s' ─┐\n", sym->name);
            } else if(sym->kind == SYM_IMPLEMENT) {
                fprintf(out, "┌─ Members of implementation for class '%s' ─┐\n", sym->name);
            } else if(sym->kind == SYM_FUNC) {
                fprintf(out, "┌─ Members of function '%s' ─┐\n", sym->name);
            }
            outputSymbolTable(sym->members, out, depth+1);
        }
        sym = sym->next;
    }
}
