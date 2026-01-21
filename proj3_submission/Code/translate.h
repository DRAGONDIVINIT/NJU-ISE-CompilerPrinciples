#ifndef __TRANSLATE_H__
#define __TRANSLATE_H__

#include "syntax_tree.h"
#include "context.h"

string_t *new_label();
string_t *new_temp();
string_t *intermediate_int(int value);
string_t *intermediate_float(float value);
string_t *label(string_t *name);
string_t *function(string_t *name);
string_t *assign(string_t *left, string_t *right);
string_t *operate(string_t *left, string_t *op, string_t *right);
string_t *from_addr(string_t *name);
string_t *to_addr(string_t *name);
string_t *goto_label(string_t *label);
string_t *if_goto(string_t *cond, string_t *label);
string_t *return_value(string_t *value);
string_t *alloc(string_t *name, int size);
string_t *arg(string_t *value);
string_t *call(string_t *name);
string_t *params(ctx_paramlist_t *paramlist);
string_t *param(string_t *name);
string_t *read(string_t *name);
string_t *write(string_t *name);

void translate_Program(FILE *out_stream, syntax_node_t *program);
string_t *translate_ExtDefList(context_t *context, syntax_node_t *extdeflist);
string_t *translate_ExtDef(context_t *context, syntax_node_t *extdef);
string_t *translate_ExtDecList(context_t *context, syntax_node_t *extdeclist);
void translate_Specifier(context_t *context, syntax_node_t *specifier);
void translate_StructSpecifier(context_t *context, syntax_node_t *structspecifier);
string_t *translate_VarDec(context_t *context, syntax_node_t *vardec);
string_t *translate_FunDef(context_t *context, syntax_node_t *fundec, syntax_node_t *compst);
string_t *translate_FunDec(context_t *context, syntax_node_t *fundec);
void translate_VarList(context_t *context, syntax_node_t *varlist, ctx_paramlist_t *paramlist, bool is_def);
ctx_param_t *translate_ParamDec(context_t *context, syntax_node_t *paramdec, bool is_def);
string_t *translate_CompSt(context_t *context, syntax_node_t *compst);
string_t *translate_StmtList(context_t *context, syntax_node_t *stmtlist);
string_t *translate_Stmt(context_t *context, syntax_node_t *stmt);
string_t *translate_DefList(context_t *context, syntax_node_t *deflist);
string_t *translate_Def(context_t *context, syntax_node_t *def);
string_t *translate_DecList(context_t *context, syntax_node_t *declist);
string_t *translate_Dec(context_t *context, syntax_node_t *dec);
string_t *translate_Cond(context_t *context, syntax_node_t *exp, string_t *label_true, string_t *label_false);
ctx_exp_t translate_Exp(context_t *context, syntax_node_t *exp);
string_t *translate_Args(context_t *context, ctx_func_t *func, syntax_node_t *args);

#endif // __TRANSLATE_H__
