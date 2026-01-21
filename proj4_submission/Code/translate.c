#include "translate.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

operands_t *var_list = NULL;
intercodes_t *intercodes = NULL;

void push_var(operands_t **varlist, operand_t var) {
  if ((*varlist) == NULL) {
    (*varlist) = (operands_t *)malloc(sizeof(operands_t));
    (*varlist)->operand = var;
    (*varlist)->next = (*varlist)->prev = (*varlist);
    return;
  }
  operands_t *new_var = (operands_t *)malloc(sizeof(operands_t));
  new_var->operand = var;
  new_var->next = (*varlist);
  new_var->prev = (*varlist)->prev;
  (*varlist)->prev->next = new_var;
  (*varlist)->prev = new_var;
}

void push_intercode(intercode_t code) {
  if (intercodes == NULL) {
    intercodes = (intercodes_t *)malloc(sizeof(intercodes_t));
    intercodes->code = code;
    intercodes->next = intercodes->prev = intercodes;
    return;
  }
  intercodes_t *new_intercode = (intercodes_t *)malloc(sizeof(intercodes_t));
  new_intercode->code = code;
  new_intercode->next = intercodes;
  new_intercode->prev = intercodes->prev;
  intercodes->prev->next = new_intercode;
  intercodes->prev = new_intercode;
}

void print_intercodes(FILE *fp) {
  if (intercodes == NULL) {
    return;
  }
  intercodes_t *cur = intercodes;

  do {
    switch (cur->code.kind) {
      case IC_BINOP:
        fprintf(
          fp, "%s%s := %s%s %s %s%s\n",
          cur->code.operation.binop.result.kind == VARKIND_ARRADDRESS ? "*" : "",
          cur->code.operation.binop.result.name,
          cur->code.operation.binop.op1.kind == VARKIND_ARRADDRESS ? "*" : "",
          cur->code.operation.binop.op1.name,
          cur->code.operation.binop.op,
          cur->code.operation.binop.op2.kind == VARKIND_ARRADDRESS ? "*" : "",
          cur->code.operation.binop.op2.name
        );
      break;
      case IC_ASSIGN:
        if (
          cur->code.operation.assign.left.kind == VARKIND_ADDRESS
          && cur->code.operation.assign.right.kind == VARKIND_ARRAY
        ) {
          fprintf(fp, "%s := &%s\n", cur->code.operation.assign.left.name, cur->code.operation.assign.right.name);
        } else {
          fprintf(
            fp, "%s%s := %s%s\n",
            cur->code.operation.assign.left.kind == VARKIND_ARRADDRESS ? "*" : "",
            cur->code.operation.assign.left.name,
            cur->code.operation.assign.right.kind == VARKIND_ARRADDRESS ? "*" : "",
            cur->code.operation.assign.right.name
          );
        }
      break;
      case IC_LABEL:
        fprintf(fp, "LABEL %s :\n", cur->code.operation.with_name.name);
      break;
      case IC_FUNCTION:
        fprintf(fp, "FUNCTION %s :\n", cur->code.operation.with_name.name);
      break;
      case IC_GOTO:
        fprintf(fp, "GOTO %s\n", cur->code.operation.with_name.name);
      break;
      case IC_ARG:
        fprintf(fp, "ARG %s%s\n", cur->code.operation.with_operand.operand.kind == VARKIND_ARRADDRESS ? "*" : "",cur->code.operation.with_operand.operand.name);
      break;
      case IC_PARAM:
        fprintf(fp, "PARAM %s\n", cur->code.operation.with_operand.operand.name);
      break;
      case IC_READ:
        fprintf(fp, "READ %s\n", cur->code.operation.with_operand.operand.name);
      break;
      case IC_WRITE:
        fprintf(
          fp, "WRITE %s%s\n",
          cur->code.operation.with_operand.operand.kind == VARKIND_ARRADDRESS ? "*" : "",
          cur->code.operation.with_operand.operand.name
        );
      break;
      case IC_RETURN:
        fprintf(
          fp, "RETURN %s%s\n",
          cur->code.operation.with_operand.operand.kind == VARKIND_ARRADDRESS ? "*" : "",
          cur->code.operation.with_operand.operand.name
        );
      break;
      case IC_IF_GOTO:
        fprintf(
          fp, "IF %s%s %s %s%s GOTO %s\n",
          cur->code.operation.if_goto.left.kind == VARKIND_ARRADDRESS ? "*" : "",
          cur->code.operation.if_goto.left.name,
          cur->code.operation.if_goto.op,
          cur->code.operation.if_goto.right.kind == VARKIND_ARRADDRESS ? "*" : "",
          cur->code.operation.if_goto.right.name,
          cur->code.operation.if_goto.label
        );
      break;
      case IC_ALLOC:
        fprintf(
          fp, "DEC %s %d\n",
          cur->code.operation.alloc.name,
          cur->code.operation.alloc.size
        );
      break;
      case IC_CALL:
        fprintf(
          fp, "%s := CALL %s\n",
          cur->code.operation.call.operand.name,
          cur->code.operation.call.func_name
        );
      break;
      case IC_LITERAL:
        fprintf(fp, "%s", cur->code.operation.with_name.name);
      break;
      default:
        fprintf(stderr, "Fatal: Unknown operation\n");
      break;
    }
    cur = cur->next;
  } while (cur != intercodes);
  fflush(fp);
  return;
}

char *new_const(int num) {
  char *ret = (char *)malloc(sizeof(char) * 20);
  sprintf(ret, "#%d", num);
  return ret;
}

char *new_temp() {
  static int temp_count = 0;
  temp_count += 1;
  char *ret = (char *)malloc(sizeof(char) * 20);
  sprintf(ret, "t%d", temp_count);
  operand_t new_operand;
  new_operand.kind = VARKIND_VARIABLE;
  new_operand.name = ret;
  push_var(&var_list, new_operand);
  return ret;
}

char *new_label() {
  static int label_count = 0;
  label_count += 1;
  char *ret = (char *)malloc(sizeof(char) * 20);
  sprintf(ret, "lb%d", label_count);
  return ret;
}

void finalize_translator() {
  operands_t *cur = var_list;
  do {
    operands_t *now = cur;
    cur = cur->next;
    free(now);
  } while (cur != var_list);
  intercodes_t *cur2 = intercodes;
  do {
    intercodes_t *now = cur2;
    cur2 = cur2->next;
    free(now);
  } while (cur2 != intercodes);
}

void translate_Program(syntax_node_t *program) {
  DEBUG("Begin Program at line %d.\n", program->lineno);
  translate_ExtDefList(program->child);
  DEBUG("End Program at line %d.\n", program->lineno);
}

void translate_ExtDefList(syntax_node_t *extdeflist) {
  DEBUG("Begin ExtDefList at line %d.\n", extdeflist->lineno);
  translate_ExtDef(extdeflist->child);
  if (extdeflist->child->next != NULL) {
    translate_ExtDefList(extdeflist->child->next);
  }
  DEBUG("End ExtDefList at line %d.\n", extdeflist->lineno);
}

void translate_ExtDef(syntax_node_t *extdef) {
  DEBUG("Begin ExtDef at line %d.\n", extdef->lineno);
  if (
    extdef->num_childs == 3
    && strcmp(extdef->child->name, "Specifier") == 0
    && strcmp(extdef->child->next->name, "ExtDecList") == 0
    && strcmp(extdef->child->next->next->name, "SEMI") == 0
  ) {
    translate_Specifier(extdef->child);
    translate_ExtDecList(extdef->child->next);
  }
  if (
    extdef->num_childs == 2
    && strcmp(extdef->child->name, "Specifier") == 0
    && strcmp(extdef->child->next->name, "SEMI") == 0
  ) {
    translate_Specifier(extdef->child);
  }
  if (
    extdef->num_childs == 3
    && strcmp(extdef->child->name, "Specifier") == 0
    && strcmp(extdef->child->next->name, "FunDec") == 0
    && strcmp(extdef->child->next->next->name, "CompSt") == 0
  ) {
    translate_Specifier(extdef->child);
    translate_FunDec(extdef->child->next, extdef->child->next->next);
  }
  DEBUG("End ExtDef at line %d.\n", extdef->lineno);
}

void translate_ExtDecList(syntax_node_t *extdeclist) {
  DEBUG("Begin ExtDecList at line %d.\n", extdeclist->lineno);
  if (
    extdeclist->num_childs == 1
    && strcmp(extdeclist->child->name, "VarDec") == 0
  ) {
    translate_VarDec(extdeclist->child);
  }
  if (
    extdeclist->num_childs == 3
    && strcmp(extdeclist->child->name, "VarDec") == 0
    && strcmp(extdeclist->child->next->name, "COMMA") == 0
    && strcmp(extdeclist->child->next->next->name, "ExtDecList") == 0
  ) {
    translate_VarDec(extdeclist->child);
    translate_ExtDecList(extdeclist->child->next->next);
  }
}

void translate_Specifier(syntax_node_t *specifier) {
  DEBUG("Begin Specifier at line %d.\n", specifier->lineno);
  DEBUG("End Specifier at line %d.\n");
}

void translate_VarDec(syntax_node_t *vardec) {
  DEBUG("Begin VarDec at line %d.\n", vardec->lineno);
  int dim_size = 0;
  while (vardec->num_childs > 1) {
    dim_size = atoi(vardec->child->next->next->value);
    vardec = vardec->child;
  }
  vardec = vardec->child;
  operand_t newvar;
  newvar.name = vardec->value;

  if (dim_size) {
    newvar.kind = VARKIND_ADDRESS;
    operand_t array_newvar;
    array_newvar.name = (char *)malloc(strlen(newvar.name) + 8);
    sprintf(array_newvar.name, "array_%s", newvar.name);
    array_newvar.kind = VARKIND_ARRAY;
    array_newvar.size = (dim_size << 2);
    push_var(&var_list, array_newvar);

    intercode_t allocate;
    allocate.kind = IC_ALLOC;
    allocate.operation.alloc.name = array_newvar.name;
    allocate.operation.alloc.size = (dim_size << 2);
    push_intercode(allocate);

    intercode_t assign;
    assign.kind = IC_ASSIGN;
    assign.operation.assign.left = newvar;
    assign.operation.assign.right = array_newvar;
    push_intercode(assign);
  } else {
    newvar.kind = VARKIND_VARIABLE;
  }
  push_var(&var_list, newvar);
  DEBUG("End VarDec at line %d.\n");
}

void translate_FunDec(syntax_node_t *fundec, syntax_node_t *compst) {
  DEBUG("Begin FunDec at line %d.\n", fundec->lineno);
  intercode_t func;
  func.kind = IC_FUNCTION;
  func.operation.with_name.name = fundec->child->value;
  push_intercode(func);
  if (
    fundec->num_childs == 4
    && strcmp(fundec->child->name, "ID") == 0
    && strcmp(fundec->child->next->name, "LP") == 0
    && strcmp(fundec->child->next->next->name, "VarList") == 0
    && strcmp(fundec->child->next->next->next->name, "RP") == 0
  ) {
    translate_VarList(fundec->child->next->next);
  }
  translate_CompSt(compst);
  intercode_t newline;
  newline.kind = IC_LITERAL;
  newline.operation.with_name.name = "\n";
  push_intercode(newline);
  DEBUG("End FunDec at line %d.\n", fundec->lineno);
}

void translate_VarList(syntax_node_t *varlist) {
  DEBUG("Begin VarList at line %d.\n", varlist->lineno);
  if (
    varlist->num_childs == 3
    && strcmp(varlist->child->name, "ParamDec") == 0
    && strcmp(varlist->child->next->name, "COMMA") == 0
    && strcmp(varlist->child->next->next->name, "VarList") == 0
  ) {
    translate_VarList(varlist->child->next->next);
  }
  translate_ParamDec(varlist->child);
  DEBUG("End VarList at line %d.\n", varlist->lineno);
}

void translate_ParamDec(syntax_node_t *paramdec) {
  DEBUG("Begin ParamDec at line %d.\n", paramdec->lineno);
  translate_Specifier(paramdec->child);

  syntax_node_t *vardec = paramdec->child->next;
  operand_t param;
  param.kind = VARKIND_VARIABLE;
  while (vardec->num_childs > 1) {
    param.kind = VARKIND_ADDRESS;
    vardec = vardec->child;
  }
  vardec = vardec->child;
  param.name = vardec->value;
  push_var(&var_list, param);

  intercode_t arg;
  arg.kind = IC_PARAM;
  arg.operation.with_operand.operand = param;
  push_intercode(arg);
  DEBUG("End ParamDec at line %d.\n", paramdec->lineno);
}

void translate_CompSt(syntax_node_t *compst) {
  DEBUG("Begin CompSt at line %d.\n", compst->lineno);
  syntax_node_t *node = compst->child;
  while (node != NULL) {
    if (strcmp(node->name, "DefList") == 0) {
      translate_DefList(node);
    } else if (strcmp(node->name, "StmtList") == 0) {
      translate_StmtList(node);
    }
    node = node->next;
  }
  DEBUG("End CompSt at line %d.\n", compst->lineno);
}

void translate_StmtList(syntax_node_t *stmtlist) {
  DEBUG("Begin StmtList at line %d.\n", stmtlist->lineno);
  if (stmtlist == NULL) {
    return;
  }
  translate_Stmt(stmtlist->child);
  if (stmtlist->child->next != NULL) {
    translate_StmtList(stmtlist->child->next);
  }
  DEBUG("End StmtList at line %d.\n", stmtlist->lineno);
}

void translate_Stmt(syntax_node_t *stmt) {
  DEBUG("Begin Stmt at line %d.\n", stmt->lineno);
  if (
    stmt->num_childs == 2
    && strcmp(stmt->child->name, "Exp") == 0
    && strcmp(stmt->child->next->name, "SEMI") == 0
  ) {
    translate_Exp(stmt->child);
  }
  if (
    stmt->num_childs == 1
    && strcmp(stmt->child->name, "CompSt") == 0
  ) {
    translate_CompSt(stmt->child);
  }
  if (
    stmt->num_childs == 3
    && strcmp(stmt->child->name, "RETURN") == 0
    && strcmp(stmt->child->next->name, "Exp") == 0
    && strcmp(stmt->child->next->next->name, "SEMI") == 0
  ) {
    operand_t op = translate_Exp(stmt->child->next);
    intercode_t ret;
    ret.kind = IC_RETURN;
    ret.operation.with_operand.operand = op;
    push_intercode(ret);
  }
  if (
    stmt->num_childs == 5
    && strcmp(stmt->child->name, "IF") == 0
    && strcmp(stmt->child->next->name, "LP") == 0
    && strcmp(stmt->child->next->next->name, "Exp") == 0
    && strcmp(stmt->child->next->next->next->name, "RP") == 0
    && strcmp(stmt->child->next->next->next->next->name, "Stmt") == 0
  ) {
    char *label1 = new_label();
    char *label2 = new_label();
    intercode_t intercode_label1, intercode_label2;
    intercode_label1.kind = IC_LABEL;
    intercode_label1.operation.with_name.name = label1;
    intercode_label2.kind = IC_LABEL;
    intercode_label2.operation.with_name.name = label2;

    translate_Cond(stmt->child->next->next, label1, label2);
    push_intercode(intercode_label1);
    translate_Stmt(stmt->child->next->next->next->next);
    push_intercode(intercode_label2);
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
    char *label1 = new_label();
    char *label2 = new_label();
    char *label3 = new_label();
    intercode_t intercode_label1, intercode_label2, intercode_label3;
    intercode_label1.kind = IC_LABEL;
    intercode_label1.operation.with_name.name = label1;
    intercode_label2.kind = IC_LABEL;
    intercode_label2.operation.with_name.name = label2;
    intercode_label3.kind = IC_LABEL;
    intercode_label3.operation.with_name.name = label3;
    intercode_t goto_label3;
    goto_label3.kind = IC_GOTO;
    goto_label3.operation.with_name.name = label3;

    translate_Cond(stmt->child->next->next, label1, label2);
    push_intercode(intercode_label1);
    translate_Stmt(stmt->child->next->next->next->next);
    push_intercode(goto_label3);
    push_intercode(intercode_label2);
    translate_Stmt(stmt->child->next->next->next->next->next->next);
    push_intercode(intercode_label3);
  }
  if (
    stmt->num_childs == 5
    && strcmp(stmt->child->name, "WHILE") == 0
    && strcmp(stmt->child->next->name, "LP") == 0
    && strcmp(stmt->child->next->next->name, "Exp") == 0
    && strcmp(stmt->child->next->next->next->name, "RP") == 0
    && strcmp(stmt->child->next->next->next->next->name, "Stmt") == 0
  ) {
    char *label1 = new_label();
    char *label2 = new_label();
    char *label3 = new_label();
    intercode_t intercode_label1, intercode_label2, intercode_label3;
    intercode_label1.kind = IC_LABEL;
    intercode_label1.operation.with_name.name = label1;
    intercode_label2.kind = IC_LABEL;
    intercode_label2.operation.with_name.name = label2;
    intercode_label3.kind = IC_LABEL;
    intercode_label3.operation.with_name.name = label3;
    intercode_t goto_label1;
    goto_label1.kind = IC_GOTO;
    goto_label1.operation.with_name.name = label1;

    push_intercode(intercode_label1);
    translate_Cond(stmt->child->next->next, label2, label3);
    push_intercode(intercode_label2);
    translate_Stmt(stmt->child->next->next->next->next);
    push_intercode(goto_label1);
    push_intercode(intercode_label3);
  }
  DEBUG("End Stmt at line %d.\n", stmt->lineno);
}

void translate_DefList(syntax_node_t *deflist) {
  DEBUG("Begin DefList at line %d.\n", deflist->lineno);
  if (deflist == NULL) {
    return;
  }
  translate_Def(deflist->child);
  if (deflist->child->next != NULL) {
    translate_DefList(deflist->child->next);
  }
  DEBUG("End DefList at line %d.\n", deflist->lineno);
}

void translate_Def(syntax_node_t *def) {
  DEBUG("Begin Def at line %d.\n", def->lineno);
  translate_Specifier(def->child);
  translate_DecList(def->child->next);
  DEBUG("End Def at line %d.\n", def->lineno);
}

void translate_DecList(syntax_node_t *declist) {
  DEBUG("Begin DecList at line %d.\n", declist->lineno);
  if (
    declist->num_childs == 1
    && strcmp(declist->child->name, "Dec") == 0
  ) {
    translate_Dec(declist->child);
  }
  if (
    declist->num_childs == 3
    && strcmp(declist->child->name, "Dec") == 0
    && strcmp(declist->child->next->name, "COMMA") == 0
    && strcmp(declist->child->next->next->name, "DecList") == 0
  ) {
    translate_Dec(declist->child);
    translate_DecList(declist->child->next->next);
  }
  DEBUG("End DecList at line %d.\n", declist->lineno);
}

void translate_Dec(syntax_node_t *dec) {
  DEBUG("Begin Dec at line %d.\n", dec->lineno);
  if (
    dec->num_childs == 1
    && strcmp(dec->child->name, "VarDec") == 0
  ) {
    translate_VarDec(dec->child);
  }
  if (
    dec->num_childs == 3
    && strcmp(dec->child->name, "VarDec") == 0
    && strcmp(dec->child->next->name, "ASSIGNOP") == 0
    && strcmp(dec->child->next->next->name, "Exp") == 0
  ) {
    operand_t op = translate_Exp(dec->child->next->next);
    translate_VarDec(dec->child);
    intercode_t assign;
    assign.kind = IC_ASSIGN;
    assign.operation.assign.left = var_list->prev->operand;
    assign.operation.assign.right = op;
    push_intercode(assign);
  }
  DEBUG("End Dec at line %d.\n", dec->lineno);
}

void translate_Cond(syntax_node_t *exp, char *label_true, char *label_false) {
  DEBUG("Begin Cond at line %d.\n", exp->lineno);
  if (
    exp->num_childs == 3
    && strcmp(exp->child->name, "Exp") == 0
    && strcmp(exp->child->next->name, "RELOP") == 0
    && strcmp(exp->child->next->next->name, "Exp") == 0
  ) {
    operand_t op1 = translate_Exp(exp->child);
    operand_t op2 = translate_Exp(exp->child->next->next);

    intercode_t if_stmt;
    if_stmt.kind = IC_IF_GOTO;
    if_stmt.operation.if_goto.label = label_true;
    if_stmt.operation.if_goto.left = op1;
    if_stmt.operation.if_goto.right = op2;
    if_stmt.operation.if_goto.op = exp->child->next->value;
    push_intercode(if_stmt);

    intercode_t goto_stmt;
    goto_stmt.kind = IC_GOTO;
    goto_stmt.operation.with_name.name = label_false;
    push_intercode(goto_stmt);
  } else if (
    exp->num_childs == 2
    && strcmp(exp->child->name, "NOT") == 0
    && strcmp(exp->child->next->name, "Exp") == 0
  ) {
    translate_Cond(exp->child->next, label_false, label_true);
  } else if (
    exp->num_childs == 3
    && strcmp(exp->child->name, "Exp") == 0
    && strcmp(exp->child->next->name, "AND") == 0
    && strcmp(exp->child->next->next->name, "Exp") == 0
  ) {
    char *label_temp = new_label();
    intercode_t label_temp_stmt;
    label_temp_stmt.kind = IC_LABEL;
    label_temp_stmt.operation.with_name.name = label_temp;

    translate_Cond(exp->child, label_temp, label_false);
    push_intercode(label_temp_stmt);
    translate_Cond(exp->child->next->next, label_true, label_false);
  } else if (
    exp->num_childs == 3
    && strcmp(exp->child->name, "Exp") == 0
    && strcmp(exp->child->next->name, "OR") == 0
    && strcmp(exp->child->next->next->name, "Exp") == 0
  ) {
    char *label_temp = new_label();
    intercode_t label_temp_stmt;
    label_temp_stmt.kind = IC_LABEL;
    label_temp_stmt.operation.with_name.name = label_temp;

    translate_Cond(exp->child, label_true, label_temp);
    push_intercode(label_temp_stmt);
    translate_Cond(exp->child->next->next, label_true, label_false);
  } else {
    operand_t op = translate_Exp(exp);

    intercode_t if_stmt;
    if_stmt.kind = IC_IF_GOTO;
    if_stmt.operation.if_goto.label = label_true;
    if_stmt.operation.if_goto.left = op;
    if_stmt.operation.if_goto.op = "!=";
    if_stmt.operation.if_goto.right.kind = VARKIND_CONSTANT;
    if_stmt.operation.if_goto.right.name = new_const(0);
    push_intercode(if_stmt);

    intercode_t goto_stmt;
    goto_stmt.kind = IC_GOTO;
    goto_stmt.operation.with_name.name = label_false;
    push_intercode(goto_stmt);
  }
  DEBUG("End Cond at line %d.\n", exp->lineno);
}

operand_t translate_Exp(syntax_node_t *exp) {
  DEBUG("Begin Exp at line %d.\n", exp->lineno);
  operand_t result;
  if (
    exp->num_childs == 1
    && strcmp(exp->child->name, "ID") == 0
  ) {
    result.kind = VARKIND_VARIABLE;
    result.name = exp->child->value;
  } else if (
    exp->num_childs == 1
    && strcmp(exp->child->name, "INT") == 0
  ) {
    result.kind = VARKIND_CONSTANT;
    result.name = new_const(atoi(exp->child->value));
  } else if (
    exp->num_childs == 4
    && strcmp(exp->child->name, "Exp") == 0
    && strcmp(exp->child->next->name, "LB") == 0
    && strcmp(exp->child->next->next->name, "Exp") == 0
    && strcmp(exp->child->next->next->next->name, "RB") == 0
  ) {
    operand_t left = translate_Exp(exp->child);
    operand_t index = translate_Exp(exp->child->next->next);
    left.kind = VARKIND_ADDRESS;

    char *index_temp = new_temp();
    char *temp = new_temp();
    result.kind = VARKIND_ARRADDRESS;
    result.name = temp;

    intercode_t calc_index;
    calc_index.kind = IC_BINOP;
    calc_index.operation.binop.result.kind = VARKIND_VARIABLE;
    calc_index.operation.binop.result.name = index_temp;
    calc_index.operation.binop.op1 = index;
    calc_index.operation.binop.op2.kind = VARKIND_CONSTANT;
    calc_index.operation.binop.op2.name = new_const(4);
    calc_index.operation.binop.op = "*";
    push_intercode(calc_index);

    intercode_t calc_addr;
    calc_addr.kind = IC_BINOP;
    calc_addr.operation.binop.result = result;
    calc_addr.operation.binop.result.kind = VARKIND_ADDRESS;
    calc_addr.operation.binop.op1 = left;
    calc_addr.operation.binop.op2 = calc_index.operation.binop.result;
    calc_addr.operation.binop.op = "+";
    push_intercode(calc_addr);
  } else if (
    (
      exp->num_childs == 3
      && strcmp(exp->child->name, "ID") == 0
      && strcmp(exp->child->next->name, "LP") == 0
      && strcmp(exp->child->next->next->name, "RP") == 0
    )
    || (
      exp->num_childs == 4
      && strcmp(exp->child->name, "ID") == 0
      && strcmp(exp->child->next->name, "LP") == 0
      && strcmp(exp->child->next->next->name, "Args") == 0
      && strcmp(exp->child->next->next->next->name, "RP") == 0
    )
  ) {
    if (strcmp(exp->child->value, "read") == 0) {
      result.kind = VARKIND_VARIABLE;
      result.name = new_temp();
      intercode_t read_stmt;
      read_stmt.kind = IC_READ;
      read_stmt.operation.with_operand.operand = result;
      push_intercode(read_stmt);
    } else if (strcmp(exp->child->value, "write") == 0) {
      result = translate_Exp(exp->child->next->next->child);
      intercode_t write_stmt;
      write_stmt.kind = IC_WRITE;
      write_stmt.operation.with_operand.operand = result;
      push_intercode(write_stmt);
    } else {
      result.kind = VARKIND_VARIABLE;
      result.name = new_temp();
      translate_Args(exp->child->next->next);

      intercode_t call_stmt;
      call_stmt.kind = IC_CALL;
      call_stmt.operation.call.func_name = exp->child->value;
      call_stmt.operation.call.operand = result;
      push_intercode(call_stmt);
    }
  } else if (
    exp->num_childs == 2
    && strcmp(exp->child->name, "MINUS") == 0
    && strcmp(exp->child->next->name, "Exp") == 0
  ) {
    operand_t op = translate_Exp(exp->child->next);
    result.kind = op.kind;
    result.name = new_temp();

    intercode_t calc_stmt;
    calc_stmt.kind = IC_BINOP;
    calc_stmt.operation.binop.result = result;
    calc_stmt.operation.binop.op1.kind = VARKIND_CONSTANT;
    calc_stmt.operation.binop.op1.name = new_const(0);
    calc_stmt.operation.binop.op2 = op;
    calc_stmt.operation.binop.op = "-";
    push_intercode(calc_stmt);
  } else if (
    exp->num_childs == 3
    && strcmp(exp->child->name, "LP") == 0
    && strcmp(exp->child->next->name, "Exp") == 0
    && strcmp(exp->child->next->next->name, "RP") == 0
  ) {
    result = translate_Exp(exp->child->next);
  } else if (
    exp->num_childs == 3
    && strcmp(exp->child->name, "Exp") == 0
    && (
      strcmp(exp->child->next->name, "PLUS") == 0
      || strcmp(exp->child->next->name, "MINUS") == 0
      || strcmp(exp->child->next->name, "STAR") == 0
      || strcmp(exp->child->next->name, "DIV") == 0
    )
    && strcmp(exp->child->next->next->name, "Exp") == 0
  ) {
    operand_t left = translate_Exp(exp->child);
    operand_t right = translate_Exp(exp->child->next->next);
    result.kind = VARKIND_VARIABLE;
    result.name = new_temp();

    intercode_t calc_stmt;
    calc_stmt.kind = IC_BINOP;
    calc_stmt.operation.binop.result = result;
    calc_stmt.operation.binop.op1 = left;
    calc_stmt.operation.binop.op2 = right;
    calc_stmt.operation.binop.op = exp->child->next->value;
    push_intercode(calc_stmt);
  } else if (
    (
      exp->num_childs == 2
      && strcmp(exp->child->name, "NOT") == 0
      && strcmp(exp->child->next->name, "Exp") == 0
    ) || (
      exp->num_childs == 3
      && strcmp(exp->child->name, "Exp") == 0
      && (
        strcmp(exp->child->next->name, "RELOP") == 0
        || strcmp(exp->child->next->name, "AND") == 0
        || strcmp(exp->child->next->name, "OR") == 0
      ) && strcmp(exp->child->next->next->name, "Exp") == 0
    )
  ) {
    char *label1 = new_label();
    char *label2 = new_label();
    operand_t op = translate_Exp(exp->child->next);
    result.kind = VARKIND_VARIABLE;
    result.name = new_temp();

    intercode_t init;
    init.kind = IC_ASSIGN;
    init.operation.assign.left = result;
    init.operation.assign.right.kind = VARKIND_CONSTANT;
    init.operation.assign.right.name = new_const(0);
    push_intercode(init);
    translate_Cond(exp, label1, label2);

    intercode_t label1_stmt;
    label1_stmt.kind = IC_LABEL;
    label1_stmt.operation.with_name.name = label1;
    push_intercode(label1_stmt);

    intercode_t assign1_stmt;
    assign1_stmt.kind = IC_ASSIGN;
    assign1_stmt.operation.assign.left = result;
    assign1_stmt.operation.assign.right.kind = VARKIND_CONSTANT;
    assign1_stmt.operation.assign.right.name = new_const(1);
    push_intercode(assign1_stmt);

    intercode_t label2_stmt;
    label2_stmt.kind = IC_LABEL;
    label2_stmt.operation.with_name.name = label2;
    push_intercode(label2_stmt);
  } else if (
    exp->num_childs == 3
    && strcmp(exp->child->name, "Exp") == 0
    && strcmp(exp->child->next->name, "ASSIGNOP") == 0
    && strcmp(exp->child->next->next->name, "Exp") == 0
  ) {
    operand_t left = translate_Exp(exp->child);
    operand_t right = translate_Exp(exp->child->next->next);
    result = left;

    intercode_t assign_stmt;
    assign_stmt.kind = IC_ASSIGN;
    assign_stmt.operation.assign.left = left;
    assign_stmt.operation.assign.right = right;
    push_intercode(assign_stmt);
  }
  DEBUG("End Exp at line %d.\n", exp->lineno);
  return result;
}

void translate_Args(syntax_node_t *args) {
  DEBUG("Begin Args at line %d.\n", args->lineno);
  if (strcmp(args->name, "Args") != 0) {
    return;
  }

  syntax_node_t *node = args;
  operands_t *ops = NULL;
  while (node != NULL) {
    operand_t op = translate_Exp(node->child);
    push_var(&ops, op);
    if (node->num_childs > 1) {
      node = node->child->next->next;
    } else {
      node = NULL;
    }
  }

  if (ops == NULL) {
    return;
  }
  operands_t *op = ops;
  do {
    intercode_t arg_stmt;
    arg_stmt.kind = IC_ARG;
    arg_stmt.operation.with_operand.operand = op->operand;
    push_intercode(arg_stmt);
    operands_t *temp = op;
    op = op->next;
    free(temp);
  } while (op != ops);

  DEBUG("End Args at line %d.\n", args->lineno);
}