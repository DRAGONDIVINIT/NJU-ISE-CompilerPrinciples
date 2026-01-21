#include "context.h"


bool string_empty(string_t *s) {
  if (s == NULL || s->head == NULL) {
    return true;
  }
  return false;
}

string_t *string_literal(char *s) {
  string_t *str = malloc(sizeof(string_t));
  str->head = malloc(sizeof(string_item_t));
  str->head->next = NULL;
  str->head->should_free = false;
  str->head->text = s;
  str->tail = str->head;
  return str;
}

string_t *string_new(int len) {
  string_t *str = malloc(sizeof(string_t));
  str->head = malloc(sizeof(string_item_t));
  str->head->next = NULL;
  str->head->should_free = true;
  str->head->text = malloc(len * sizeof(char));
  str->tail = str->head;
  return str;
}

void string_free(string_t *s) {
  if (string_empty(s)) {
    if (s != NULL) {
      free(s);
    }
    return;
  }
  string_item_t *cur = s->head;
  while (cur != NULL) {
    string_item_t *next = cur->next;
    if (cur->should_free) {
      free(cur->text);
    }
    free(cur);
    cur = next;
  }
  free(s);
}

string_t *string_append(string_t *s1, string_t *s2) {
  if (string_empty(s1)) {
    string_free(s1);
    return s2;
  }
  if (string_empty(s2)) {
    string_free(s2);
    return s1;
  }
  s1->tail->next = s2->head;
  s1->tail = s2->tail;
  free(s2);
  return s1;
}

string_t *string_join(int size, ...) {
  if (size <= 0) {
    return NULL;
  }
  va_list args;
  va_start(args, size);
  string_t *str = va_arg(args, string_t *);
  for (int i = 1; i < size; ++i) {
    str = string_append(str, va_arg(args, string_t *));
  }
  va_end(args);
  return str;
}

void string_print(FILE *out_stream, string_t *str) {
  if (string_empty(str)) {
    return;
  }
  if (out_stream == NULL) {
    out_stream = stdout;
  }
  string_item_t *cur = str->head;
  while (cur != NULL) {
    fprintf(out_stream, cur->text);
    cur = cur->next;
  }
}

string_t *string_copy(string_t *str) {
  if (string_empty(str)) {
    return NULL;
  }
  string_t *new_str = string_literal("");
  string_item_t *cur = str->head;
  while (cur != NULL) {
    string_item_t *new_part = malloc(sizeof(string_item_t));
    new_part->should_free = cur->should_free;
    if (new_part->should_free) {
      new_part->text = (char *)malloc(sizeof(char) * (sizeof(cur->text) + 1));
      strcpy(new_part->text, cur->text);
    } else {
      new_part->text = cur->text;
    }
    new_part->next = NULL;
    string_append(new_str, string_literal(cur->text));
    cur = cur->next;
  }
  return new_str;
}


bool ctx_type_equal(ctx_type_t type1, ctx_type_t type2) {
  if (type1.struct_type != type2.struct_type) {
    return false;
  }
  if (type1.array_dim != type2.array_dim) {
    return false;
  }
  if (type1.is_struct == false) {
    if (strcmp(type1.type_name, type2.type_name) != 0) {
      return false;
    }
  } else {
    if (type1.struct_type != type2.struct_type) {
      return false;
    }
  }
  return true;
}

bool ctx_type_empty(ctx_type_t type) {
  return type.type_name == NULL && type.struct_type == NULL;
}


ctx_varlist_t *ctx_varlist_create() {
  ctx_varlist_t *new_list = (ctx_varlist_t *)malloc(sizeof(ctx_varlist_t));
  new_list->head = new_list->tail = NULL;
  return new_list;
}

void ctx_varlist_append(ctx_varlist_t *varlist, ctx_var_t *var) {
  if (varlist->head == NULL) {
    varlist->head = varlist->tail = var;
  } else {
    varlist->tail->next = var;
    varlist->tail = var;
  }
}

void ctx_varlist_destroy(ctx_varlist_t *varlist) {
  if (varlist == NULL) {
    return;
  }
  while (varlist->head != NULL) {
    ctx_var_t *var = varlist->head;
    varlist->head = varlist->head->next;
    free(var);
  }
  free(varlist);
}


ctx_struct_varlist_t *ctx_struct_varlist_create() {
  ctx_struct_varlist_t *varlist = (ctx_struct_varlist_t *)malloc(sizeof(ctx_struct_varlist_t));
  varlist->size = 0;
  varlist->head = varlist->tail = NULL;
  return varlist;
}

void ctx_struct_varlist_append(ctx_struct_varlist_t *varlist, ctx_var_t *var) {
  ctx_struct_var_item_t *item = (ctx_struct_var_item_t *)malloc(sizeof(ctx_struct_var_item_t));
  var->mem_offset = varlist->size;
  item->var = var;
  item->next = NULL;
  if (varlist->size == 0) {
    if (var->type.type_name != NULL) {
      varlist->size += 4;
    } else {
      varlist->size += var->type.struct_type->vars->size;
    }
    varlist->head = varlist->tail = item;
  } else {
    if (var->type.type_name != NULL) {
      varlist->size += 4;
    } else {
      varlist->size += var->type.struct_type->vars->size;
    }
    varlist->tail->next = item;
    varlist->tail = item;
  }
}

void ctx_struct_varlist_destroy(ctx_struct_varlist_t *varlist) {
  if (varlist == NULL) {
    return;
  }
  while (varlist->head != NULL) {
    ctx_struct_var_item_t *var = varlist->head;
    varlist->head = varlist->head->next;
    free(var);
  }
  free(varlist);
}

ctx_structlist_t *ctx_structlist_create() {
  ctx_structlist_t *new_list = (ctx_structlist_t *)malloc(sizeof(ctx_structlist_t));
  new_list->head = new_list->tail = NULL;
  return new_list;
}

void ctx_structlist_append(ctx_structlist_t *structlist, ctx_struct_t *struc) {
  if (structlist->head == NULL) {
    structlist->head = structlist->tail = struc;
  } else {
    structlist->tail->next = struc;
    structlist->tail = struc;
  }
}

void ctx_structlist_destroy(ctx_structlist_t *structlist) {
  if (structlist == NULL) {
    return;
  }
  while (structlist->head != NULL) {
    ctx_struct_t *struc = structlist->head;
    structlist->head = structlist->head->next;
    ctx_struct_varlist_destroy(struc->vars);
    free(struc);
  }
  free(structlist);
}

ctx_structstack_t *ctx_structstack_create() {
  ctx_structstack_t *stack = (ctx_structstack_t *)malloc(sizeof(ctx_structstack_t));
  stack->size = 0;
  stack->top = NULL;
  return stack;
}

void ctx_structstack_push(ctx_structstack_t *stack, ctx_struct_t *struc) {
  stack->size += 1;
  ctx_structstack_item_t *item = (ctx_structstack_item_t *)malloc(sizeof(ctx_structstack_item_t));
  item->next = stack->top;
  item->struct_type = struc;
  stack->top = item;
}

ctx_struct_t *ctx_structstack_pop(ctx_structstack_t *stack) {
  if (stack->size == 0) {
    return NULL;
  }
  ctx_struct_t *struc = stack->top->struct_type;
  ctx_structstack_item_t *temp = stack->top;
  stack->top = stack->top->next;
  free(temp);
  stack->size -= 1;
  return struc;
}

void ctx_structstack_destroy(ctx_structstack_t *stack) {
  if (stack == NULL) {
    return;
  }
  while (stack->top != NULL) {
    ctx_struct_t *struc = ctx_structstack_pop(stack);
    free(struc);
  }
  free(stack);
}


ctx_paramlist_t *ctx_paramlist_create() {
  ctx_paramlist_t *new_list = (ctx_paramlist_t *)malloc(sizeof(ctx_paramlist_t));
  new_list->size = 0;
  new_list->head = new_list->tail = NULL;
  return new_list;
}

void ctx_paramlist_append(ctx_paramlist_t *paramlist, ctx_param_t *param) {
  if (paramlist->size == 0) {
    paramlist->size = 1;
    paramlist->head = paramlist->tail = param;
  } else {
    paramlist->size += 1;
    paramlist->tail->next = param;
    paramlist->tail = param;
  }
}

bool ctx_paramlist_equal(ctx_paramlist_t *params1, ctx_paramlist_t *params2) {
  if (params1->size != params2->size) {
    return false;
  }
  ctx_param_t *param1 = params1->head;
  ctx_param_t *param2 = params2->head;
  while (param1 != NULL) {
    if (!ctx_type_equal(param1->type, param2->type)) {
      return false;
    }
    param1 = param1->next;
    param2 = param2->next;
  }
  return true;
}

void ctx_paramlist_destroy(ctx_paramlist_t *paramlist) {
  if (paramlist == NULL) {
    return;
  }
  while (paramlist->head != NULL) {
    ctx_param_t *param = paramlist->head;
    paramlist->head = paramlist->head->next;
    free(param);
  }
  free(paramlist);
}

ctx_funclist_t *ctx_funclist_create() {
  ctx_funclist_t *new_list = (ctx_funclist_t *)malloc(sizeof(ctx_funclist_t));
  new_list->head = new_list->tail = NULL;
  return new_list;
}

void ctx_funclist_append(ctx_funclist_t *funclist, ctx_func_t *func) {
  if (funclist->head == NULL) {
    funclist->head = funclist->tail = func;
  } else {
    funclist->tail->next = func;
    funclist->tail = func;
  }
}

void ctx_funclist_destroy(ctx_funclist_t *funclist) {
  if (funclist == NULL) {
    return;
  }
  while (funclist->head != NULL) {
    ctx_func_t *func = funclist->head;
    funclist->head = funclist->head->next;
    free(func);
  }
  free(funclist);
}


void ctx_sematic_err(char *fmt, int lineno, char *msg) {
  if (!vis[lineno]) {
    vis[lineno] = true;
    err_sematic = true;
    printf(fmt, lineno, msg);
  }
}

context_t *ctx_create() {
  DEBUG("Creating context.\n");
  context_t *context = (context_t *)malloc(sizeof(context_t));
  context->cur_type.array_dim = 0;
  context->cur_type.is_struct = false;
  context->cur_type.struct_type = NULL;
  context->cur_type.type_name = NULL;
  context->structstack = ctx_structstack_create();
  context->varlist = ctx_varlist_create();
  context->funclist = ctx_funclist_create();
  context->structlist = ctx_structlist_create();
  return context;
}

void ctx_destroy(context_t *context) {
  DEBUG("Destroying context.\n");
  ctx_structstack_destroy(context->structstack);
  ctx_varlist_destroy(context->varlist);
  ctx_funclist_destroy(context->funclist);
  ctx_structlist_destroy(context->structlist);
  free(context);
}

void ctx_new_var(context_t *context, char *name, int lineno, int array_dim) {
  DEBUG("Adding variable '%s' to context at line %d with array_dim %d and type %s.\n", name, lineno, array_dim, context->cur_type.is_struct ? context->cur_type.struct_type->name : context->cur_type.type_name);
  if (array_dim > 1) {
    printf("Cannot translate: Code contains variables of multi-dimensional array type or parameters of array type.\n");
    exit(EXIT_SUCCESS);
  }
  ctx_var_t *var_found = ctx_find_var(context, name);
  if (var_found != NULL) {
    if (context->structstack->top != NULL && var_found->type.is_struct) {
      if (var_found->type.struct_type == context->structstack->top->struct_type) {
        ctx_sematic_err("Error type 15 at Line %d: Redefined Field '%s'.\n", lineno, name);
      }
    } else {
      ctx_sematic_err("Error type 3 at Line %d: Redefined Variable '%s'.\n", lineno, name);
    }
    return;
  } else if (ctx_find_struct(context, name)) {
    ctx_sematic_err("Error type 3 at Line %d: Conflict with Struct Definition '%s'.\n", lineno, name);
    return;
  }
  ctx_var_t *variable = (ctx_var_t *)malloc(sizeof(ctx_var_t));
  variable->name = name;
  variable->lineno = lineno;
  variable->type = context->cur_type;
  variable->type.array_dim = array_dim;
  variable->next = NULL;
  variable->struct_belong = NULL;
  variable->is_param = false;
  if (context->structstack->top != NULL) {
    variable->struct_belong = context->structstack->top->struct_type;
  }
  ctx_varlist_append(context->varlist, variable);
}

ctx_var_t *ctx_find_var(context_t *context, char *name) {
  ctx_var_t *temp = context->varlist->head;
  while (temp != NULL) {
    if (strcmp(temp->name, name) == 0) {
      DEBUG("Found variable '%s' in context.\n", name);
      return temp;
    }
    temp = temp->next;
  }
  DEBUG("Variable '%s' not found in context.\n", name);
  return NULL;
}

ctx_var_t *ctx_find_var_by_struct(context_t *context, char *name, ctx_struct_t *struct_type) {
  ctx_var_t *temp = context->varlist->head;
  while (temp != NULL) {
    if (temp->struct_belong == struct_type && strcmp(temp->name, name) == 0) {
      DEBUG("Found variable '%s' in struct '%s' in context.\n", name, struct_type->name);
      return temp;
    }
    temp = temp->next;
  }
  DEBUG("Variable '%s' not found in struct '%s' in context.\n", name, struct_type->name);
  return NULL;
}

void ctx_new_func(context_t *context, char *name, int lineno, ctx_type_t return_type, ctx_paramlist_t *params, bool is_def) {
  DEBUG("Adding function '%s' to context at line %d.\n", name, lineno);
  ctx_func_t *function = (ctx_func_t *)malloc(sizeof(ctx_func_t));
  function->name = name;
  function->params = params;
  function->return_type = return_type;
  function->is_defined = is_def;
  function->next = NULL;
  function->lineno = lineno;
  ctx_func_t *found = ctx_find_func(context, name);
  if (found != NULL) {
    if (is_def && found->is_defined) {
      ctx_sematic_err("Error type 4 at Line %d: Fuck! You have just defined the function %s!\n", lineno, name);
      found->name = function->name;
      ctx_paramlist_destroy(found->params);
      found->params = function->params;
      found->return_type = function->return_type;
      found->is_defined = function->is_defined;
      found->lineno = function->lineno;
      return;
    }
    if (!ctx_type_equal(function->return_type, found->return_type)) {
      ctx_sematic_err("Error type 19 at Line %d: Fuck! You have conflict in declaration of %s!\n", lineno, name);
      return;
    }
  }
  if (found != NULL) {
    if (!ctx_paramlist_equal(found->params, function->params)) {
      ctx_sematic_err("Error type 19 at Line %d: Fuck! You have conflict in declaration of %s!\n", lineno, name);
    }
    if (is_def) {
      found->is_defined = is_def;
    }
    found->lineno = function->lineno;
    free(function);
    return;
  }
  ctx_funclist_append(context->funclist, function);
}

ctx_func_t *ctx_find_func(context_t *context, char *name) {
  ctx_func_t *temp = context->funclist->head;
  while (temp != NULL) {
    if (strcmp(temp->name, name) == 0) {
      DEBUG("Found function '%s' in context.\n", name);
      return temp;
    }
    temp = temp->next;
  }
  DEBUG("Function '%s' not found in context.\n", name);
  return NULL;
}

void ctx_new_struct(context_t *context, char *name, int lineno) {
  DEBUG("Adding struct '%s' to context at line %d.\n", name, lineno);
  ctx_struct_t *found_struct = ctx_find_struct(context, name);
  if ((found_struct != NULL && found_struct->lineno != lineno) || ctx_find_var(context, name) != NULL) {
    ctx_sematic_err("Error type 16 at Line %d: Fuck! You have already defined %s!\n", lineno, name);
    return;
  }
  if (found_struct != NULL && found_struct->lineno == lineno) {
    return;
  }
  ctx_struct_t *struc = (ctx_struct_t *)malloc(sizeof(ctx_struct_t));
  struc->name = name;
  struc->lineno = lineno;
  struc->next = NULL;
  struc->vars = ctx_struct_varlist_create();
  if (context->structstack->top != NULL) {
    struc->struct_belong = context->structstack->top->struct_type;
  }
  ctx_structlist_append(context->structlist, struc);
}

ctx_struct_t *ctx_find_struct(context_t *context, char *name) {
  ctx_struct_t *temp = context->structlist->head;
  while (temp != NULL) {
    if (strcmp(temp->name, name) == 0) {
      DEBUG("Found struct '%s' in context.\n", name);
      return temp;
    }
    temp = temp->next;
  }
  DEBUG("Struct '%s' not found in context.\n", name);
  return NULL;
}