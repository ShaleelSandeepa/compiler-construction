#ifndef SYMTAB_H
#define SYMTAB_H
#include "tokens.h"
#include <stdlib.h>
#include <string.h>
typedef enum
{
    SYM_VAR,
    SYM_FUNC,
    SYM_CLASS,
    SYM_PARAM,
    SYM_IMPLEMENT,
    SYM_F_DECL,
    SYM_ATTRIBUTE,
    SYM_F_CALL
} SymKind;
typedef enum
{
    TYPE_INT,
    TYPE_FLOAT,
    TYPE_VOID,
    TYPE_CLASS,
    TYPE_ARRAY,
    TYPE_ERROR
} TypeKind;
typedef struct Type
{
    TypeKind kind;
    char *className;
    struct Type *base;
    int arrayDims;           // Number of array dimensions
    int *arraySize;          // Array to hold sizes for each dimension (e.g., [5][10] -> {5, 10})
} Type;
typedef struct Symbol
{
    char *name;
    SymKind kind;
    Type *type;
    int isPublic;
    int line;
    int col;
    struct Symbol **params;
    int paramCount;
    char **parents;
    int parentCount;
    struct SymTable *members;
    struct Symbol *next;
} Symbol;
typedef struct SymTable
{
    Symbol *symbols;
    struct SymTable *parent;
    int symbolCount;
} SymTable;
extern SymTable *globalSymTab;
extern FILE *sem_err;
SymTable *createSymTable(SymTable *parent);
void destroySymTable(SymTable *table);
Symbol *insertSymbol(SymTable *table, const char *name, SymKind kind, Type *type, int isPublic, int line, int col);
Symbol *lookupSymbol(SymTable *table, const char *name, int localOnly);
Type *createType(TypeKind kind, const char *className, Type *base, int arrayDims);
void destroyType(Type *type);
void printSymTable(SymTable *table, int depth, FILE *out);

// Check if two types are compatible
int areTypesCompatible(Type *type1, Type *type2);
// Convert a Type to a string
char *typeToString(Type *type);

const char* sym_name(SymKind kind);

#endif