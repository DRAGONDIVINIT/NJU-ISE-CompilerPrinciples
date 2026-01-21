#ifndef __TRANSLATE_H__
#define __TRANSLATE_H__

#include "syntax_tree.h"
#include "operand.h"
#include "cache.h"

#define DEBUG(...) {}

extern operands_t *var_list;
extern intercodes_t *intercodes;

void push_var(operands_t **, operand_t);
void push_intercode(intercode_t);
void print_intercodes(FILE *);
char *new_const(int);
char *new_temp();
char *new_label();
void finalize_translator();

void translate_Program(syntax_node_t *);
void translate_ExtDefList(syntax_node_t *);
void translate_ExtDef(syntax_node_t *);
void translate_ExtDecList(syntax_node_t *);
void translate_Specifier(syntax_node_t *);
void translate_VarDec(syntax_node_t *);
void translate_FunDec(syntax_node_t *, syntax_node_t *);
void translate_VarList(syntax_node_t *);
void translate_ParamDec(syntax_node_t *);
void translate_CompSt(syntax_node_t *);
void translate_StmtList(syntax_node_t *);
void translate_Stmt(syntax_node_t *);
void translate_DefList(syntax_node_t *);
void translate_Def(syntax_node_t *);
void translate_DecList(syntax_node_t *);
void translate_Dec(syntax_node_t *);
void translate_Cond(syntax_node_t *, char *, char *);
operand_t translate_Exp(syntax_node_t *);
void translate_Args(syntax_node_t *);

#endif // __TRANSLATE_H__