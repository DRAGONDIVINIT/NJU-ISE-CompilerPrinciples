#ifndef __SYMBOL_TABLE_H__
#define __SYMBOL_TABLE_H__


#include "syntax_tree.h"


typedef struct struc struc_t;
typedef struct func func_t;

typedef struct _type {
  char *type;
  struc_t *struct_type;
  int array_dim;
} type_t;

// Variables
typedef struct var {
  char        *name;
  type_t      type;
  bool        is_in_struct;
  struc_t     *struc_belong;
  struct var  *next;
  int         lineno;
} var_t;


bool type_equal(type_t type1, type_t type2);

bool type_empty(type_t type);

void new_var(syntax_node_t *specifier, syntax_node_t *identifier, int array_dim);

var_t *find_var(syntax_node_t *identifier);
var_t *find_var_by_struct(syntax_node_t *identifier, struc_t *struc);

bool check_assign_left(syntax_node_t *node);

// Functions
typedef struct param {
  type_t type;
  struct param *next;
} param_t;

struct func {
  bool        is_defined;
  char        *name;
  type_t      return_type;
  int         param_num;
  param_t     *params_head, *params_tail;
  struct func *next;
  int         lineno;
};

bool same_params(func_t *func1, func_t *func2);

void get_func_params(func_t *function, syntax_node_t *varTABLE, bool is_def);

void new_func(syntax_node_t *specifier, syntax_node_t *identifier, syntax_node_t *varTABLE, bool is_def);

func_t *find_func(syntax_node_t *node);


// Structs
struct struc {
  char *name;
  int is_in_struct;
  struct struc *struc_belong;
  struct struc *next;
  int lineno;
};

void new_struc(syntax_node_t *identifier);

struc_t *find_struc(syntax_node_t *node);
struc_t *find_struc_by_name(char *name);


// Expression
typedef struct {
  type_t type;
  bool is_left;
} exp_t;

// =======NEW========

void Program(syntax_node_t* program);

void ExtDefTABLE(syntax_node_t* extdefTABLE);

void ExtDef(syntax_node_t* extdef);

void ExtDecTABLE(syntax_node_t *extdecTABLE,syntax_node_t* specifier);

type_t Specifier(syntax_node_t *specifier);

type_t VarDec(syntax_node_t *vardec,syntax_node_t* specifier);

void FunDec(syntax_node_t *fundec,syntax_node_t* specifier);

void FunDef(syntax_node_t *fundec,syntax_node_t* specifier,syntax_node_t* compst);

void CompSt(syntax_node_t* compst);

void StmtTABLE(syntax_node_t* stmtTABLE);

void Stmt(syntax_node_t* stmt);

void DefTABLE(syntax_node_t* defTABLE);

void Def(syntax_node_t* def);

void DecTABLE(syntax_node_t* decTABLE,syntax_node_t* specifier);

void Dec(syntax_node_t* dec,syntax_node_t* specifier);

exp_t Exp(syntax_node_t* exp);

bool Args(func_t *func, syntax_node_t *args);

#endif // __SYMBOL_TABLE_H__
