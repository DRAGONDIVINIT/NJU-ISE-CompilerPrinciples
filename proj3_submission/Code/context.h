#ifndef __CONTEXT_H__
#define __CONTEXT_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdarg.h>

typedef struct ctx_type ctx_type_t;
typedef struct ctx_var ctx_var_t;
typedef struct ctx_varlist ctx_varlist_t;
typedef struct ctx_param ctx_param_t;
typedef struct ctx_paramlist ctx_paramlist_t;
typedef struct ctx_func ctx_func_t;
typedef struct ctx_funclist ctx_funclist_t;
typedef struct ctx_struct_var_item ctx_struct_var_item_t;
typedef struct ctx_struct_varlist ctx_struct_varlist_t;
typedef struct ctx_struct ctx_struct_t;
typedef struct ctx_structlist ctx_structlist_t;
typedef struct ctx_structstack_item ctx_structstack_item_t;
typedef struct ctx_structstack ctx_structstack_t;
typedef struct _context context_t;
typedef struct string_item string_item_t;
typedef struct string string_t;
typedef struct ctx_exp ctx_exp_t;

struct string_item {
  char                *text;
  bool                should_free;
  struct string_item  *next;
};

struct string {
  string_item_t *head;
  string_item_t *tail;
};

bool        string_empty(string_t *s);
string_t    *string_literal(char *s);
string_t    *string_new(int len);
void        string_free(string_t *s);
string_t    *string_append(string_t *s1, string_t *s2);
string_t    *string_join(int size, ...);
void        string_print(FILE *out_steam, string_t *str);
string_t    *string_copy(string_t *str);

struct ctx_type {
  char          *type_name;
  ctx_struct_t  *struct_type;
  bool          is_struct;
  int           array_dim;
};

bool ctx_type_equal(ctx_type_t type1, ctx_type_t type2);
bool ctx_type_empty(ctx_type_t type);

struct ctx_var {
  ctx_type_t    type;
  char          *name;
  int           lineno;
  int           mem_offset;
  ctx_var_t     *next;
  ctx_struct_t  *struct_belong;
  bool          is_param;
};

struct ctx_varlist {
  ctx_var_t *head, *tail;
};

ctx_varlist_t *ctx_varlist_create();
void ctx_varlist_append(ctx_varlist_t *varlist, ctx_var_t *var);
void ctx_varlist_destroy(ctx_varlist_t *varlist);

struct ctx_struct_var_item {
  ctx_var_t             *var;
  ctx_struct_var_item_t *next;
};

struct ctx_struct_varlist {
  int size;
  ctx_struct_var_item_t *head, *tail;
};

ctx_struct_varlist_t *ctx_struct_varlist_create();
void ctx_struct_varlist_append(ctx_struct_varlist_t *varlist, ctx_var_t *var);
void ctx_struct_varlist_destroy(ctx_struct_varlist_t *varlist);

struct ctx_struct {
  char                  *name;
  int                   lineno;
  ctx_struct_t          *next;
  ctx_struct_varlist_t  *vars;
  ctx_struct_t          *struct_belong;
};

struct ctx_structlist {
  ctx_struct_t *head, *tail;
};

ctx_structlist_t *ctx_structlist_create();
void ctx_structlist_append(ctx_structlist_t *structlist, ctx_struct_t *struc);
void ctx_structlist_destroy(ctx_structlist_t *structlist);

struct ctx_structstack_item {
  ctx_struct_t *struct_type;
  ctx_structstack_item_t *next;
};

struct ctx_structstack {
  int size;
  ctx_structstack_item_t *top;
};

ctx_structstack_t *ctx_structstack_create();
void ctx_structstack_push(ctx_structstack_t *stack, ctx_struct_t *struct_type);
ctx_struct_t *ctx_structstack_pop(ctx_structstack_t *stack);
void ctx_structstack_destroy(ctx_structstack_t *stack);

struct ctx_param {
  ctx_type_t  type;
  bool        is_pointer;
  ctx_param_t *next;
  string_t    *name;
};

struct ctx_paramlist {
  int size;
  ctx_param_t *head, *tail;
};

ctx_paramlist_t *ctx_paramlist_create();
void ctx_paramlist_append(ctx_paramlist_t *paramlist, ctx_param_t *param);
bool ctx_paramlist_equal(ctx_paramlist_t *params1, ctx_paramlist_t *params2);
void ctx_paramlist_destroy(ctx_paramlist_t *paramlist);

struct ctx_func {
  bool            is_defined;
  char            *name;
  ctx_type_t      return_type;
  ctx_paramlist_t *params;
  int             lineno;
  ctx_func_t      *next;
};

struct ctx_funclist {
  ctx_func_t *head, *tail;
};

ctx_funclist_t *ctx_funclist_create();
void ctx_funclist_append(ctx_funclist_t *funclist, ctx_func_t *func);
void ctx_funclist_destroy(ctx_funclist_t *funclist);

struct ctx_exp {
  ctx_type_t  type;
  string_t    *translation;
  string_t    *name;
  bool        is_left;
  bool        is_pointer;
};

#define DEBUG(...) {}

struct _context {
  ctx_type_t          cur_type;
  ctx_structstack_t   *structstack;
  ctx_varlist_t       *varlist;
  ctx_funclist_t      *funclist;
  ctx_structlist_t    *structlist;
};

extern unsigned err_sematic;
extern bool vis[4096];

void ctx_sematic_err(char *fmt, int lineno, char *msg);

context_t *ctx_create();
void ctx_destroy(context_t *context);

void ctx_new_var(context_t *context, char *name, int lineno, int array_dim);
ctx_var_t *ctx_find_var(context_t *context, char *name);
ctx_var_t *ctx_find_var_by_struct(context_t *context, char *name, ctx_struct_t *struct_type);

void ctx_new_func(context_t *context, char *name, int lineno, ctx_type_t return_type, ctx_paramlist_t *params, bool is_def);
ctx_func_t *ctx_find_func(context_t *context, char *name);

void ctx_new_struct(context_t *context, char *name, int lineno);
ctx_struct_t *ctx_find_struct(context_t *context, char *name);

#endif // __CONTEXT_H__