#include "symbol_table.h"
#define DPRINTF(msg, param) {}

extern unsigned err_sematic;
extern bool vis[4096];

var_t *varlist_head, *varlist_tail;

func_t *funclist_head, *funclist_tail;
int is_in_func = 0;
func_t *current_func;

struc_t *struclist_head, *struclist_tail;
int is_in_struct = 0;
struc_t *current_struc = NULL;

void sematic_err(char *fmt, int lineno, char *msg) {
  if (!vis[lineno]) {
    vis[lineno] = true;
    err_sematic = true;
    printf(fmt, lineno, msg);
  }
}

// Variables
bool type_equal(type_t type1, type_t type2) {
  if (type_empty(type1) || type_empty(type2)) {
    return false;
  }
  if (type1.struct_type != type2.struct_type) {
    return false;
  }
  if (type1.struct_type == NULL && strcmp(type1.type, type2.type) != 0) {
    return false;
  }
  if (type1.array_dim != type2.array_dim) {
    return false;
  }
  return true;
}

bool type_empty(type_t type) {
  return type.array_dim == 0 && type.struct_type == NULL && type.type == NULL;
}

void new_var(syntax_node_t *specifier, syntax_node_t *identifier, int array_dim) {
  var_t *var_found = find_var(identifier);
  if (var_found != NULL) {
    if (is_in_struct > 0 && var_found->is_in_struct) {
      if (var_found->struc_belong == current_struc && var_found->lineno != identifier->lineno) {
        sematic_err("Error type 15 at Line %d: Redefined Field '%s'.\n", identifier->lineno, identifier->value);
      }
    } else {
      sematic_err("Error type 3 at Line %d: Redefined Variable '%s'.\n", identifier->lineno, identifier->value);
    }
    return;
  } else if (find_struc(identifier)) {
    sematic_err("Error type 3 at Line %d: Conflict with Struct Definition '%s'.\n", identifier->lineno, identifier->value);
    return;
  }
  if (varlist_head == NULL) {
    varlist_head = (var_t *)malloc(sizeof(var_t));
    varlist_tail = varlist_head;
  }
  var_t *variable = (var_t *)malloc(sizeof(var_t));

  variable->is_in_struct = false;
  variable->struc_belong = NULL;
  if (is_in_struct > 0) {
    variable->is_in_struct = true;
    variable->struc_belong = current_struc;
  }
  variable->type = Specifier(specifier);
  variable->type.array_dim = array_dim;
  variable->name = identifier->value;
  variable->next = NULL;
  variable->lineno = identifier->lineno;

  varlist_tail->next = variable;
  varlist_tail = variable;
}

var_t *find_var(syntax_node_t *identifier) {
  if (varlist_head == NULL) {
    return NULL;
  }
  var_t *temp = varlist_head->next;
  while (temp != NULL) {
    if (strcmp(temp->name, identifier->value) == 0) {
      return temp;
    }
    temp = temp->next;
  }
  return NULL;
}

var_t *find_var_by_struct(syntax_node_t *identifier, struc_t *struc) {
  if (varlist_head == NULL) {
    return NULL;
  }
  var_t *temp = varlist_head->next;
  while (temp != NULL) {
    if (strcmp(temp->name, identifier->value) == 0 && temp->is_in_struct && temp->struc_belong == struc) {
      return temp;
    }
    temp = temp->next;
  }
  return NULL;
}

bool check_assign_left(syntax_node_t *node) {
  if (node->num_childs == 1 && strcmp(node->child->name, "ID") == 0) {
    return true;
  }
  if (
    node->num_childs == 3
    && strcmp(node->child->name, "Exp") == 0
    && strcmp(node->child->next->name, "DOT") == 0
    && strcmp(node->child->next->next->name, "ID") == 0
  ) {
    return true;
  }
  if (
    node->num_childs == 4
    && strcmp(node->child->name, "Exp") == 0
    && strcmp(node->child->next->name, "LB") == 0
    && strcmp(node->child->next->next->name, "Exp") == 0
    && strcmp(node->child->next->next->next->name, "RB") == 0
  ) {
    return true;
  }
  return false;
}

void get_func_params(func_t *function, syntax_node_t *varlist, bool is_def) {
  if (varlist == NULL) {
    return;
  }
  syntax_node_t *temp = varlist->child;
  while (temp != NULL) {
    if (strcmp(temp->name, "ParamDec") == 0) {
      if (function->params_head == NULL) {
        function->params_head = (param_t *)malloc(sizeof(param_t));
        function->params_tail = function->params_head;
      }
      function->param_num++;
      function->params_tail->next = (param_t *)malloc(sizeof(param_t));
      function->params_tail = function->params_tail->next;
      function->params_tail->next = NULL;
      function->params_tail->type = Specifier(temp->child);
      syntax_node_t *vardec = temp->child->next;
      function->params_tail->type.array_dim = 0;
      while (vardec->num_childs > 1) {
        function->params_tail->type.array_dim += 1;
        vardec = vardec->child;
      }
      if (is_def) {
        new_var(temp->child, vardec->child, function->params_tail->type.array_dim);
      }
    }
    if (strcmp(temp->name, "VarList") == 0) {
      temp = temp->child;
    } else {
      temp = temp->next;
    }
  }
}

bool same_params(func_t *func1, func_t *func2) {
  if (func1->param_num != func2->param_num) {
    return false;
  }
  if (func1->param_num == 0) {
    return true;
  }
  param_t *temp1 = func1->params_head->next;
  param_t *temp2 = func2->params_head->next;
  while (temp1 != NULL) {
    if (!type_equal(temp1->type, temp2->type)) {
      return false;
    }
    temp1 = temp1->next;
    temp2 = temp2->next;
  }
  return true;
}

void new_func(syntax_node_t *specifier, syntax_node_t *identifier, syntax_node_t *varlist, bool is_def) {
  func_t *function = (func_t *)malloc(sizeof(func_t));
  function->name = identifier->value;
  function->param_num = 0;
  function->return_type = Specifier(specifier);
  function->is_defined = is_def;
  function->next = NULL;
  function->params_head = function->params_tail = NULL;
  function->lineno = identifier->lineno;
  func_t *found = find_func(identifier);
  if (found != NULL) {
    if (is_def && found->is_defined) {
      sematic_err("Error type 4 at Line %d: Fuck! You have just defined the function %s!\n", identifier->lineno, identifier->value);
      found->name = function->name;
      found->param_num = function->param_num;
      found->return_type = function->return_type;
      found->is_defined = is_def;
      found->next = function->next;
      found->params_head = found->params_tail = NULL;
      found->lineno = function->lineno;
      if (varlist != NULL) {
        get_func_params(found, varlist, is_def);
      }
      return;
    }
    if (
      !type_equal(function->return_type, found->return_type)
    ) {
      sematic_err("Error type 19 at Line %d: Fuck! You have conflict in declaration of %s!\n", identifier->lineno, identifier->value);
      return;
    }
  }
  if (varlist != NULL) {
    get_func_params(function, varlist, is_def);
  }

  if (found != NULL) {
    if (
      !same_params(function, found)
    ) {
      sematic_err("Error type 19 at Line %d: Fuck! You have conflict in declaration of %s!\n", identifier->lineno, identifier->value);
      return;
    }
    if (is_def) {
      found->is_defined = true;
    }
    found->lineno = function->lineno;
    free(function);
    return;
  }

  if (funclist_head == NULL) {
    funclist_head = (func_t *)malloc(sizeof(func_t));
    funclist_tail = funclist_head;
  }
  funclist_tail->next = function;
  funclist_tail = function;
}

func_t *find_func(syntax_node_t *node) {
  if (funclist_head == NULL) {
    return NULL;
  }
  func_t *temp = funclist_head->next;
  while (temp != NULL && temp->name != NULL) {
    if (strcmp(temp->name, node->value) == 0) {
      return temp;
    }
    temp = temp->next;
  }
  return NULL;
}

void new_struc(syntax_node_t *identifier) {
  struc_t *found_struc = find_struc(identifier);
  if ((found_struc != NULL && found_struc->lineno != identifier->lineno) || find_var(identifier) != NULL) {
    sematic_err("Error type 16 at Line %d: Fuck! You have already defined %s!\n", identifier->lineno, identifier->value);
    return;
  }
  if (found_struc != NULL && found_struc->lineno == identifier->lineno) {
    return;
  }
  if (struclist_head == NULL) {
    struclist_head = (struc_t *)malloc(sizeof(struc_t));
    struclist_tail = struclist_head;
  }
  struc_t *structure = (struc_t *)malloc(sizeof(struc_t));
  struclist_tail->next = structure;
  struclist_tail = structure;
  structure->lineno = identifier->lineno;
  structure->name = identifier->value;
  structure->is_in_struct = is_in_struct;
  structure->struc_belong = current_struc;
  structure->next = NULL;
}

struc_t *find_struc(syntax_node_t *identifier) {
  if (struclist_head == NULL) {
    DPRINTF("Find no struct %s\n",identifier->value);
    return NULL;
  }
  struc_t *temp = struclist_head->next;
  while (temp != NULL && temp->name != NULL) {
    if (strcmp(temp->name, identifier->value) == 0) {
      DPRINTF("Find Struct %s\n",temp->name);
      return temp;
    }
    temp = temp->next;
  }
  DPRINTF("Find no struct %s\n",identifier->value);
  return NULL;
}

struc_t *find_struc_by_name(char *name) {
  if (struclist_head == NULL) {
    DPRINTF("Find no struct %s\n",name);
    return NULL;
  }
  struc_t *temp = struclist_head->next;
  while (temp != NULL && temp->name != NULL) {
    if (strcmp(temp->name, name) == 0) {
      DPRINTF("Find Struct %s\n",temp->name);
      return temp;
    }
    temp = temp->next;
  }
  DPRINTF("Find no struct %s\n",name);
  return NULL;
}

void Program(syntax_node_t* program) { DPRINTF("Scanning %s\n",program->name);
  syntax_node_t* __extdeflist = program->child;
  ExtDefList(__extdeflist);
  if (funclist_head != NULL) {
    func_t *temp = funclist_head->next;
    while (temp != NULL) {
      if (!temp->is_defined) {
        sematic_err("Error type 18 at Line %d: Fuck! You have not implement the function %s!\n", temp->lineno, temp->name);
      }
      temp = temp->next;
    }
  }
}

void ExtDefList(syntax_node_t* extdeflist) { DPRINTF("Scanning %s\n",extdeflist->name);
  syntax_node_t* __extdef = extdeflist->child;
  syntax_node_t* __extdeflist = __extdef->next;
  ExtDef(__extdef);
  if (__extdeflist != NULL) {
    ExtDefList(__extdeflist);
  }
}

void ExtDef(syntax_node_t* extdef) { DPRINTF("Scanning %s\n",extdef->name);
  if (
    extdef->num_childs == 3
    && strcmp(extdef->child->name, "Specifier") == 0
    && strcmp(extdef->child->next->name, "ExtDecList") == 0
    && strcmp(extdef->child->next->next->name, "SEMI") == 0
  ) {
    syntax_node_t* __specifier = extdef->child;
    syntax_node_t* __extdeclist = __specifier->next;
    Specifier(__specifier);
    ExtDecList(__extdeclist, __specifier);
  } else if (
    extdef->num_childs == 2
    && strcmp(extdef->child->name, "Specifier") == 0
    && strcmp(extdef->child->next->name, "SEMI") == 0
  ) {
    syntax_node_t* __specifier = extdef->child;
    Specifier(__specifier);
  } else if (
    extdef->num_childs == 3
    && strcmp(extdef->child->name, "Specifier") == 0
    && strcmp(extdef->child->next->name, "FunDec") == 0
    && strcmp(extdef->child->next->next->name, "CompSt") == 0
  ) {
    syntax_node_t* __specifier = extdef->child;
    syntax_node_t* __fundec = __specifier->next;
    syntax_node_t* __compst = __fundec->next;
    FunDef(__fundec, __specifier, __compst);
  } else if (
    extdef->num_childs == 3
    && strcmp(extdef->child->name, "Specifier") == 0
    && strcmp(extdef->child->next->name, "FunDec") == 0
    && strcmp(extdef->child->next->next->name, "SEMI") == 0
  ) {
    syntax_node_t* __specifier = extdef->child;
    syntax_node_t* __fundec = __specifier->next;
    FunDec(__fundec, __specifier);
  }
}

void ExtDecList(syntax_node_t *extdeclist, syntax_node_t* specifier) { DPRINTF("Scanning %s\n",extdeclist->name);
  if (
    extdeclist->num_childs == 1
  ) {
    syntax_node_t* __vardec = extdeclist->child;
    VarDec(__vardec, specifier);
  } else if (
    extdeclist->num_childs == 3
  ) {
    syntax_node_t* __vardec = extdeclist->child;
    syntax_node_t* __extdeclist = __vardec->next->next;
    VarDec(__vardec, specifier);
    ExtDecList(__extdeclist, specifier);
  }
}

type_t Specifier(syntax_node_t *specifier) { DPRINTF("Scanning %s\n", specifier->child->name);
  type_t type;
  type.array_dim = 0;
  type.struct_type = NULL;
  type.type = NULL;
  if (
    specifier->child->num_childs == 5
    && strcmp(specifier->child->name, "StructSpecifier") == 0
  ) {
    is_in_struct += 1;
    struc_t* last_struc=current_struc;
    current_struc = NULL;
    if (strcmp(specifier->child->child->next->name, "LC") == 0) {
      static int anonymous_counter = 0;
      anonymous_counter += 1;
      syntax_node_t *optTag = (syntax_node_t *)malloc(sizeof(syntax_node_t));
      optTag->num_childs = 1;
      optTag->child = (syntax_node_t *)malloc(sizeof(syntax_node_t));
      optTag->name = (char *)malloc(sizeof(char) * 8);
      sprintf(optTag->name, "OptTag");
      optTag->child->name = (char *)malloc(sizeof(char) * 4);
      sprintf(optTag->child->name, "ID");
      optTag->child->value = (char *)malloc(sizeof(char) * 20);
      sprintf(optTag->child->value, "Anonymous%d", anonymous_counter);
      optTag->lineno = specifier->lineno;
      optTag->child->lineno = specifier->lineno;
      optTag->next = specifier->child->child->next;
      specifier->child->child->next = optTag;
    }
    if (
      specifier->child->child->next->num_childs == 1
      && strcmp(specifier->child->child->next->child->name, "ID") == 0
    ) {
      new_struc(specifier->child->child->next->child);
      current_struc = struclist_tail;
      type.struct_type = find_struc(specifier->child->child->next->child);
    }
    syntax_node_t *temp = specifier->child->child;
    while (temp->next != NULL) {
      if (strcmp(temp->name, "DefList") == 0) {
        DefList(temp);
        break;
      }
      temp = temp->next;
    }
    current_struc = last_struc;
    is_in_struct -= 1;
  }
  if (
    specifier->child->num_childs == 2
    && strcmp(specifier->child->name, "StructSpecifier") == 0
  ) {
    struc_t *found = find_struc(specifier->child->child->next->child);
    if (found == NULL) {
      sematic_err("Error type 17 at Line %d: Undefined structure \"%s\".\n", specifier->lineno, specifier->child->child->next->child->value);
    }
    type.struct_type = found;
  }
  if (strcmp(specifier->child->name, "StructSpecifier") == 0) {
    return type;
  }
  type.type = specifier->child->value;
  return type;
}

type_t VarDec(syntax_node_t *vardec, syntax_node_t* specifier) { DPRINTF("Scanning %s\n", vardec->name);
  int array_dim = 0;
  syntax_node_t* __id = vardec;
  while (__id->num_childs > 1) {
    array_dim++;
    __id = __id->child;
  }
  __id = __id->child;
  new_var(specifier, __id, array_dim);
  return varlist_tail->type;
}

void FunDec(syntax_node_t* fundec, syntax_node_t* specifier) { DPRINTF("Scanning %s\n",fundec->name);
  syntax_node_t *__id = fundec->child;
  if (fundec->num_childs == 4) {
    syntax_node_t *__varlist = __id->next->next;
    new_func(specifier, __id, __varlist, false);
  } else {
    new_func(specifier, __id, NULL, false);
  }
}

void FunDef(syntax_node_t *fundec, syntax_node_t* specifier, syntax_node_t* compst) { DPRINTF("Scanning %s\n",fundec->name);
  if (
    // ID LP VarList RP
    fundec->num_childs == 4
  ) {
    syntax_node_t* __id = fundec->child;
    syntax_node_t* __varlist = __id->next->next;
    func_t *found = find_func(__id);
    new_func(specifier, __id, __varlist, true);
  } else if (
    // ID LP RP
    fundec->num_childs == 3
  ) {
    syntax_node_t* __id = fundec->child;
    new_func(specifier, __id, NULL, true);
  }
  is_in_func += 1;
  func_t *last_current_func = current_func;
  current_func = funclist_tail;
  CompSt(compst);
  current_func = last_current_func;
  is_in_func -= 1;
}
// VarList and ParamDec is handled by new_func().

void CompSt(syntax_node_t* compst) { DPRINTF("Scanning %s\n",compst->name);
  if (
    // LC DefList StmtList RC
    compst->num_childs == 4
  ) {
    syntax_node_t *temp = compst->child->next;
    while (strcmp(temp->name, "RC") != 0) {
      if (strcmp(temp->name, "DefList") == 0) {
        DefList(temp);
      } else if (strcmp(temp->name, "StmtList") == 0) {
        StmtList(temp);
      }
      temp = temp->next;
    }
  }
}

void StmtList(syntax_node_t* stmtlist) { DPRINTF("Scanning %s\n",stmtlist->name);
  if (
    // Stmt StmtList
    stmtlist->num_childs == 2
  ) {
    syntax_node_t* __stmt = stmtlist->child;
    syntax_node_t* __stmtlist = __stmt->next;
    Stmt(__stmt);
    if (__stmtlist != NULL) {
      StmtList(__stmtlist);
    }
  }
}

void Stmt(syntax_node_t* stmt) { DPRINTF("Scanning %s\n",stmt->name);
  if (
    // Exp SEMI
    stmt->num_childs == 2
    && strcmp(stmt->child->name, "Exp") == 0
    && strcmp(stmt->child->next->name, "SEMI") == 0
  ) {
    syntax_node_t* __exp = stmt->child;
    Exp(__exp);
  } else if (
    // CompSt
    stmt->num_childs == 1
    && strcmp(stmt->child->name, "CompSt") == 0
  ) {
    syntax_node_t* __compst = stmt->child;
    CompSt(__compst);
  } else if (
    // RETURN Exp SEMI
    stmt->num_childs == 3
    && strcmp(stmt->child->name, "RETURN") == 0
    && strcmp(stmt->child->next->name, "Exp") == 0
    && strcmp(stmt->child->next->next->name, "SEMI") == 0
  ) {
    exp_t exp_type = Exp(stmt->child->next);
    if (!type_equal(exp_type.type, current_func->return_type)) {
      sematic_err("Error type 8 at Line %d: Type mismatched for return of function '%s'.\n", stmt->lineno, current_func->name);
      return;
    }
  } else if (
    // IF LP Exp RP Stmt
    stmt->num_childs == 5
    && strcmp(stmt->child->name, "IF") == 0
    && strcmp(stmt->child->next->name, "LP") == 0
    && strcmp(stmt->child->next->next->name, "Exp") == 0
    && strcmp(stmt->child->next->next->next->name, "RP") == 0
    && strcmp(stmt->child->next->next->next->next->name, "Stmt") == 0
  ) {
    Exp(stmt->child->next->next);
    Stmt(stmt->child->next->next->next->next);
  } else if (
    // IF LP Exp RP Stmt ELSE Stmt
    stmt->num_childs == 7
    && strcmp(stmt->child->name, "IF") == 0
    && strcmp(stmt->child->next->name, "LP") == 0
    && strcmp(stmt->child->next->next->name, "Exp") == 0
    && strcmp(stmt->child->next->next->next->name, "RP") == 0
    && strcmp(stmt->child->next->next->next->next->name, "Stmt") == 0
    && strcmp(stmt->child->next->next->next->next->next->name, "ELSE") == 0
    && strcmp(stmt->child->next->next->next->next->next->next->name, "Stmt") == 0
  ) {
    Exp(stmt->child->next->next);
    Stmt(stmt->child->next->next->next->next);
    Stmt(stmt->child->next->next->next->next->next->next);
  } else if (
    // WHILE LP Exp RP Stmt
    stmt->num_childs == 5
    && strcmp(stmt->child->name, "WHILE") == 0
    && strcmp(stmt->child->next->name, "LP") == 0
    && strcmp(stmt->child->next->next->name, "Exp") == 0
    && strcmp(stmt->child->next->next->next->name, "RP") == 0
    && strcmp(stmt->child->next->next->next->next->name, "Stmt") == 0
  ) {
    Exp(stmt->child->next->next);
    Stmt(stmt->child->next->next->next->next);
  }
}

void DefList(syntax_node_t* deflist) { DPRINTF("Scanning %s\n",deflist->name);
  if (
    // Def DefList
    deflist->num_childs == 2
  ) {
    syntax_node_t* __def = deflist->child;
    syntax_node_t* __deflist = __def->next;
    Def(__def);
    if (__deflist != NULL) {
      DefList(__deflist);
    }
  }
}

void Def(syntax_node_t* def) { DPRINTF("Scanning %s\n",def->name);
  if (
    // Specifier DecList SEMI
    def->num_childs == 3
  ) {
    syntax_node_t* __specifier = def->child;
    syntax_node_t* __declist = __specifier->next;
    DecList(__declist, __specifier);
  }
}

void DecList(syntax_node_t* declist, syntax_node_t* specifier) { DPRINTF("Scanning %s\n",declist->name);
  if (
    // Dec
    declist->num_childs == 1
  ) {
    syntax_node_t* __dec = declist->child;
    Dec(__dec, specifier);
  } else if (
    // Dec COMMA DecList
    declist->num_childs == 3
  ) {
    syntax_node_t* __dec = declist->child;
    syntax_node_t* __declist = __dec->next->next;
    Dec(__dec, specifier);
    DecList(__declist, specifier);
  }
}

void Dec(syntax_node_t* dec, syntax_node_t* specifier) { DPRINTF("Scanning %s\n",dec->name);
  if (
    // VarDec
    dec->num_childs == 1
  ) {
    syntax_node_t* __vardec = dec->child;
    VarDec(__vardec, specifier);
  } else if (
    // VarDec ASSIGNOP Exp
    dec->num_childs == 3
  ) {
    syntax_node_t* __vardec = dec->child;
    syntax_node_t* __exp = __vardec->next->next;
    type_t vardec_type = VarDec(__vardec, specifier);
    type_t exp_type = Exp(__exp).type;
    if (is_in_struct > 0) {
      sematic_err("Error type 15 at Line %d: Fuck! You assigned a value to a struct member!\n", dec->lineno, "");
      return;
    }
    if (!type_equal(vardec_type, exp_type)) {
      sematic_err("Error type 2 at Line %d: Fuck! You assigned a value of invalid type!\n", dec->lineno, "");
      return;
    }
  }
}

exp_t Exp(syntax_node_t* exp) { DPRINTF("Scanning %s\n", exp->name);
  exp_t type;
  type.is_left = false;
  type.type.array_dim = 0;
  type.type.type = NULL;
  type.type.struct_type = NULL;

  if (
    exp->num_childs == 1
    && strcmp(exp->child->name, "ID") == 0
  ) {
    // ID
    var_t *found_var = find_var(exp->child);
    struc_t *found_struc = find_struc(exp->child);
    if (found_var == NULL && found_struc == NULL) {
      sematic_err("Error type 1 at Line %d: Fuck! You haven't defined '%s'!\n", exp->lineno, exp->child->value);
      return type;
    }
    if (found_var != NULL) {
      type.type = found_var->type;
    } else {
      type.type.struct_type = found_struc;
    }
    type.is_left = true;
    return type;
  }
  if (
    exp->num_childs == 1
    && (
      strcmp(exp->child->name, "INT") == 0
      || strcmp(exp->child->name, "FLOAT") == 0
    )
  ) {
    // INT or FLOAT
    type.is_left = false;
    type.type.type = strcmp(exp->child->name, "INT") == 0 ? "int" : "float";
    return type;
  }
  if (
    exp->num_childs == 3
    && strcmp(exp->child->name, "Exp") == 0
    && strcmp(exp->child->next->name, "DOT") == 0
    && strcmp(exp->child->next->next->name, "ID") == 0
  ) {
    // Exp DOT ID
    syntax_node_t* __exp = exp->child;
    syntax_node_t* __id = __exp->next->next;
    exp_t tmp = Exp(__exp);
    if (tmp.type.struct_type == NULL || tmp.type.array_dim > 0) {
      sematic_err("Error type 13 at Line %d: Fuck! You are trying to access a non-struct type!\n", exp->lineno, "");
      return type;
    }
    var_t *found_var = find_var_by_struct(__id, tmp.type.struct_type);
    struc_t *found_struc = find_struc_by_name(tmp.type.struct_type->name);
    if (found_var == NULL || found_struc == NULL) {
      sematic_err("Error type 14 at Line %d: Fuck! You are trying to access a non-exist member!\n", exp->lineno, "");
      return type;
    }
    if (found_var) {
      type.type = found_var->type;
    } else {
      type.type.struct_type = found_struc;
    }
    type.is_left = true;
    return type;
  }
  if (
    exp->num_childs == 4
    && strcmp(exp->child->name, "Exp") == 0
    && strcmp(exp->child->next->name, "LB") == 0
    && strcmp(exp->child->next->next->name, "Exp") == 0
    && strcmp(exp->child->next->next->next->name, "RB") == 0
  ) {
    // Exp LB Exp RB
    syntax_node_t *__exp = exp->child;
    syntax_node_t *__exp_indent = exp->child->next->next;
    exp_t tmp = Exp(__exp);
    if (tmp.type.array_dim == 0) {
      sematic_err("Error type 10 at Line %d: Fuck! You are trying to access a non-array type!\n", exp->lineno, "");
      return type;
    }
    exp_t tmp_indent = Exp(__exp_indent);
    if (tmp_indent.type.type == NULL || strcmp(tmp_indent.type.type, "int") != 0) {
      sematic_err("Error type 12 at Line %d: Fuck! You are trying to access an array with a non-INT index!\n", exp->lineno, "");
      return type;
    }
    type.type = tmp.type;
    type.type.array_dim -= 1;
    type.is_left = true;
    return type;
  }
  if (
    (
      exp->num_childs == 3
      && strcmp(exp->child->name, "ID") == 0
      && strcmp(exp->child->next->name, "LP") == 0
      && strcmp(exp->child->next->next->name, "RP") == 0
    ) || (
      exp->num_childs == 4
      && strcmp(exp->child->name, "ID") == 0
      && strcmp(exp->child->next->name, "LP") == 0
      && strcmp(exp->child->next->next->name, "Args") == 0
      && strcmp(exp->child->next->next->next->name, "RP") == 0
    )
  ) {
    // ID LP RP or ID LP Args RP
    var_t *found_var = find_var(exp->child);
    struc_t *found_struc = find_struc(exp->child);
    func_t *found_func = find_func(exp->child);
    if (found_var || found_struc) {
      sematic_err("Error type 11 at Line %d: Fuck! You are trying to call a non-function!\n", exp->lineno, "");
      return type;
    }
    if (found_func == NULL) {
      sematic_err("Error type 2 at Line %d: Fuck! You are trying to call a non-exist function!\n", exp->lineno, "");
      return type;
    }
    if (!Args(found_func, exp->child->next->next)) {
      sematic_err("Error type 9 at Line %d: Fuck! You are trying to call a function with wrong number of parameters!\n", exp->lineno, "");
      return type;
    }
    type.type = found_func->return_type;
    type.is_left = false;
    return type;
  }
  if (
    (
      exp->num_childs == 2
      && strcmp(exp->child->name, "NOT") == 0
      && strcmp(exp->child->next->name, "Exp") == 0
    ) || (
      exp->num_childs == 2
      && strcmp(exp->child->name, "MINUS") == 0
      && strcmp(exp->child->next->name, "Exp") == 0
    ) || (
      exp->num_childs == 3
      && strcmp(exp->child->name, "LP") == 0
      && strcmp(exp->child->next->name, "Exp") == 0
      && strcmp(exp->child->next->next->name, "RP") == 0
    )
  ) {
    // Remain the same type
    return Exp(exp->child->next);
  }
  if (
    exp->num_childs == 3
    && strcmp(exp->child->name, "Exp") == 0
    && (
      strcmp(exp->child->next->name, "PLUS") == 0
      || strcmp(exp->child->next->name, "MINUS") == 0
      || strcmp(exp->child->next->name, "STAR") == 0
      || strcmp(exp->child->next->name, "DIV") == 0
      || strcmp(exp->child->next->name, "AND") == 0
      || strcmp(exp->child->next->name, "OR") == 0
      || strcmp(exp->child->next->name, "RELOP") == 0
    )
    && strcmp(exp->child->next->next->name, "Exp") == 0
  ) {
    exp_t exp_lhs = Exp(exp->child);
    exp_t exp_rhs = Exp(exp->child->next->next);
    if (!type_equal(exp_lhs.type, exp_rhs.type)) {
      sematic_err("Error type 7 at Line %d: Fuck! You are trying to use different types in the same expression!\n", exp->lineno, "");
      return type;
    }
    if (strcmp(exp->child->next->name, "RELOP") == 0 && strcmp(exp_lhs.type.type, "int") != 0) {
      sematic_err("Error type 8 at Line %d: Fuck! You are trying to use non-int types in relational expression!\n", exp->lineno, "");
      return type;
    }
    type.type = exp_lhs.type;
    type.is_left = false;
    return type;
  }
  if (
    exp->num_childs == 3
    && strcmp(exp->child->name, "Exp") == 0
    && strcmp(exp->child->next->name, "ASSIGNOP") == 0
    && strcmp(exp->child->next->next->name, "Exp") == 0
  ) {
    exp_t exp_lhs = Exp(exp->child);
    exp_t exp_rhs = Exp(exp->child->next->next);
    if (!type_equal(exp_lhs.type, exp_rhs.type)) {
      sematic_err("Error type 5 at Line %d: Fuck! You are trying to use different types in assignment!\n", exp->lineno, "");
      return type;
    }
    if (!exp_lhs.is_left) {
      sematic_err("Error type 6 at Line %d: Fuck! You are trying to assign to a non-left value!\n", exp->lineno, "");
      return type;
    }
    type.type = exp_lhs.type;
    type.is_left = false;
    return type;
  }
  return type;
}

bool Args(func_t *func, syntax_node_t *args) { DPRINTF("Scanning %s\n", args->name);
  // No params
  if (strcmp(args->name, "Args") != 0) {
    if (func->param_num == 0) {
      return true;
    }
    return false;
  }
  if (func->param_num == 0) {
    return false;
  }

  int args_count = 0;
  param_t *temp_head, *temp_tail;
  temp_head = temp_tail = (param_t *)malloc(sizeof(param_t));
  temp_head->next = NULL;

  // Find arg types
  syntax_node_t *tmp = args;
  while (tmp != NULL) {
    args_count += 1;
    param_t *p = (param_t *)malloc(sizeof(param_t));
    p->type = Exp(tmp->child).type;
    p->next = NULL;
    temp_tail->next = p;
    temp_tail = p;
    if (tmp->num_childs == 3) {
      tmp = tmp->child->next->next;
    } else {
      tmp = NULL;
    }
  }

  // Compare args and params
  if (args_count != func->param_num) {
    return false;
  }
  param_t *func_temp = func->params_head->next;
  param_t *args_temp = temp_head->next;
  while (func_temp != NULL && args_temp != NULL) {

    if (!type_equal(func_temp->type, args_temp->type)) {
      return false;
    }
    func_temp = func_temp->next;
    args_temp = args_temp->next;
  }

  // Free temp list
  param_t *temp = temp_head;
  while (temp != NULL) {
    param_t *p = temp;
    temp = temp->next;
    free(p);
  }
  return true;
}
