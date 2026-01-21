%{
  #include "syntax_tree.h"
  #include "lex.yy.c"
  #include <string.h>
  extern int err_bison;
  extern bool vis[4096];
  syntax_node_t *root;
  void yyerror(const char *s);
%}
%define parse.error verbose

%union {
  syntax_node_t *node;
}

/** Tokens */
%token <node> INT
%token <node> FLOAT
%token <node> ID
%token <node> TYPE
%token <node> SEMI
%token <node> DOT
%token <node> COMMA
%token <node> RELOP
%token <node> ASSIGNOP
%token <node> PLUS MINUS STAR DIV
%token <node> AND OR NOT
%token <node> LP RP LB RB LC RC
%token <node> IF
%token <node> ELSE
%token <node> WHILE
%token <node> STRUCT
%token <node> RETURN

/*? High-level Definitions */
%type <node> Program ExtDefList ExtDef ExtDecList
/*? Specifiers */
%type <node> Specifier StructSpecifier OptTag Tag
/*? Declarators */
%type <node> VarDec FunDec VarList ParamDec
/*? Statements */
%type <node> CompSt StmtList Stmt
/*? Local Definitions */
%type <node> DefList Def DecList Dec
/*? Expressions */
%type <node> Exp Args

/** Precedence and Associativity */
%right ASSIGNOP
%left OR
%left AND
%left RELOP
%left PLUS MINUS
%left STAR DIV
%right NOT
%left DOT
%left LB RB
%left LP RP
%nonassoc ELSE

%%
/** High-level Definitions */
Program:
  ExtDefList                    { $$ = syntax_link(@$.first_line, "Program", 1, $1); root = $$; }
  ;
ExtDefList:
  ExtDef ExtDefList             { $$ = syntax_link(@$.first_line, "ExtDefList", 2, $1, $2); }
  | /* empty */                 { $$ = NULL; }
  ;
ExtDef:
  Specifier ExtDecList SEMI     { $$ = syntax_link(@$.first_line, "ExtDef", 3, $1, $2, $3); }
  | Specifier SEMI              { $$ = syntax_link(@$.first_line, "ExtDef", 2, $1, $2); }
  | Specifier FunDec CompSt     { $$ = syntax_link(@$.first_line, "ExtDef", 3, $1, $2, $3); }
  | Specifier FunDec SEMI       { $$ = syntax_link(@$.first_line, "ExtDef", 3, $1, $2, $3); }
  | error SEMI                  {}
  | Specifier error SEMI        {}
  | error Specifier SEMI        {}
  ;
ExtDecList:
  VarDec                        { $$ = syntax_link(@$.first_line, "ExtDecList", 1, $1); }
  | VarDec COMMA ExtDecList     { $$ = syntax_link(@$.first_line, "ExtDecList", 3, $1, $2, $3); }
  | VarDec error ExtDecList     {}
  | error                       {}
  ;

/** Specifiers */
Specifier:
  TYPE                          { $$ = syntax_link(@$.first_line, "Specifier", 1, $1); }
  | StructSpecifier             { $$ = syntax_link(@$.first_line, "Specifier", 1, $1); }
  | error                       {}
  ;
StructSpecifier:
  STRUCT OptTag LC DefList RC   { $$ = syntax_link(@$.first_line, "StructSpecifier", 5, $1, $2, $3, $4, $5); }
  | STRUCT Tag                  { $$ = syntax_link(@$.first_line, "StructSpecifier", 2, $1, $2); }
  ;
OptTag:
  ID                            { $$ = syntax_link(@$.first_line, "OptTag", 1, $1); }
  | /* empty */                 { $$ = NULL; }
  ;
Tag:
  ID                            { $$ = syntax_link(@$.first_line, "Tag", 1, $1); }
  ;

/** Declarators */
VarDec:
  ID                            { $$ = syntax_link(@$.first_line, "VarDec", 1, $1); }
  | VarDec LB INT RB            { $$ = syntax_link(@$.first_line, "VarDec", 4, $1, $2, $3, $4); }
  | VarDec LB error RB          {}
  ;
FunDec:
  ID LP VarList RP              { $$ = syntax_link(@$.first_line, "FunDec", 4, $1, $2, $3, $4); }
  | ID LP RP                    { $$ = syntax_link(@$.first_line, "FunDec", 3, $1, $2, $3); }
  | error LP VarList RP         {}
  ;
VarList:
  ParamDec COMMA VarList        { $$ = syntax_link(@$.first_line, "VarList", 3, $1, $2, $3); }
  | ParamDec                    { $$ = syntax_link(@$.first_line, "VarList", 1, $1); }
  | error                       {}
  ;
ParamDec:
  Specifier VarDec              { $$ = syntax_link(@$.first_line, "ParamDec", 2, $1, $2); }
  ;

/** Statements */
CompSt:
  LC DefList StmtList RC        { $$ = syntax_link(@$.first_line, "CompSt", 4, $1, $2, $3, $4); }
  ;
StmtList:
  Stmt StmtList                 { $$ = syntax_link(@$.first_line, "StmtList", 2, $1, $2); }
  | /* empty */                 { $$ = NULL; }
  ;
Stmt:
  Exp SEMI                      { $$ = syntax_link(@$.first_line, "Stmt", 2, $1, $2); }
  | CompSt                      { $$ = syntax_link(@$.first_line, "Stmt", 1, $1); }
  | RETURN Exp SEMI             { $$ = syntax_link(@$.first_line, "Stmt", 3, $1, $2, $3); }
  | IF LP Exp RP Stmt           { $$ = syntax_link(@$.first_line, "Stmt", 5, $1, $2, $3, $4, $5); }
  | IF LP Exp RP Stmt ELSE Stmt { $$ = syntax_link(@$.first_line, "Stmt", 7, $1, $2, $3, $4, $5, $6, $7); }
  | WHILE LP Exp RP Stmt        { $$ = syntax_link(@$.first_line, "Stmt", 5, $1, $2, $3, $4, $5); }
  | error SEMI                  {}
  | Exp error SEMI              {}
  | RETURN Exp error            {}
  ;

/** Local Definitions */
DefList:
  Def DefList                   { $$ = syntax_link(@$.first_line, "DefList", 2, $1, $2); }
  | /* empty */                 { $$ = NULL; }
  ;
Def:
  Specifier DecList SEMI        { $$ = syntax_link(@$.first_line, "Def", 3, $1, $2, $3); }
  | Specifier DecList error     {}
  ;
DecList:
  Dec                           { $$ = syntax_link(@$.first_line, "DecList", 1, $1); }
  | Dec COMMA DecList           { $$ = syntax_link(@$.first_line, "DecList", 3, $1, $2, $3); }
  ;
Dec:
  VarDec                        { $$ = syntax_link(@$.first_line, "Dec", 1, $1); }
  | VarDec ASSIGNOP Exp         { $$ = syntax_link(@$.first_line, "Dec", 3, $1, $2, $3); }
  ;

/** Expressions */
Exp:
  Exp ASSIGNOP Exp              { $$ = syntax_link(@$.first_line, "Exp", 3, $1, $2, $3); }
  | Exp AND Exp                 { $$ = syntax_link(@$.first_line, "Exp", 3, $1, $2, $3); }
  | Exp OR Exp                  { $$ = syntax_link(@$.first_line, "Exp", 3, $1, $2, $3); }
  | Exp RELOP Exp               { $$ = syntax_link(@$.first_line, "Exp", 3, $1, $2, $3); }
  | Exp PLUS Exp                { $$ = syntax_link(@$.first_line, "Exp", 3, $1, $2, $3); }
  | Exp MINUS Exp               { $$ = syntax_link(@$.first_line, "Exp", 3, $1, $2, $3); }
  | Exp STAR Exp                { $$ = syntax_link(@$.first_line, "Exp", 3, $1, $2, $3); }
  | Exp DIV Exp                 { $$ = syntax_link(@$.first_line, "Exp", 3, $1, $2, $3); }
  | LP Exp RP                   { $$ = syntax_link(@$.first_line, "Exp", 3, $1, $2, $3); }
  | MINUS Exp                   { $$ = syntax_link(@$.first_line, "Exp", 2, $1, $2); }
  | NOT Exp                     { $$ = syntax_link(@$.first_line, "Exp", 2, $1, $2); }
  | ID LP Args RP               { $$ = syntax_link(@$.first_line, "Exp", 4, $1, $2, $3, $4); }
  | ID LP RP                    { $$ = syntax_link(@$.first_line, "Exp", 3, $1, $2, $3); }
  | Exp LB Exp RB               { $$ = syntax_link(@$.first_line, "Exp", 4, $1, $2, $3, $4); }
  | Exp DOT ID                  { $$ = syntax_link(@$.first_line, "Exp", 3, $1, $2, $3); }
  | ID                          { $$ = syntax_link(@$.first_line, "Exp", 1, $1); }
  | INT                         { $$ = syntax_link(@$.first_line, "Exp", 1, $1); }
  | FLOAT                       { $$ = syntax_link(@$.first_line, "Exp", 1, $1); }
  | Exp ASSIGNOP error          {}
  | Exp AND error               {}
  | Exp OR error                {}
  | Exp RELOP error             {}
  | Exp PLUS error              {}
  | Exp MINUS error             {}
  | Exp STAR error              {}
  | Exp DIV error               {}
  | LP error RP                 {}
  | MINUS error                 {}
  | NOT error                   {}
  | ID LP error RP              {}
  | Exp LB error RB             {}
  | ID error                    {}
  | INT error                   {}
  | FLOAT error                 {}
  | Exp error                   {}
  | INT DOT ID                  {yyerror("syntax error."); YYERROR;}
  | error                       {}
  ;
Args:
  Exp COMMA Args                { $$ = syntax_link(@$.first_line, "Args", 3, $1, $2, $3); }
  | Exp                         { $$ = syntax_link(@$.first_line, "Args", 1, $1); }
  ;
%%

void yyerror(const char *s) {
  if (vis[yylineno]) {
    return;
  }
  vis[yylineno] = true;
  err_bison = true;
  printf("Error type B at Line %d: %s\n", yylineno, s);
}
