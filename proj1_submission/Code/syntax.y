%code requires{
    typedef struct TreeNode TreeNode; 
}

%union {
    int int_value;
    float float_value;
    char* string_value;
    TreeNode* node_value;
}

%code{
    #include "lex.yy.c"
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>

    void yyerror(const char* s);
    extern int vis[4096];

    typedef struct TreeNode{
        char* name;
        int lineno;
        char* value;
        struct TreeNode* child;
        struct TreeNode* sibling;
    }TreeNode;

    TreeNode* create_node(const char* name, int lineno);
    void add_child(TreeNode* parent, TreeNode* child);
    void add_sibling(TreeNode* node, TreeNode* sibling);
    void print_tree(TreeNode* root, int indent);
    void free_tree(TreeNode* root);

    TreeNode* create_binary_op(const char* op, TreeNode* left, TreeNode* right, int lineno);
    TreeNode* create_unary_op(const char* op, TreeNode* operand, int lineno);
    TreeNode* create_func_call(const char* func_name, TreeNode* args, int lineno);
    TreeNode* create_array_access(TreeNode* array, TreeNode* index, int lineno);
    TreeNode* create_struct_access(TreeNode* structure, const char* field, int lineno);
    TreeNode* create_id_node(const char* id, int lineno);
    TreeNode* create_int_node(int value, int lineno);
    TreeNode* create_float_node(float value, int lineno);

    TreeNode* root = NULL;
    int syntax_error = 0;
}
%define parse.error verbose
%locations

%token <int_value> INT
%token <float_value> FLOAT 
%token <string_value> ID TYPE 
%token PLUS MINUS STAR DIV
%token ASSIGNOP RELOP
%token COMMA SEMI LP RP LC RC DOT LB RB
%token IF ELSE WHILE RETURN STRUCT

%type <node_value> Program ExtDefList ExtDef Specifier StructSpecifier
%type <node_value> OptTag Tag ExtDecList VarDec FunDec VarList ParamDec
%type <node_value> CompSt StmtList Stmt DefList Def DecList Dec Exp Args

%start Program

%left COMMA
%right ASSIGNOP
%left OR
%left AND
%left RELOP
%left PLUS MINUS
%left STAR DIV
%right NOT

%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE

%%
Program:ExtDefList {
    $$ = create_node("Program", @1.first_line);
    root = $$;
    add_child($$, $1);
}
;

ExtDefList: ExtDef ExtDefList{
    $$ = create_node("ExtDefList",@1.first_line);
    add_child($$,$1);
    if($2) add_child($$,$2);
}
|{
    $$ = NULL;
}
;

ExtDef: Specifier ExtDecList SEMI{
    $$ = create_node("ExtDef", @1.first_line);
    add_child($$,$1);
    add_child($$,$2);
    add_child($$,create_node("SEMI",-1));
}
| Specifier SEMI{
    $$ = create_node("ExtDef",@1.first_line);
    add_child($$,$1);
    add_child($$,create_node("SEMI",-1));
}
| Specifier FunDec CompSt{
    $$ = create_node("ExtDef", @1.first_line);
    add_child($$, $1);
    add_child($$, $2);
    add_child($$, $3);
}
| error SEMI{
    $$ = create_node("ERROR", -1);
}
| Specifier error SEMI{
    $$ = create_node("ERROR", -1);
}
| error Specifier SEMI{
    $$ = create_node("ERROR", -1);
}
;

ExtDecList: VarDec{
    $$ = create_node("ExtDecList", @1.first_line);
    add_child($$, $1);
}
| VarDec COMMA ExtDecList{
    $$ = create_node("ExtDecList", @1.first_line);
    add_child($$, $1);
    add_child($$, create_node("COMMA",-1));
    add_child($$, $3);
}
| VarDec error ExtDecList{
    $$ = create_node("ERROR", -1);
}
| error {
    $$ = create_node("ERROR", -1);
}
;

Specifier: TYPE{
    $$ = create_node("Specifier", @1.first_line);
    TreeNode* temp = create_node("TYPE",-1);
    if($1) temp->value = strdup($1);
    add_child($$, temp);
}
| StructSpecifier{
    $$ = create_node("Specifier", @1.first_line);
    add_child($$, $1);
}
| error{
    $$ = create_node("ERROR", -1);
}
;

StructSpecifier: STRUCT OptTag LC DefList RC{
    $$ = create_node("StructSpecifier", @1.first_line);
    add_child($$, create_node("STRUCT", -1));
    add_child($$, $2);
    add_child($$, create_node("LC", -1));
    add_child($$, $4);
    add_child($$, create_node("RC", -1));
}
| STRUCT OptTag LC error RC{
    $$ = create_node("ERROR", -1);
}
| STRUCT Tag{
    $$ = create_node("StructSpecifier", @1.first_line);
    add_child($$, create_node("STRUCT", -1));
    add_child($$, $2);
}
;

OptTag: ID{
    $$ = create_node("OptTag", @1.first_line);
    TreeNode* temp = create_node("ID", -1);
    temp->value = strdup($1);
    add_child($$, temp);
}
| {
    $$ = NULL;
}
;

Tag: ID{
    $$ = create_node("Tag", @1.first_line);
    TreeNode* temp = create_node("ID", -1);
    temp->value = strdup($1);
    add_child($$, temp);
}
;

VarDec: ID{
    $$ = create_node("VarDec", @1.first_line);
    TreeNode* temp = create_node("ID", -1);
    temp->value = strdup($1);
    add_child($$, temp);
}
| VarDec LB INT RB{
    $$ = create_node("VarDec", @1.first_line);
    add_child($$, $1);
    add_child($$, create_node("LB", -1));
    TreeNode* temp = create_node("INT", -1);
    char buffer[32];
    sprintf(buffer, "%d", $3);
    temp->value = strdup(buffer);
    add_child($$, temp);
    add_child($$, create_node("RB", -1));
}
| VarDec LB INT error RB{
    $$ = create_node("ERROR", -1);
}
;

FunDec: ID LP VarList RP{
    $$ = create_node("FunDec", @1.first_line);
    TreeNode* temp = create_node("ID", -1);
    temp->value = strdup($1);
    add_child($$, temp);
    add_child($$, create_node("LP", -1));
    add_child($$, $3);
    add_child($$, create_node("RP", -1));
}
| ID LP error RP{
    $$ = create_node("ERROR", -1);
}
| ID LP RP{
    $$ = create_node("FunDec", @1.first_line);
    TreeNode* temp = create_node("ID", -1);
    temp->value = strdup($1);
    add_child($$, temp);
    add_child($$, create_node("LP", -1));
    add_child($$, create_node("RP", -1));
}
| error LP VarList RP{
    $$ = create_node("ERROR", -1);
}
;

VarList: ParamDec COMMA VarList{
    $$ = create_node("VarList", @1.first_line);
    add_child($$, $1);
    add_child($$, create_node("COMMA", -1));
    add_child($$, $3);
}
| ParamDec COMMA error{
    $$ = create_node("ERROR", -1);
}
| ParamDec{
    $$ = create_node("VarList", @1.first_line);
    add_child($$, $1);
}
| error {
    $$ = create_node("ERROR", -1);
}
;

ParamDec: Specifier VarDec{
    $$ = create_node("ParamDec", @1.first_line);
    add_child($$, $1);
    add_child($$, $2);
}
;

CompSt: LC DefList StmtList RC{
    $$ = create_node("CompSt", @1.first_line);
    add_child($$, create_node("LC", -1));
    add_child($$, $2);
    add_child($$, $3);
    add_child($$, create_node("RC", -1));
}
| LC error RC{$$ = create_node("ERROR", -1);
}
;

StmtList: Stmt StmtList{
    $$ = create_node("StmtList", @1.first_line);
    add_child($$, $1);
    add_child($$, $2);
}
| {
    $$ = NULL;
}
;

Stmt: Exp SEMI{
    $$ = create_node("Stmt", @1.first_line);
    add_child($$, $1);
    add_child($$, create_node("SEMI", -1));
}
| Exp error SEMI{
    $$ = create_node("ERROR", -1);
}
| CompSt{
    $$ = create_node("Stmt", @1.first_line);
    add_child($$, $1);
}
| RETURN Exp SEMI{
    $$ = create_node("Stmt", @1.first_line);
    add_child($$, create_node("RETURN", -1));
    add_child($$, $2);
    add_child($$, create_node("SEMI", -1));
}
| RETURN Exp error{ 
    $$ = create_node("ERROR", -1);
}
| IF LP Exp RP Stmt{
    $$ = create_node("Stmt", @1.first_line);
    add_child($$, create_node("IF", -1));
    add_child($$, create_node("LP", -1));
    add_child($$, $3);
    add_child($$, create_node("RP", -1));
    add_child($$, $5);
}
| IF LP Exp RP Stmt ELSE Stmt{
    $$ = create_node("Stmt", @1.first_line);
    add_child($$, create_node("IF", -1));
    add_child($$, create_node("LP", -1));
    add_child($$, $3);
    add_child($$, create_node("RP", -1));
    add_child($$, $5);
    add_child($$, create_node("ELSE", -1));
    add_child($$, $7);
}
| IF LP Exp RP error ELSE Stmt {
    $$ = create_node("ERROR", -1);
}
| WHILE LP Exp RP Stmt{
    $$ = create_node("Stmt", @1.first_line);
    add_child($$, create_node("WHILE", -1));
    add_child($$, create_node("LP", -1));
    add_child($$, $3);
    add_child($$, create_node("RP", -1));
    add_child($$, $5);
}
| WHILE LP Exp error RP Stmt{
    $$ = create_node("ERROR", -1);
}
| error SEMI{
    $$ = create_node("ERROR", -1);
}
| error RC{
    $$ = create_node("ERROR", -1);
}
| Exp error SEMI{
    $$ = create_node("ERROR", -1);
}
| RETURN Exp error{
    $$ = create_node("ERROR", -1);
}
;

DefList: Def DefList{
    $$ = create_node("DefList", @1.first_line);
    add_child($$, $1);
    add_child($$, $2);
}
| {
    $$ = NULL;
}
; 

Def: Specifier DecList SEMI{
    $$ = create_node("Def", @1.first_line);
    add_child($$, $1);
    add_child($$, $2);
    add_child($$, create_node("SEMI", -1));
}
| Specifier DecList error{
    $$ = create_node("ERROR", -1);
}
;

DecList: Dec{
    $$ = create_node("DecList", @1.first_line);
    add_child($$, $1);
}
| Dec COMMA DecList{
    $$ = create_node("DecList", @1.first_line);
    add_child($$, $1);
    add_child($$, create_node("COMMA", -1));
    add_child($$, $3);
}
| Dec COMMA error{
    $$ = create_node("ERROR", -1);
}
;

Dec: VarDec{
    $$ = create_node("Dec", @1.first_line);
    add_child($$, $1);    
}
| VarDec ASSIGNOP Exp{
    $$ = create_node("Dec", @1.first_line);
    add_child($$, $1);
    add_child($$, create_node("ASSIGNOP", -1));
    add_child($$, $3);
}
;

Exp: Exp ASSIGNOP Exp { $$ = create_binary_op("ASSIGNOP", $1, $3, @2.first_line); }
| Exp AND Exp         { $$ = create_binary_op("AND", $1, $3, @2.first_line); }
| Exp OR Exp          { $$ = create_binary_op("OR", $1, $3, @2.first_line); }
| Exp RELOP Exp       { $$ = create_binary_op("RELOP", $1, $3, @2.first_line); }
| Exp PLUS Exp        { $$ = create_binary_op("PLUS", $1, $3, @2.first_line); }
| Exp MINUS Exp       { $$ = create_binary_op("MINUS", $1, $3, @2.first_line); }
| Exp STAR Exp        { $$ = create_binary_op("STAR", $1, $3, @2.first_line); }
| Exp DIV Exp         { $$ = create_binary_op("DIV", $1, $3, @2.first_line); }
| LP Exp RP           { $$ = create_node("Exp", @2.first_line);
                        add_child($$,create_node("LP",-1));
                        add_child($$, $2);
                        add_child($$, create_node("RP", -1));  
                      }
| MINUS Exp           { $$ = create_unary_op("MINUS", $2, @1.first_line); }
| NOT Exp             { $$ = create_unary_op("NOT", $2, @1.first_line); }
| ID LP Args RP       { $$ = create_func_call($1, $3, @1.first_line); }
| ID LP RP            { $$ = create_func_call($1, NULL, @1.first_line); }
| Exp LB Exp RB       { $$ = create_array_access($1, $3, @2.first_line); }
| Exp DOT ID          { $$ = create_struct_access($1, $3, @2.first_line); }
| ID                  { $$ = create_id_node($1, @1.first_line); }
| INT                 { $$ = create_int_node($1, @1.first_line);}
| FLOAT               { $$ = create_float_node($1, @1.first_line); }
| Exp ASSIGNOP error          {$$ = create_node("ERROR", -1);}
| Exp AND error               {$$ = create_node("ERROR", -1);}
| Exp OR error                {$$ = create_node("ERROR", -1);}
| Exp RELOP error             {$$ = create_node("ERROR", -1);}
| Exp PLUS error              {$$ = create_node("ERROR", -1);}
| Exp MINUS error             {$$ = create_node("ERROR", -1);}
| Exp STAR error              {$$ = create_node("ERROR", -1);}
| Exp DIV error               {$$ = create_node("ERROR", -1);}
| LP error RP                 {$$ = create_node("ERROR", -1);}
| MINUS error                 {$$ = create_node("ERROR", -1);}
| NOT error                   {$$ = create_node("ERROR", -1);}
| ID LP error RP              {$$ = create_node("ERROR", -1);}
| Exp LB error RB             {$$ = create_node("ERROR", -1);}
| ID error                    {$$ = create_node("ERROR", -1);}
| INT error                   {$$ = create_node("ERROR", -1);}
| FLOAT error                 {$$ = create_node("ERROR", -1);}
| Exp error                   {$$ = create_node("ERROR", -1);}
| INT DOT ID                  {yyerror("syntax error."); YYERROR;}
| error               {$$ = create_node("ERROR", -1);}
;

Args: Exp COMMA Args {
    $$ = create_node("Args", @1.first_line);
    add_child($$, $1);
    add_child($$, create_node("COMMA", -1));
    add_child($$, $3);
}
| Exp {
    $$ = create_node("Args", @1.first_line);
    add_child($$, $1);
}
| error RP{
    yyerrok;
    {
        $$ = create_node("ERROR", -1);
    }
}
;

%%

void yyerror(const char* s){
    if(vis[yylineno]){
        return;
    }
    vis[yylineno] = 1;
    syntax_error = 1;
    int line = yylloc.first_line ? yylloc.first_line : yylineno;
    fprintf(stdout, "Error type B at Line %d: syntax error.\n",line);
}

TreeNode* create_node(const char* name, int lineno){
    TreeNode* node = (TreeNode*)malloc(sizeof(TreeNode));
    node->name = strdup(name);
    node->lineno = lineno;
    node->value = NULL;
    node->child = NULL;
    node->sibling = NULL;
    return node;
}

void add_child(TreeNode* parent, TreeNode* child){
    if(parent == NULL || child == NULL) return;

    if(parent->child == NULL){
        parent->child = child;
    }else{
        TreeNode* temp = parent->child;
        while(temp->sibling != NULL){
            temp = temp->sibling;
        }
        temp->sibling = child;
    }
}

void add_sibling(TreeNode* node, TreeNode* sibling){
    if(node == NULL || sibling == NULL) return;

    TreeNode* temp = node;
    while(temp->sibling != NULL){
        temp = temp->sibling;
    }
    temp->sibling = sibling;
}
    
void print_tree(TreeNode* root, int indent){
    if(root == NULL) return;

    for (int i = 0; i < indent; i++){
        printf("  ");
    }

    if(root->lineno > 0){
        printf("%s (%d)\n",root->name, root->lineno);
    } else if(root->value != NULL){
        if(strcmp(root->name, "TYPE") == 0){
            printf("TYPE: %s\n", root->value);
        } else if (strcmp(root->name, "ID") == 0) {
            printf("ID: %s\n", root->value);
        } else if (strcmp(root->name, "INT") == 0) {
            printf("INT: %s\n", root->value);
        } else if (strcmp(root->name, "FLOAT") == 0) {
            printf("FLOAT: %s\n", root->value);
        } else {
            printf("%s: %s\n", root->name, root->value);
        }
    } else{
        printf("%s\n",root->name);
    }

    print_tree(root->child, indent+1);
    print_tree(root->sibling, indent);
}
    
void free_tree(TreeNode* root){
    if(root == NULL) return;

    free_tree(root->child);
    free_tree(root->sibling);

    free(root->name);
    if(root->value != NULL){
        free(root->value);
    }
    free(root);
}

TreeNode* create_binary_op(const char* op, TreeNode* left, TreeNode* right, int lineno){
    TreeNode* node = create_node("Exp", lineno);
    add_child(node, left);
    TreeNode* op_node = create_node(op,-1);
    add_child(node, op_node);
    add_child(node,right);
    return node;
}
    
TreeNode* create_unary_op(const char* op, TreeNode* operand, int lineno){
    TreeNode* node = create_node("Exp", lineno);
    TreeNode* op_node = create_node(op, -1);
    add_child(node,op_node);
    add_child(node,operand);
    return node;
}

TreeNode* create_func_call(const char* func_name, TreeNode* args, int lineno){
    TreeNode* node = create_node("Exp", lineno);
    TreeNode* id_node = create_node("ID", -1);
    id_node->value = strdup(func_name);
    add_child(node,id_node);
    add_child(node, create_node("LP",-1));
    if(args)add_child(node,args);
    add_child(node,create_node("RP", -1));
    return node;
}
    
TreeNode* create_array_access(TreeNode* array, TreeNode* index, int lineno){
    TreeNode* node = create_node("Exp", lineno);
    add_child(node, array);
    add_child(node,create_node("LB", -1));
    add_child(node, index);
    add_child(node,create_node("RB", -1));
    return node;
}

TreeNode* create_struct_access(TreeNode* structure, const char* field, int lineno){
    TreeNode* node = create_node("Exp", lineno);
    add_child(node, structure);
    add_child(node, create_node("DOT",-1));
    TreeNode* id_node = create_node("ID",-1);
    id_node->value = strdup(field);
    add_child(node,id_node);
    return node;
}

TreeNode* create_id_node(const char* id, int lineno){
    TreeNode* node = create_node("Exp", lineno);
    TreeNode* id_node = create_node("ID",-1);
    id_node->value = strdup(id);
    add_child(node,id_node);
    return node;
}

TreeNode* create_int_node(int value, int lineno){
    TreeNode* node = create_node("Exp", lineno);
    TreeNode* int_node = create_node("INT",-1);
    char buffer[32];
    sprintf(buffer, "%d",value);
    int_node->value = strdup(buffer);
    add_child(node,int_node);
    return node;
}

TreeNode* create_float_node(float value, int lineno){
    TreeNode* node = create_node("Exp", lineno);
    TreeNode* float_node = create_node("FLOAT",-1);
    char buffer[32];
    sprintf(buffer,"%f",value);
    float_node->value = strdup(buffer);
    add_child(node,float_node);
    return node;
}