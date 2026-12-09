%{
  #include <stdio.h>
  #include <ctype.h>
  #include <string.h>

  #include "ast.h"
  #include "semantic.h"

  extern int yylex();
  static void print_file_error(char * s, char *errmsg);

  void yyerror(const char * s);

  char srcname[64];
  char exename[64] = "a.out";
  FILE * exefile;

%}

%union{
  int nb;
  ast *ptr;
  char id[32];
 };

%define parse.error detailed
%locations

%token <nb> NB
%token <id> ID
%token VAR

%right '='
%left '+' '-'
%left '*' '/' '%'
%left '('

%start PROG

%type <ptr> EXP
%type <ptr> AFFECT
%type <ptr> L_INST INST
%type <ptr> DECLA
%type <ptr> L_INIT INIT

%%

PROG: DECLA L_INST {semantic($1); PrintAst($1); PrintAst($2); FreeAst($1);}

DECLA: VAR L_INIT ';' {$$ = $2;}

L_INIT: INIT ',' L_INIT {$$ = CreerNoeudDECLA($1, $3);}
| INIT {$$ = CreerNoeudDECLA($1, NULL);}

INIT: ID '=' EXP {$$ = CreerNoeudINIT($1, $3);}
| ID {$$ = CreerNoeudINIT($1, NULL);}

L_INST: INST {$$ = $1;}| INST L_INST {$$ = CreerNoeudLI($1, $2);}

INST: EXP ';'     {$$ = $1;}
| AFFECT       {$$ = $1;}

EXP : EXP '+' EXP         {$$ = CreerNoeudOP('+', $1, $3);}
| EXP '*' EXP             {$$ = CreerNoeudOP('*', $1, $3);}
| EXP '-' EXP             {$$ = CreerNoeudOP('-', $1, $3);}
| EXP '/' EXP             {$$ = CreerNoeudOP('/', $1, $3);}
| EXP '%' EXP             {$$ = CreerNoeudOP('%', $1, $3);}
| '('EXP')'               {$$ = $2;}
| ID                      {$$ = CreerFeuilleID($1);}
| NB                      {$$ = CreerFeuilleNB($1);}

AFFECT : ID '=' EXP ';'   {$$ = CreerNoeudAffect($1, $3);}

;

%%

int main( int argc, char * argv[] ) {
  extern FILE *yyin;

  if (argc > 1){
    strcpy(srcname, argv[1]);
    if ( (yyin = fopen(srcname,"r"))==NULL ){
      char errmsg[256];
      sprintf(errmsg,"fichier \x1b[1m\x1b[33m' %s '\x1b[0m introuvable",srcname);
      print_file_error(argv[0],errmsg);
      exit(1);
    }
  }  else {
    print_file_error(argv[0],"aucun fichier en entree");
    exit(1);
  }
  if (argc == 3){
    strcpy(exename, argv[2]);
  }
  exefile = fopen(exename,"w");
  yyparse();
  fclose(yyin);
}



static void print_file_error(char * prog, char *errmsg){
  fprintf(stderr,
	  "\x1b[1m%s:\x1b[0m \x1b[31m\x1b[1merreur fatale:\x1b[0m %s\nechec de la compilation\n",
	  prog, errmsg);
}

void yyerror(const char * s)
{
  fprintf(stderr, "\x1b[1m%s:%d:%d:\x1b[0m %s\n", srcname, yylloc.first_line, yylloc.first_column, s);
  exit(1);
}
