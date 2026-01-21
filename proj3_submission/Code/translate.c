#include "translate.h"

string_t *new_label() {
  static int label_id = 0;
  label_id += 1;
  string_t *str = string_new(20);
  sprintf(str->head->text, "label%d", label_id);
  return str;
}

string_t *new_temp() {
  static int temp_id = 0;
  temp_id += 1;
  string_t *str = string_new(16);
  sprintf(str->head->text, "t%d", temp_id);
  return str;
}

string_t *intermediate_int(int value) {
  string_t *result = string_new(12);
  sprintf(result->head->text, "#%d", value);
  return result;
}

string_t *intermediate_float(float value) {
  string_t *result = string_new(12);
  sprintf(result->head->text, "#%f", value);
  return result;
}

string_t *label(string_t *name) {
  return string_join(
    3,
    string_literal("LABEL "),
    string_copy(name),
    string_literal(" :\n")
  );
}

string_t *function(string_t *name) {
  return string_join(
    3,
    string_literal("FUNCTION "),
    string_copy(name),
    string_literal(" :\n")
  );
}

string_t *assign(string_t *left, string_t *right) {
  return string_join(
    4,
    string_copy(left),
    string_literal(" := "),
    string_copy(right),
    string_literal("\n")
  );
}

string_t *operate(string_t *left, string_t *op, string_t *right) {
  return string_join(
    3,
    string_copy(left),
    string_copy(op),
    string_copy(right)
  );
}

string_t *from_addr(string_t *name) {
  return string_append(string_literal("*"), string_copy(name));
}

string_t *to_addr(string_t *name) {
  return string_append(string_literal("&"), string_copy(name));
}

string_t *goto_label(string_t *label) {
  return string_join(
    3,
    string_literal("GOTO "),
    string_copy(label),
    string_literal("\n")
  );
}

string_t *if_goto(string_t *cond, string_t *label) {
  return string_join(
    5,
    string_literal("IF "),
    string_copy(cond),
    string_literal(" GOTO "),
    string_copy(label),
    string_literal("\n")
  );
}

string_t *return_value(string_t *value) {
  return string_join(
    3,
    string_literal("RETURN "),
    string_copy(value),
    string_literal("\n")
  );
}

string_t *alloc(string_t *name, int size) {
  string_t *str_size = string_new(12);
  sprintf(str_size->head->text, " %d", size);
  return string_join(
    4,
    string_literal("DEC "),
    string_copy(name),
    str_size,
    string_literal("\n")
  );
}

string_t *arg(string_t *value) {
  return string_join(
    3,
    string_literal("ARG "),
    string_copy(value),
    string_literal("\n")
  );
}

string_t *call(string_t *name) {
  return string_append(string_literal("CALL "), string_copy(name));
}

string_t *params(ctx_paramlist_t *paramlist) {
  if (paramlist == NULL) {
    return string_literal("");
  }
  ctx_param_t *temp = paramlist->head;
  string_t *result = string_literal("");
  while (temp != NULL) {
    result = string_append(param(temp->name), result);
    temp = temp->next;
  }
  return result;
}

string_t *param(string_t *name) {
  return string_join(3, string_literal("PARAM "), string_copy(name), string_literal("\n"));
}

string_t *read(string_t *name) {
  return string_join(3, string_literal("READ "), string_copy(name), string_literal("\n"));
}

string_t *write(string_t *name) {
  return string_join(3, string_literal("WRITE "), string_copy(name), string_literal("\n"));
}

void translate_Program(FILE *out_stream, syntax_node_t *program) {
  DEBUG("Begin Program at line %d.\n", program->lineno);
  context_t *context = ctx_create();
  string_t *extdeflist = translate_ExtDefList(context, program->child);
  string_print(out_stream, extdeflist);
  fflush(out_stream);
  ctx_func_t *temp = context->funclist->head;
  while (temp != NULL) {
    if (!temp->is_defined) {
      ctx_sematic_err("Error type 18 at Line %d: Fuck! You have not implement the function %s!\n", temp->lineno, temp->name);
    }
    temp = temp->next;
  }
  ctx_destroy(context);
  DEBUG("End Program.\n");
}

string_t *translate_ExtDefList(context_t *context, syntax_node_t *extdeflist) {
  DEBUG("Begin ExtDefList at line %d.\n", extdeflist->lineno);
  string_t *extdef = translate_ExtDef(context, extdeflist->child);
  string_t *extdeflist_ = extdeflist->child->next == NULL ? string_literal("") : translate_ExtDefList(context, extdeflist->child->next);
  DEBUG("End ExtDefList at line %d.\n", extdeflist->lineno);
  return string_append(extdef, extdeflist_);
}

string_t *translate_ExtDef(context_t *context, syntax_node_t *extdef) {
  DEBUG("Begin ExtDef at line %d.\n", extdef->lineno);
  if (
    extdef->num_childs == 3
    && strcmp(extdef->child->name, "Specifier") == 0
    && strcmp(extdef->child->next->name, "ExtDecList") == 0
    && strcmp(extdef->child->next->next->name, "SEMI") == 0
  ) {
    translate_Specifier(context, extdef->child);
    return translate_ExtDecList(context, extdef->child->next);
  }
  if (
    extdef->num_childs == 2
    && strcmp(extdef->child->name, "Specifier") == 0
    && strcmp(extdef->child->next->name, "SEMI") == 0
  ) {
    translate_Specifier(context, extdef->child);
    return string_literal("");
  }
  if (
    extdef->num_childs == 3
    && strcmp(extdef->child->name, "Specifier") == 0
    && strcmp(extdef->child->next->name, "FunDec") == 0
    && strcmp(extdef->child->next->next->name, "CompSt") == 0
  ) {
    translate_Specifier(context, extdef->child);
    string_t *temp = translate_FunDef(context, extdef->child->next, extdef->child->next->next);
    return temp;
  }
  if (
    extdef->num_childs == 3
    && strcmp(extdef->child->name, "Specifier") == 0
    && strcmp(extdef->child->next->name, "FunDec") == 0
    && strcmp(extdef->child->next->next->name, "SEMI") == 0
  ) {
    translate_Specifier(context, extdef->child);
    return translate_FunDec(context, extdef->child->next);
  }
  return string_literal("");
}

string_t *translate_ExtDecList(context_t *context, syntax_node_t *extdeclist) {
  DEBUG("Begin ExtDecList at line %d.\n", extdeclist->lineno);
  if (
    extdeclist->num_childs == 1
    && strcmp(extdeclist->child->name, "VarDec") == 0
  ) {
    return translate_VarDec(context, extdeclist->child);
  }
  if (
    extdeclist->num_childs == 3
    && strcmp(extdeclist->child->name, "VarDec") == 0
    && strcmp(extdeclist->child->next->name, "COMMA") == 0
    && strcmp(extdeclist->child->next->next->name, "ExtDecList") == 0
  ) {
    return string_append(
      translate_VarDec(context, extdeclist->child),
      translate_ExtDecList(context, extdeclist->child->next->next)
    );
  }
  return string_literal("");
}

void translate_Specifier(context_t *context, syntax_node_t *specifier) {
  DEBUG("Begin Specifier at line %d.\n", specifier->lineno);
  ctx_type_t type;
  type.array_dim = 0;
  type.is_struct = false;
  type.struct_type = NULL;
  type.type_name = NULL;
  if (
    specifier->num_childs == 1
    && strcmp(specifier->child->name, "TYPE") == 0
  ) {
    type.type_name = specifier->child->value;
    context->cur_type = type;
  }
  if (
    specifier->num_childs == 1
    && strcmp(specifier->child->name, "StructSpecifier") == 0
  ) {
    translate_StructSpecifier(context, specifier->child);
  }
}

void translate_StructSpecifier(context_t *context, syntax_node_t *structspecifier) {
  DEBUG("Begin StructSpecifier at line %d.\n", structspecifier->lineno);
  ctx_type_t type;
  type.array_dim = 0;
  type.is_struct = true;
  type.struct_type = NULL;
  type.type_name = NULL;
  if (
    structspecifier->num_childs == 2
    && strcmp(structspecifier->child->name, "STRUCT") == 0
    && strcmp(structspecifier->child->next->name, "Tag") == 0
  ) {
    type.struct_type = ctx_find_struct(context, structspecifier->child->next->child->value);
    if (type.struct_type == NULL) {
      ctx_sematic_err("Error type 17 at Line %d: Undefined structure \"%s\".\n", structspecifier->lineno, structspecifier->child->next->child->value);
    }
    context->cur_type = type;
  } else {
    if (strcmp(structspecifier->child->next->name, "LC") == 0) {
      static int anonymous_tag_id = 0;
      anonymous_tag_id += 1;
      syntax_node_t *optTag = (syntax_node_t *)malloc(sizeof(syntax_node_t));
      optTag->num_childs = 1;
      optTag->child = (syntax_node_t *)malloc(sizeof(syntax_node_t));
      optTag->name = (char *)malloc(sizeof(char) * 8);
      sprintf(optTag->name, "OptTag");
      optTag->child->name = (char *)malloc(sizeof(char) * 4);
      sprintf(optTag->child->name, "ID");
      optTag->child->value = (char *)malloc(sizeof(char) * 16);
      sprintf(optTag->child->value, "anonymous_%d", anonymous_tag_id);
      optTag->lineno = structspecifier->lineno;
      optTag->child->lineno = structspecifier->lineno;
      optTag->next = structspecifier->child->next;
      structspecifier->child->next = optTag;
    }
    char *id = structspecifier->child->next->child->value;
    ctx_new_struct(context, id, structspecifier->lineno);
    ctx_structstack_push(context->structstack, ctx_find_struct(context, id));
    syntax_node_t *temp = structspecifier->child;
    while (temp != NULL) {
      if (strcmp(temp->name, "DefList") == 0) {
        translate_DefList(context, temp);
        break;
      }
      temp = temp->next;
    }
    context->cur_type.type_name = NULL;
    context->cur_type.array_dim = 0;
    context->cur_type.is_struct = true;
    context->cur_type.struct_type = ctx_structstack_pop(context->structstack);
  }
}

string_t *translate_VarDec(context_t *context, syntax_node_t *vardec) {
  DEBUG("Begin VarDec at line %d.\n", vardec->lineno);
  int array_dim = 0, cur_dim_count = 1;
  while (vardec->num_childs > 1) {
    array_dim += 1;
    cur_dim_count = atoi(vardec->child->next->next->value);
    vardec = vardec->child;
  }
  vardec = vardec->child;
  ctx_new_var(context, vardec->value, vardec->lineno, array_dim);
  if (context->structstack->top != NULL) {
    ctx_struct_varlist_append(context->structstack->top->struct_type->vars, context->varlist->tail);
  }
  if (array_dim > 0 || context->cur_type.struct_type != NULL) {
    int size = 0;
    if (context->cur_type.type_name != NULL) {
      size = cur_dim_count * 4;
      if (context->structstack->top == NULL) {
        string_t *tempname = string_append(string_literal("array_"), string_literal(vardec->value));
        return string_append(
          alloc(tempname, size),
          assign(string_literal(vardec->value), to_addr(tempname))
        );
      }
    } else {
      size = cur_dim_count * context->cur_type.struct_type->vars->size;
      if (context->structstack->top == NULL) {
        string_t *tempname = string_append(string_literal("array_"), string_literal(vardec->value));
        return array_dim > 0 ? string_append(
          alloc(tempname, size),
          assign(string_literal(vardec->value), to_addr(tempname))
        ) : alloc(string_literal(vardec->value), size);
      } else {
        context->structstack->top->struct_type->vars->size += (cur_dim_count - 1) * context->varlist->tail->type.struct_type->vars->size;
      }
    }
  }
  return string_literal("");
}

string_t *translate_FunDef(context_t *context, syntax_node_t *fundec, syntax_node_t *compst) {
  DEBUG("Begin FunDef at line %d.\n", fundec->lineno);
  ctx_paramlist_t *paramlist = NULL;
  if (
    fundec->num_childs == 4
    && strcmp(fundec->child->name, "ID") == 0
    && strcmp(fundec->child->next->name, "LP") == 0
    && strcmp(fundec->child->next->next->name, "VarList") == 0
    && strcmp(fundec->child->next->next->next->name, "RP") == 0
  ) {
    ctx_type_t return_type = context->cur_type;
    paramlist = ctx_paramlist_create();
    translate_VarList(context, fundec->child->next->next, paramlist, true);
    ctx_new_func(context, fundec->child->value, fundec->lineno, return_type, paramlist, true);
  }
  if (
    fundec->num_childs == 3
    && strcmp(fundec->child->name, "ID") == 0
    && strcmp(fundec->child->next->name, "LP") == 0
    && strcmp(fundec->child->next->next->name, "RP") == 0
  ) {
    ctx_type_t return_type = context->cur_type;
    ctx_new_func(context, fundec->child->value, fundec->lineno, return_type, NULL, true);
  }
  return string_join(
    4,
    function(string_literal(fundec->child->value)),
    params(paramlist),
    translate_CompSt(context, compst),
    string_literal("\n")
  );
}

string_t *translate_FunDec(context_t *context, syntax_node_t *fundec) {
  DEBUG("Begin FunDec at line %d.\n", fundec->lineno);
  if (
    fundec->num_childs == 4
    && strcmp(fundec->child->name, "ID") == 0
    && strcmp(fundec->child->next->name, "LP") == 0
    && strcmp(fundec->child->next->next->name, "VarList") == 0
    && strcmp(fundec->child->next->next->next->name, "RP") == 0
  ) {
    ctx_type_t return_type = context->cur_type;
    ctx_paramlist_t *paramlist = ctx_paramlist_create();
    translate_VarList(context, fundec->child->next->next, paramlist, false);
    ctx_new_func(context, fundec->child->value, fundec->lineno, return_type, paramlist, false);
  }
  if (
    fundec->num_childs == 3
    && strcmp(fundec->child->name, "ID") == 0
    && strcmp(fundec->child->next->name, "LP") == 0
    && strcmp(fundec->child->next->next->name, "RP") == 0
  ) {
    ctx_type_t return_type = context->cur_type;
    ctx_new_func(context, fundec->child->value, fundec->lineno, return_type, NULL, false);
  }
  return string_literal("");
}

void translate_VarList(context_t *context, syntax_node_t *varlist, ctx_paramlist_t *paramlist, bool is_def) {
  DEBUG("Begin VarList at line %d.\n", varlist->lineno);
  ctx_paramlist_append(paramlist, translate_ParamDec(context, varlist->child, is_def));
  if (
    varlist->num_childs == 3
    && strcmp(varlist->child->name, "ParamDec") == 0
    && strcmp(varlist->child->next->name, "COMMA") == 0
    && strcmp(varlist->child->next->next->name, "VarList") == 0
  ) {
    translate_VarList(context, varlist->child->next->next, paramlist, is_def);
  }
}

ctx_param_t *translate_ParamDec(context_t *context, syntax_node_t *paramdec, bool is_def) {
  DEBUG("Begin ParamDec at line %d.\n", paramdec->lineno);
  translate_Specifier(context, paramdec->child);
  ctx_param_t *p = (ctx_param_t *)malloc(sizeof(ctx_param_t));
  syntax_node_t *vardec = paramdec->child->next;
  p->type = context->cur_type;
  p->type.array_dim = 0;
  p->next = NULL;
  while (vardec->num_childs > 1) {
    p->type.array_dim += 1;
    vardec = vardec->child;
  }
  vardec = vardec->child;
  p->name = string_literal(vardec->value);
  if (p->type.array_dim > 0) {
    printf("Cannot translate: Code contains variables of multi-dimensional array type or parameters of array type.\n");
    exit(EXIT_SUCCESS);
  }
  if (is_def) {
    ctx_new_var(context, vardec->value, vardec->lineno, p->type.array_dim);
    context->varlist->tail->is_param = true;
  }
  return p;
}

string_t *translate_CompSt(context_t *context, syntax_node_t *compst) {
  DEBUG("Begin CompSt at line %d.\n", compst->lineno);
  string_t *result = string_literal("");
  syntax_node_t *temp = compst->child;
  while (temp != NULL) {
    if (strcmp(temp->name, "DefList") == 0) {
      result = string_append(result, translate_DefList(context, temp));
    } else if (strcmp(temp->name, "StmtList") == 0) {
      result = string_append(result, translate_StmtList(context, temp));
    }
    temp = temp->next;
  }
  return result;
}

string_t *translate_StmtList(context_t *context, syntax_node_t *stmtlist) {
  DEBUG("Begin StmtList at line %d.\n", stmtlist->lineno);
  string_t *result = string_literal("");
  if (stmtlist == NULL) {
    return result;
  }
  result = string_append(result, translate_Stmt(context, stmtlist->child));
  if (stmtlist->child->next != NULL) {
    result = string_append(result, translate_StmtList(context, stmtlist->child->next));
  }
  return result;
}

string_t *translate_Stmt(context_t *context, syntax_node_t *stmt) {
  DEBUG("Begin Stmt at line %d.\n", stmt->lineno);
  if (
    stmt->num_childs == 2
    && strcmp(stmt->child->name, "Exp") == 0
    && strcmp(stmt->child->next->name, "SEMI") == 0
  ) {
    ctx_exp_t exp = translate_Exp(context, stmt->child);
    return exp.translation;
  }
  if (
    stmt->num_childs == 1
    && strcmp(stmt->child->name, "CompSt") == 0
  ) {
    return translate_CompSt(context, stmt->child);
  }
  if (
    stmt->num_childs == 3
    && strcmp(stmt->child->name, "RETURN") == 0
    && strcmp(stmt->child->next->name, "Exp") == 0
    && strcmp(stmt->child->next->next->name, "SEMI") == 0
  ) {
    ctx_exp_t exp = translate_Exp(context, stmt->child->next);
    if (!ctx_type_equal(exp.type, context->funclist->tail->return_type)) {
      ctx_sematic_err("Error type 8 at Line %d: Type mismatched for return of function '%s'.\n", stmt->lineno, context->funclist->tail->name);
    }
    return string_append(
      exp.translation,
      return_value(exp.name)
    );
  }
  if (
    stmt->num_childs == 5
    && strcmp(stmt->child->name, "IF") == 0
    && strcmp(stmt->child->next->name, "LP") == 0
    && strcmp(stmt->child->next->next->name, "Exp") == 0
    && strcmp(stmt->child->next->next->next->name, "RP") == 0
    && strcmp(stmt->child->next->next->next->next->name, "Stmt") == 0
  ) {
    string_t *label1 = new_label();
    string_t *label2 = new_label();
    return string_join(
      4,
      translate_Cond(context, stmt->child->next->next, label1, label2),
      label(label1),
      translate_Stmt(context, stmt->child->next->next->next->next),
      label(label2)
    );
  }
  if (
    stmt->num_childs == 7
    && strcmp(stmt->child->name, "IF") == 0
    && strcmp(stmt->child->next->name, "LP") == 0
    && strcmp(stmt->child->next->next->name, "Exp") == 0
    && strcmp(stmt->child->next->next->next->name, "RP") == 0
    && strcmp(stmt->child->next->next->next->next->name, "Stmt") == 0
    && strcmp(stmt->child->next->next->next->next->next->name, "ELSE") == 0
    && strcmp(stmt->child->next->next->next->next->next->next->name, "Stmt") == 0
  ) {
    string_t *label1 = new_label();
    string_t *label2 = new_label();
    string_t *label3 = new_label();
    return string_join(
      7,
      translate_Cond(context, stmt->child->next->next, label1, label2),
      label(label1),
      translate_Stmt(context, stmt->child->next->next->next->next),
      goto_label(label3),
      label(label2),
      translate_Stmt(context, stmt->child->next->next->next->next->next->next),
      label(label3)
    );
  }
  if (
    stmt->num_childs == 5
    && strcmp(stmt->child->name, "WHILE") == 0
    && strcmp(stmt->child->next->name, "LP") == 0
    && strcmp(stmt->child->next->next->name, "Exp") == 0
    && strcmp(stmt->child->next->next->next->name, "RP") == 0
    && strcmp(stmt->child->next->next->next->next->name, "Stmt") == 0
  ) {
    string_t *label1 = new_label();
    string_t *label2 = new_label();
    string_t *label3 = new_label();
    return string_join(
      6,
      label(label1),
      translate_Cond(context, stmt->child->next->next, label2, label3),
      label(label2),
      translate_Stmt(context, stmt->child->next->next->next->next),
      goto_label(label1),
      label(label3)
    );
  }
}

string_t *translate_DefList(context_t *context, syntax_node_t *deflist) {
  DEBUG("Begin DefList at line %d.\n", deflist->lineno);
  string_t *result = string_literal("");
  if (deflist == NULL) {
    return result;
  }
  result = string_append(result, translate_Def(context, deflist->child));
  if (deflist->child->next != NULL) {
    result = string_append(result, translate_DefList(context, deflist->child->next));
  }
  return result;
}

string_t *translate_Def(context_t *context, syntax_node_t *def) {
  DEBUG("Begin Def at line %d.\n", def->lineno);
  translate_Specifier(context, def->child);
  return translate_DecList(context, def->child->next);
}

string_t *translate_DecList(context_t *context, syntax_node_t *declist) {
  DEBUG("Begin DecList at line %d.\n", declist->lineno);
  if (
    declist->num_childs == 1
    && strcmp(declist->child->name, "Dec") == 0
  ) {
    return translate_Dec(context, declist->child);
  }
  if (
    declist->num_childs == 3
    && strcmp(declist->child->name, "Dec") == 0
    && strcmp(declist->child->next->name, "COMMA") == 0
    && strcmp(declist->child->next->next->name, "DecList") == 0
  ) {
    return string_append(
      translate_Dec(context, declist->child),
      translate_DecList(context, declist->child->next->next)
    );
  }
}

string_t *translate_Dec(context_t *context, syntax_node_t *dec) {
  DEBUG("Begin Dec at line %d.\n", dec->lineno);
  if (
    dec->num_childs == 1
    && strcmp(dec->child->name, "VarDec") == 0
  ) {
    return translate_VarDec(context, dec->child);
  }
  if (
    dec->num_childs == 3
    && strcmp(dec->child->name, "VarDec") == 0
    && strcmp(dec->child->next->name, "ASSIGNOP") == 0
    && strcmp(dec->child->next->next->name, "Exp") == 0
  ) {
    ctx_exp_t exp = translate_Exp(context, dec->child->next->next);
    if (context->structstack->top != NULL) {
      ctx_sematic_err("Error type 15 at Line %d: Fuck! You assigned a value to a struct member!\n", dec->lineno, "");
      return string_literal("");
    }
    string_t *allocate = translate_VarDec(context, dec->child);
    if (!ctx_type_equal(exp.type, context->varlist->tail->type)) {
      ctx_sematic_err("Error type 2 at Line %d: Fuck! You assigned a value of invalid type!\n", dec->lineno, "");
      return string_literal("");
    }
    return string_join(
      3,
      exp.translation,
      allocate,
      assign(string_literal(context->varlist->tail->name), exp.name)
    );
  }
}

string_t *translate_Cond(context_t *context, syntax_node_t *exp, string_t *label_true, string_t *label_false) {
  DEBUG("Begin Cond at line %d.\n", exp->lineno);
  if (
    exp->num_childs == 3
    && strcmp(exp->child->name, "Exp") == 0
    && strcmp(exp->child->next->name, "RELOP") == 0
    && strcmp(exp->child->next->next->name, "Exp") == 0
  ) {
    ctx_exp_t exp1 = translate_Exp(context, exp->child);
    ctx_exp_t exp2 = translate_Exp(context, exp->child->next->next);
    return string_join(
      4,
      exp1.translation,
      exp2.translation,
      if_goto(
        operate(exp1.name, string_join(
          3,
          string_literal(" "),
          string_literal(exp->child->next->value),
          string_literal(" ")
        ), exp2.name),
        label_true
      ),
      goto_label(label_false)
    );
  }
  if (
    exp->num_childs == 2
    && strcmp(exp->child->name, "NOT") == 0
    && strcmp(exp->child->next->name, "Exp") == 0
  ) {
    return translate_Cond(context, exp, label_false, label_true);
  }
  if (
    exp->num_childs == 3
    && strcmp(exp->child->name, "Exp") == 0
    && strcmp(exp->child->next->name, "AND") == 0
    && strcmp(exp->child->next->next->name, "Exp") == 0
  ) {
    string_t *label1 = new_label();
    return string_join(
      3,
      translate_Cond(context, exp->child, label1, label_false),
      label(label1),
      translate_Cond(context, exp->child->next->next, label_true, label_false)
    );
  }
  if (
    exp->num_childs == 3
    && strcmp(exp->child->name, "Exp") == 0
    && strcmp(exp->child->next->name, "OR") == 0
    && strcmp(exp->child->next->next->name, "Exp") == 0
  ) {
    string_t *label1 = new_label();
    return string_join(
      3,
      translate_Cond(context, exp->child, label_true, label1),
      label(label1),
      translate_Cond(context, exp->child->next->next, label_true, label_false)
    );
  }
  ctx_exp_t expr = translate_Exp(context, exp);
  return string_join(
    3,
    expr.translation,
    if_goto(
      operate(
        expr.name,
        string_literal(" != "),
        intermediate_int(0)
      ),
      label_true
    ),
    goto_label(label_false)
  );
}

ctx_exp_t translate_Exp(context_t *context, syntax_node_t *exp) {
  DEBUG("Begin Exp at line %d.\n", exp->lineno);
  ctx_exp_t result;
  result.name = NULL;
  result.is_pointer = false;
  result.is_left = false;
  result.type.array_dim = 0;
  result.type.is_struct = false;
  result.type.struct_type = NULL;
  result.type.type_name = NULL;
  result.translation = string_literal("");

  if (
    exp->num_childs == 1
    && strcmp(exp->child->name, "ID") == 0
  ) {
    ctx_var_t *found_var = ctx_find_var(context, exp->child->value);
    ctx_struct_t *found_struct = ctx_find_struct(context, exp->child->value);
    if (found_var == NULL && found_struct == NULL) {
      ctx_sematic_err("Error type 1 at Line %d: Fuck! You haven't defined '%s'!\n", exp->lineno, exp->child->value);
      return result;
    }
    if (found_var != NULL) {
      result.type = found_var->type;
    } else {
      result.type.struct_type = found_struct;
      result.type.is_struct = true;
    }
    result.is_left = true;
    result.name = string_literal(exp->child->value);
    result.is_pointer = found_var != NULL && found_var->type.struct_type != NULL && (found_var->is_param || found_var->type.array_dim > 0);
    return result;
  }
  if (
    exp->num_childs == 1
    && (
      strcmp(exp->child->name, "INT") == 0
      || strcmp(exp->child->name, "FLOAT") == 0
    )
  ) {
    result.is_left = false;
    result.type.type_name = strcmp(exp->child->name, "INT") == 0 ? "int" : "float";
    result.name = strcmp(exp->child->name, "INT") == 0 ? intermediate_int(atoi(exp->child->value)) : intermediate_float(atof(exp->child->value));
    result.is_pointer = false;
    return result;
  }
  if (
    exp->num_childs == 3
    && strcmp(exp->child->name, "Exp") == 0
    && strcmp(exp->child->next->name, "DOT") == 0
    && strcmp(exp->child->next->next->name, "ID") == 0
  ) {
    ctx_exp_t lhs = translate_Exp(context, exp->child);
    result.translation = string_append(result.translation, lhs.translation);
    if (!lhs.type.is_struct || lhs.type.array_dim > 0) {
      ctx_sematic_err("Error type 13 at Line %d: Fuck! You are trying to access a non-struct type!\n", exp->lineno, "");
      return result;
    }
    ctx_var_t *found_var = ctx_find_var_by_struct(context, exp->child->next->next->value, lhs.type.struct_type);
    ctx_struct_t *found_struct = lhs.type.struct_type;
    if (found_var == NULL || found_struct == NULL) {
      ctx_sematic_err("Error type 14 at Line %d: Fuck! You are trying to access a non-exist member!\n", exp->lineno, "");
      return result;
    }
    if (found_var) {
      result.type = found_var->type;
    } else {
      result.type.struct_type = found_struct;
      result.type.is_struct = true;
    }
    result.is_left = true;
    ctx_var_t *victim_var = ctx_find_var(context, lhs.name->head->text);
    bool is_param = victim_var == NULL ? false : victim_var->is_param;
    result.is_pointer = found_var->type.array_dim > 0 || found_var->type.struct_type;
    if (lhs.is_pointer) {
      if (found_var->mem_offset != 0) {
        string_t *temp = new_temp();
        result.translation = string_append(
          result.translation,
          assign(temp, operate(lhs.name, string_literal(" + "), intermediate_int(found_var->mem_offset)))
        );
        result.name = result.is_pointer ? temp : from_addr(temp);
      } else {
        result.name = result.is_pointer ? lhs.name : from_addr(lhs.name);
      }
    } else {
      string_t *temp = new_temp();
      result.translation = string_append(
        result.translation,
        found_var->mem_offset == 0 ?
          assign(temp, is_param ? lhs.name : to_addr(lhs.name))
        : assign(temp, operate(is_param ? lhs.name : to_addr(lhs.name), string_literal(" + "), intermediate_int(found_var->mem_offset)))
      );
      result.name = result.is_pointer ? temp : from_addr(temp);
    }
    return result;
  }
  if (
    exp->num_childs == 4
    && strcmp(exp->child->name, "Exp") == 0
    && strcmp(exp->child->next->name, "LB") == 0
    && strcmp(exp->child->next->next->name, "Exp") == 0
    && strcmp(exp->child->next->next->next->name, "RB") == 0
  ) {
    ctx_exp_t lhs = translate_Exp(context, exp->child);
    ctx_exp_t index = translate_Exp(context, exp->child->next->next);
    if (lhs.type.array_dim == 0) {
      ctx_sematic_err("Error type 10 at Line %d: Fuck! You are trying to access a non-array type!\n", exp->lineno, "");
      return result;
    }
    if (index.type.type_name == NULL || strcmp(index.type.type_name, "int") != 0) {
      ctx_sematic_err("Error type 12 at Line %d: Fuck! You are trying to access an array with a non-INT index!\n", exp->lineno, "");
      return result;
    }
    result.type = lhs.type;
    result.type.array_dim -= 1;
    result.is_left = true;
    result.translation = string_append(result.translation, lhs.translation);
    result.translation = string_append(result.translation, index.translation);
    string_t *index_temp = new_temp();
    string_t *temp = new_temp();
    result.name = lhs.is_pointer ? temp : from_addr(temp);
    result.translation = string_join(
      3,
      result.translation,
      assign(index_temp, operate(index.name, string_literal(" * "), intermediate_int(lhs.type.type_name != NULL ? 4 : lhs.type.struct_type->vars->size))),
      assign(temp, operate(lhs.name, string_literal(" + "), index_temp))
    );
    result.is_pointer = lhs.type.struct_type != NULL;
    return result;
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
    )
  ) {
    if (strcmp(exp->child->value, "read") == 0) {
      result.type.type_name = "int";
      result.is_left = false;
      result.name = new_temp();
      result.translation = string_append(
        result.translation,
        read(result.name)
      );
      return result;
    }
    if (strcmp(exp->child->value, "write") == 0) {
      result.type.type_name = "int";
      result.is_left = false;
      ctx_exp_t expr = translate_Exp(context, exp->child->next->next->child);
      result.translation = string_join(
        3,
        result.translation,
        expr.translation,
        write(expr.name)
      );
      return result;
    }
    ctx_var_t *found_var = ctx_find_var(context, exp->child->value);
    ctx_struct_t *found_struct = ctx_find_struct(context, exp->child->value);
    ctx_func_t *found_func = ctx_find_func(context, exp->child->value);
    if (found_var || found_struct) {
      ctx_sematic_err("Error type 11 at Line %d: Fuck! You are trying to call a non-function!\n", exp->lineno, "");
      return result;
    }
    if (found_func == NULL) {
      ctx_sematic_err("Error type 2 at Line %d: Fuck! You are trying to call a non-exist function!\n", exp->lineno, "");
      return result;
    }
    string_t *args = translate_Args(context, found_func, exp->child->next->next);
    if (args == NULL) {
      ctx_sematic_err("Error type 9 at Line %d: Fuck! You are trying to call a function with wrong number of parameters!\n", exp->lineno, "");
      return result;
    }
    result.is_left = false;
    result.type = found_func->return_type;
    result.name = new_temp();
    result.translation = string_join(
      3,
      result.translation,
      args,
      assign(result.name, call(string_literal(found_func->name)))
    );
    return result;
  }
  if (
    exp->num_childs == 2
    && strcmp(exp->child->name, "MINUS") == 0
    && strcmp(exp->child->next->name, "Exp") == 0
  ) {
    ctx_exp_t expr = translate_Exp(context, exp->child->next);
    result.name = new_temp();
    result.is_left = false;
    result.type = expr.type;
    result.translation = string_join(
      3,
      result.translation,
      expr.translation,
      assign(result.name, string_append(
        string_literal("#0 - "),
        expr.name
      ))
    );
    return result;
  }
  if (
    exp->num_childs == 3
    && strcmp(exp->child->name, "LP") == 0
    && strcmp(exp->child->next->name, "Exp") == 0
    && strcmp(exp->child->next->next->name, "RP") == 0
  ) {
    return translate_Exp(context, exp->child->next);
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
    ctx_exp_t left = translate_Exp(context, exp->child);
    ctx_exp_t right = translate_Exp(context, exp->child->next->next);
    if (!ctx_type_equal(left.type, right.type)) {
      ctx_sematic_err("Error type 7 at Line %d: Fuck! You are trying to use different types in the same expression!\n", exp->lineno, "");
      return result;
    }
    if (strcmp(exp->child->next->name, "RELOP") == 0 && strcmp(left.type.type_name, "int") != 0) {
      ctx_sematic_err("Error type 7 at Line %d: Fuck! You are trying to use non-int types in relational expression!\n", exp->lineno, "");
      return result;
    }
    result.name = new_temp();
    result.is_left = false;
    result.type = left.type;
    result.translation = string_join(
      4,
      result.translation,
      left.translation,
      right.translation,
      assign(result.name, operate(
        left.name,
        string_join(
          3,
          string_literal(" "),
          string_literal(exp->child->next->value),
          string_literal(" ")
        ),
        right.name
      ))
    );
    result.is_pointer = left.is_pointer || right.is_pointer;
    return result;
  }
  if (
    exp->num_childs == 3
    && strcmp(exp->child->name, "Exp") == 0
    && strcmp(exp->child->next->name, "ASSIGNOP") == 0
    && strcmp(exp->child->next->next->name, "Exp") == 0
  ) {
    ctx_exp_t left = translate_Exp(context, exp->child);
    ctx_exp_t right = translate_Exp(context, exp->child->next->next);
    if (!ctx_type_equal(left.type, right.type)) {
      ctx_sematic_err("Error type 5 at Line %d: Fuck! You are trying to use different types in assignment!\n", exp->lineno, "");
      return result;
    }
    if (!left.is_left) {
      ctx_sematic_err("Error type 6 at Line %d: Fuck! You are trying to assign to a non-left value!\n", exp->lineno, "");
      return result;
    }
    result.name = left.name;
    result.is_left = false;
    result.type = left.type;
    result.translation = string_join(
      4,
      result.translation,
      left.translation,
      right.translation,
      assign(left.name, right.name)
    );
    result.is_pointer = right.is_pointer;
    return result;
  }
}

string_t *translate_Args(context_t *context, ctx_func_t *func, syntax_node_t *args) {
  DEBUG("Begin Args at line %d.\n", args->lineno);
  string_t *result = string_literal("");
  if (strcmp(args->name, "Args") != 0) {
    if (func->params->size == 0) {
      return result;
    }
    return NULL;
  }
  if (func->params->size == 0) {
    return NULL;
  }
  ctx_paramlist_t *temp_params = ctx_paramlist_create();
  syntax_node_t *tmp = args;
  while (tmp != NULL) {
    ctx_exp_t param_exp = translate_Exp(context, tmp->child);
    ctx_param_t *param = (ctx_param_t *)malloc(sizeof(ctx_param_t));
    param->name = param_exp.name;
    param->next = NULL;
    param->type = param_exp.type;
    param->is_pointer = param_exp.is_pointer;
    result = string_append(result, param_exp.translation);
    ctx_paramlist_append(temp_params, param);
    if (tmp->num_childs > 1) {
      tmp = tmp->child->next->next;
    } else {
      tmp = NULL;
    }
  }
  ctx_param_t *param = temp_params->head;
  while (param != NULL) {
    result = string_append(result, (param->type.struct_type != NULL && param->is_pointer == false) ? arg(to_addr(param->name)) : arg(param->name));
    param = param->next;
  }
  if (!ctx_paramlist_equal(temp_params, func->params)) {
    return NULL;
  }
  ctx_paramlist_destroy(temp_params);
  return result;
}

