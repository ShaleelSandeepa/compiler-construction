#include <stdio.h>
#include <string.h>
#include "utils.h"
#include "symtab.h"
#include "ast.h"

SymTable *globalSymTab = NULL;
FILE *sem_err = NULL;
SymTable *createSymTable(SymTable *parent) {
    SymTable *table = malloc(sizeof(SymTable));
    if (!table) {
        printf("Error: Failed to allocate memory for symbol table.\n");
        exit(1);
    }
    table->parent = parent;
    table->symbols = NULL; // Initialize symbol list
    table->symbolCount = 0;
    return table;
}
void destroySymTable(SymTable *table)
{
    Symbol *sym = table->symbols;
    while (sym)
    {
        Symbol *next = sym->next;
        free(sym->name);
        destroyType(sym->type);
        if (sym->kind == SYM_FUNC)
        {
            for (int i = 0; i < sym->paramCount; i++)
            {
                free(sym->params[i]->name);
                destroyType(sym->params[i]->type);
                free(sym->params[i]);
            }
            free(sym->params);
        }
        else if (sym->kind == SYM_CLASS)
        {
            destroySymTable(sym->members);
            for (int i = 0; i < sym->parentCount; i++)
            {
                free(sym->parents[i]);
            }
            free(sym->parents);
        }
        free(sym);
        sym = next;
    }
    free(table);
}
Symbol *insertSymbol(SymTable *table, const char *name, SymKind kind, Type *type, int isPublic, int line, int col)
{
    if (!table) {
        printf("Error: Symbol table is NULL.\n");
        return NULL;
    }
    if (!name) {
        printf("Error: Symbol name is NULL.\n");
        return NULL;
    }
    Symbol *existing = lookupSymbol(table, name, 1);
    if (existing && existing->kind == kind)
    {        
        return NULL;
    }
    Symbol *sym = (Symbol *)malloc(sizeof(Symbol));
    sym->name = strdup(name);
    sym->kind = kind;
    sym->type = type;
    sym->isPublic = isPublic;
    sym->line = line;
    sym->col = col;
    sym->params = NULL;
    sym->paramCount = 0;
    sym->parents = NULL;
    sym->parentCount = 0;
    sym->members = NULL;
    sym->next = table->symbols;
    table->symbols = sym;
    return sym;
}
Symbol *lookupSymbol(SymTable *table, const char *name, int localOnly)
{
    SymTable *current = table;
    while (current)
    {
        Symbol *sym = current->symbols;
        while (sym)
        {
            if (strcmp(sym->name, name) == 0)
                return sym;
            sym = sym->next;
        }
        if (localOnly)
            break;
        current = current->parent;
    }
    return NULL;
}
Type *createType(TypeKind kind, const char *className, Type *base, int arrayDims)
{
    Type *type = (Type *)malloc(sizeof(Type));
    type->kind = kind;
    type->className = className ? strdup((const char *)className) : NULL;
    type->base = base;
    type->arrayDims = arrayDims;
    type->arraySize = NULL; // Initialize to NULL, will be set later if needed
    return type;
}
void destroyType(Type *type)
{
    if (type->className)
        free(type->className);
    if (type->arraySize)
        free(type->arraySize);
    if (type->base)
        destroyType(type->base);
    free(type);
}
void printSymTable(SymTable *table, int depth, FILE *out)
{
    if (!table || !table->symbols) {
        return;
    }
    
    // Print table header with borders
    for (int i = 0; i < depth; i++) {
        fprintf(out, "  ");
    }
    fprintf(out, "┌─────────────────────┬──────────┬─────────────────┬────────┬──────┬─────┐\n");
    
    for (int i = 0; i < depth; i++) {
        fprintf(out, "  ");
    }
    fprintf(out, "│ %-19s │ %-8s │ %-15s │ %-6s │ %-4s │ %-3s │\n", 
            "Symbol Name", "Kind", "Type", "Public", "Line", "Col");
    
    for (int i = 0; i < depth; i++) {
        fprintf(out, "  ");
    }
    fprintf(out, "├─────────────────────┼──────────┼─────────────────┼────────┼──────┼─────┤\n");
    
    Symbol *sym = table->symbols;
    while (sym)
    {
        for (int i = 0; i < depth; i++) {
            fprintf(out, "  ");
        }
        
        // Get symbol kind string
        const char *kindStr = "";
        switch (sym->kind) {
            case SYM_VAR: kindStr = "VAR"; break;
            case SYM_FUNC: kindStr = "FUNC"; break;
            case SYM_CLASS: kindStr = "CLASS"; break;
            case SYM_PARAM: kindStr = "PARAM"; break;
            case SYM_IMPLEMENT: kindStr = "IMPL"; break;
            case SYM_F_DECL: kindStr = "F_DECL"; break;
            case SYM_ATTRIBUTE: kindStr = "ATTR"; break;
            case SYM_F_CALL: kindStr = "F_CALL"; break;
            default: kindStr = "UNKNOWN"; break;
        }
        
        // Get type string
        char *typeStr = sym->type ? typeToString(sym->type) : strdup("unknown");
        
        // Truncate strings if too long
        char truncName[20], truncType[16];
        snprintf(truncName, sizeof(truncName), "%.19s", sym->name);
        snprintf(truncType, sizeof(truncType), "%.15s", typeStr);
        
        fprintf(out, "│ %-19s │ %-8s │ %-15s │ %-6s │ %4d │ %3d │\n",
                truncName, kindStr, truncType, 
                sym->isPublic ? "Yes" : "No", sym->line, sym->col);
        
        free(typeStr);
        
        // Print function parameters if any
        if ((sym->kind == SYM_FUNC || sym->kind == SYM_F_DECL) && sym->paramCount > 0) {
            // for (int i = 0; i < depth; i++) {
            //     fprintf(out, "  ");
            // }
            // fprintf(out, "├─────────────────────┼──────────┼─────────────────┼────────┼──────┼─────┤\n");
            
            for (int j = 0; j < sym->paramCount; j++) {
                for (int i = 0; i < depth; i++) {
                    fprintf(out, "  ");
                }
                
                char *paramTypeStr = sym->params[j]->type ? typeToString(sym->params[j]->type) : strdup("unknown");
                char truncParamName[24], truncParamType[18];
                snprintf(truncParamName, sizeof(truncParamName), "  └─ %-14s", sym->params[j]->name);
                snprintf(truncParamType, sizeof(truncParamType), "%-15s", paramTypeStr);
                
                fprintf(out, "│ %-19s │ %-8s │ %-15s │ %-6s │ %4d │ %3d │\n",
                        truncParamName, "PARAM", truncParamType, 
                        sym->params[j]->isPublic ? "Yes" : "No", 
                        sym->params[j]->line, sym->params[j]->col);
                
                free(paramTypeStr);
            }
        }
        
        sym = sym->next;
    }
    
    // Print table footer
    for (int i = 0; i < depth; i++) {
        fprintf(out, "  ");
    }
    fprintf(out, "└─────────────────────┴──────────┴─────────────────┴────────┴──────┴─────┘\n");
    
    // Print members if any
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
            printSymTable(sym->members, depth+1, out);
        }
        sym = sym->next;
    }
}

// Check if two types are compatible
int areTypesCompatible(Type *type1, Type *type2) {
    if (!type1 || !type2) {
        return 0; // Null types are not compatible
    }

    // Check if the kinds match
    if (type1->kind != type2->kind) {
        // Special case: allow int to float conversion
        if ((type1->kind == TYPE_INT && type2->kind == TYPE_FLOAT) ||
            (type1->kind == TYPE_FLOAT && type2->kind == TYPE_INT)) {
            return 1;
        }
        return 0; // Different kinds are not compatible
    }

    // If the type is a class, check the class name
    if (type1->kind == TYPE_CLASS) {
        if (type1->className && type2->className) {
            return strcmp(type1->className, type2->className) == 0;
        }
        return 0; // One or both class names are missing
    }
    
    // If the type is an array, check base types and dimensions
    if (type1->kind == TYPE_ARRAY) {
        if (type1->arrayDims != type2->arrayDims) {
            return 0;
        }
        return areTypesCompatible(type1->base, type2->base);
    }

    // For other types (e.g., TYPE_INT, TYPE_FLOAT), the kinds already match
    return 1;
}

// Convert a Type to a string
char *typeToString(Type *type) {
    if (!type) {
        return strdup("null");
    }

    switch (type->kind) {
        case TYPE_INT:
            return strdup("integer");
        case TYPE_FLOAT:
            return strdup("float");
        case TYPE_VOID:
            return strdup("void");
        case TYPE_CLASS:
            if (type->className) {
                char *result = malloc(strlen("class ") + strlen(type->className) + 1);
                sprintf(result, "class %s", type->className);
                return result;
            }
            return strdup("class <unknown>");
        case TYPE_ARRAY: {
            char *baseStr = typeToString(type->base);
            
            // Build array dimension string with actual sizes
            char dimStr[256] = "";
            int offset = 0;
            
            for (int i = 0; i < type->arrayDims; i++) {
                if (type->arraySize && type->arraySize[i] > 0) {
                    // Show actual size
                    offset += snprintf(dimStr + offset, sizeof(dimStr) - offset, "[%d]", type->arraySize[i]);
                } else {
                    // Show empty brackets for unsized dimensions
                    offset += snprintf(dimStr + offset, sizeof(dimStr) - offset, "[]");
                }
            }
            
            char *result = malloc(strlen(baseStr) + strlen(dimStr) + 1);
            sprintf(result, "%s%s", baseStr, dimStr);
            free(baseStr);
            return result;
        }
        case TYPE_ERROR:
            return strdup("error");
        default:
            return strdup("<unknown>");
    }
}

const char* sym_name(SymKind kind) {
    switch (kind) {
        case SYM_VAR: return "Variable";
        case SYM_FUNC: return "Func";
        case SYM_CLASS: return "Class";
        case SYM_PARAM: return "Parameter";
        case SYM_IMPLEMENT: return "Implement";
        case SYM_F_DECL: return "FuncDecl";
        case SYM_ATTRIBUTE: return "Attribute";
        case SYM_F_CALL: return "FuncCall";
        default: return "Unknown Symbol Kind";
    }
}