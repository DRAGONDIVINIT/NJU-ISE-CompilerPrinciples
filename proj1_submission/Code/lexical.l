%{
#include "syntax.tab.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

int yycolumn = 1;
int vis[4096] = {0};
int lexical_error = 0;

#define YY_USER_ACTION \
        yylloc.first_line = yylloc.last_line = yylineno; \
        yylloc.first_column = yycolumn; \
        yylloc.last_column = yycolumn + yyleng -1; \
        yycolumn += yyleng;

%}

digit      [0-9]
letter     [_a-zA-Z]
id         {letter}({letter}|{digit}){0,31}
hex        "0"[xX][0-9a-fA-F]+
octal      "0"[0-7]*
integer    [1-9]{digit}*
float      {digit}+\.{digit}*
whitespace [ \t\r\f\v]+
newline    \n

%option yylineno

%%

{whitespace} {}
{newline}    {yycolumn = 1;}

"/*" {
    int line = yylineno;
    if(!vis[yylineno]){
        printf("Error type B at Line %d: syntax error.\n",
            yylineno);
        vis[yylineno] = 1;
    }
    lexical_error = 1;
    int flag = 0;
    char c = input();
    while(flag != 2){
        if(yylineno != line){
            line = yylineno;
            printf("Error type B at Line %d: syntax error.\n",
            yylineno);
            vis[yylineno] = 1;
        }

        if(flag == 1){
            if(c == '/'){
                flag = 2;
                break;
            }
            else{
                flag = 0;
            }
        }
        else if(flag == 0){
            if(c == '*'){
                flag = 1;
            }
        }
        else{
            break;
        }
        c = input();
    }
}

{whitespace} {}
{newline}    {yycolumn = 1;}

{hex} {
    char* p = yytext + 2;
    int valid = 1;
    while(*p){
        if(!isxdigit(*p)){
            valid = 0;
            break;
        }
        p++;
    }
    if(valid){
        yylval.int_value = (int)strtol(yytext, NULL, 16);
        return INT;
    } else {
        if(!vis[yylineno]){
            printf("Error type A at Line %d: Illegal hexadecimal number '%s'.\n", yylineno, yytext);
            vis[yylineno] = 1;
        }
        lexical_error = 1;
    }
}

{octal} {
    char* p = yytext + 1;
    int valid = 1;
    while(*p){
        if(*p < '0' || *p > '7'){
            valid = 0;
            break;
        }
        p++;
    }
    if(valid){
        yylval.int_value = (int)strtol(yytext, NULL, 8);
        return INT;
    } else {
        if(!vis[yylineno]){
            printf("Error type A at Line %d: Illegal octal number '%s'.\n", yylineno, yytext);
            vis[yylineno] = 1;
        }
        lexical_error = 1;
    }
}

{integer} { yylval.int_value = atoi(yytext); return INT; }
{float}   { yylval.float_value = atof(yytext); return FLOAT; }

"int"     { yylval.string_value = strdup("int"); return TYPE; }
"float"   { yylval.string_value = strdup("float"); return TYPE; }
"if"      { return IF; }
"else"    { return ELSE; }
"while"   { return WHILE; }
"return"  { return RETURN; }
"struct"  { return STRUCT; }

"+"       { return PLUS; }
"-"       { return MINUS; }
"*"       { return STAR; }
"/"       { return DIV; }
"="       { return ASSIGNOP; }
"&&"      { return AND; }
"||"      { return OR; }
"."       { return DOT; }
"!"       { return NOT; }

">"       { return RELOP; }
"<"       { return RELOP; }
">="      { return RELOP; }
"<="      { return RELOP; }
"=="      { return RELOP; }
"!="      { return RELOP; }

";"       { return SEMI; }
","       { return COMMA; }
"("       { return LP; }
")"       { return RP; }
"["       { return LB; }
"]"       { return RB; }
"{"       { return LC; }
"}"       { return RC; }

{id}      { yylval.string_value = strdup(yytext); return ID; }

.         {
    if(!vis[yylineno]){
        printf("Error type A at Line %d: Mysterious character '%s'.\n", yylineno, yytext);
        vis[yylineno] = 1;
        lexical_error = 1;
    }
}

%%