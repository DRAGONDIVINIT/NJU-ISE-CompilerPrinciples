%{
  #include "syntax_tree.h"
  #include "syntax.tab.h"

  extern unsigned err_flex;
  extern bool vis[4096];
  int lines = 0;
  int yycolumn = 1;

  #define YY_USER_ACTION \
    yylloc.first_line = yylloc.last_line = yylineno; \
    yylloc.first_column = yycolumn; \
    yylloc.last_column = yycolumn + yyleng - 1; \
    yycolumn += yyleng;

  #define TOKEN(token_type, name) \
    yylval.node = syntax_create(yylineno, token_type, name, yytext)
  void lex_error(const char *fmt) {
    if (vis[yylineno]) {
      return;
    }
    vis[yylineno] = true;
    err_flex = true;
    printf(fmt, yylineno, yytext);
  }

  //#define FUCK(msg) //printf(msg)
%}

%option yylineno

FLOAT [0-9]+\.[0-9]+
INTEGER 0|([1-9][0-9]*)
IDENTIFIER [_a-zA-Z][_0-9a-zA-Z]*
RELOP ">"|"<"|">="|"<="|"=="|"!="
IF if
ELSE else
TYPE int|float
WHILE while
STRUCT struct
RETURN return
SPACE [ \t\f\n\r\v]

%%
"/*"                  {
  char c = input();
  int flag = 0;
  while(c != 0) {
    if(flag == 1) {
      if(c == '/') {
        flag = 2;
        break;
      }
      else{
        if(c != '*') {
          flag = 0;
        }
      }
    }
    else{
      if(c == '*') {
        flag = 1;
      }
    }
    c=input();
  }
  if(flag != 2) {
    printf("Error Type B at Line %d: Incomplete comment.\n", yylineno);
    vis[yylineno] = true;
  }
}  
"*/"                  {
  printf("Error Type B at Line %d: syntax error.\n", yylineno);
  vis[yylineno] = true;
}

"//"                  {
  char c = input();
  while(c != '\n')
  c = input();
}
{SPACE}+              { /* Ignore */ }
";"                   { TOKEN(TOKEN_OTHER, "SEMI");  return SEMI; }
","                   { TOKEN(TOKEN_OTHER, "COMMA");  return COMMA; }
"="                   { TOKEN(TOKEN_OTHER, "ASSIGNOP");  return ASSIGNOP; }
{RELOP}               { TOKEN(TOKEN_OTHER, "RELOP");  return RELOP; }
"+"                   { TOKEN(TOKEN_OTHER, "PLUS");  return PLUS; }
"-"                   { TOKEN(TOKEN_OTHER, "MINUS");  return MINUS; }
"*"                   { TOKEN(TOKEN_OTHER, "STAR");  return STAR; }
"/"                   { TOKEN(TOKEN_OTHER, "DIV");  return DIV; }
"&&"                  { TOKEN(TOKEN_OTHER, "AND");  return AND; }
"||"                  { TOKEN(TOKEN_OTHER, "OR");  return OR; }
"."                   { TOKEN(TOKEN_OTHER, "DOT");  return DOT; }
"!"                   { TOKEN(TOKEN_OTHER, "NOT");  return NOT; }
"("                   { TOKEN(TOKEN_OTHER, "LP");  return LP; }
")"                   { TOKEN(TOKEN_OTHER, "RP");  return RP; }
"["                   { TOKEN(TOKEN_OTHER, "LB");  return LB; }
"]"                   { TOKEN(TOKEN_OTHER, "RB");  return RB; }
"{"                   { TOKEN(TOKEN_OTHER, "LC");  return LC; }
"}"                   { TOKEN(TOKEN_OTHER, "RC");  return RC; }
{STRUCT}              { TOKEN(TOKEN_OTHER, "STRUCT");  return STRUCT; }
{RETURN}              { TOKEN(TOKEN_OTHER, "RETURN");  return RETURN; }
{IF}                  { TOKEN(TOKEN_OTHER, "IF");  return IF; }
{ELSE}                { TOKEN(TOKEN_OTHER, "ELSE");  return ELSE; }
{WHILE}               { TOKEN(TOKEN_OTHER, "WHILE");  return WHILE; }
{TYPE}                { TOKEN(TOKEN_TYPE, "TYPE");  return TYPE; }
{INTEGER}             { TOKEN(TOKEN_INT, "INT");  return INT; }
{FLOAT}               { TOKEN(TOKEN_FLOAT, "FLOAT");  return FLOAT; }
{IDENTIFIER}          { TOKEN(TOKEN_ID, "ID");  return ID; }

.                     { lex_error("Error type A at Line %d: Mysterious character \"%s\".\n"); }
%%
