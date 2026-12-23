 %{
  #include <stdio.h>
  #include <ctype.h>
  #include <string.h>
  
  #include "ast.h"
  #include "semantic.h"
  #include "codegen.h"
  #include "tabsymb.h"
    
  extern int yylex();
  static void print_file_error(char * s, char *errmsg);
  void yyerror(const char * s);
  ast* arbre;
  char srcname[64];
  char exename[64] = "a.ram";
  FILE * exefile;
%}
//dans l'union on met ce que peut etre un $$
%union{
  int nb;
  ast* ptr;
  char id[32];
 };

%define parse.error detailed
%locations

%token <nb> NB
%token <id> ID
%token VAR TQ FAIRE FTQ DEBUT FIN ALGO MAIN RETOUR SI ALORS SINON FSI
%token EGAL "==" DIFF "!=" INF "<" SUP ">" INFEG "<=" SUPEG ">="
//type que prendre exp
%type <ptr> EXP AFF Instruction Liste_Instruction Liste_Declaration Declaration Liste_Initialisation Initialisation TANTQUE ListeDeclaG CONDITION
%type <ptr> ListeFonction Fonction Parametre ListeArgument ProgMAIN PROG

%right '='
%left "==" "!=" "<" ">" "<=" ">="
%left '+''-'
%left '*''/''%'

%start PROG

%%

PROG : ListeDeclaG ListeFonction ProgMAIN {arbre = CreerProg($1,$2,$3);}
;

ListeDeclaG : Declaration ListeDeclaG {$$ = CreerNoeudListeInit($1,$2); }
| { $$ = NULL; }
;

ListeFonction : ListeFonction Fonction{ $$ = CreerNoeudLF($1,$2);}
		//afin d'empecher l'hesitation du parser 
| { $$ = NULL; }
;

Fonction : ALGO ID'('Parametre')'
           Liste_Declaration
           DEBUT
           Liste_Instruction
           RETOUR EXP
           FIN
{ $$ = CreerNoeudFonction($2,$4,$6,$8,$10); }
;

Parametre : ID ',' Parametre { $$ = CreerNoeudParam($1,$3); }
| ID { $$ = CreerNoeudParam($1,NULL); }
| { $$ = NULL;} 
;

ListeArgument : EXP ',' ListeArgument { $$ = CreerNoeudArg($1,$3); }
| EXP { $$ = CreerNoeudArg($1,NULL);} 
| { $$ = NULL;} 
;

ProgMAIN: ALGO MAIN'('')'
      Liste_Declaration
      DEBUT
      Liste_Instruction
      FIN
{$$ = CreerNoeudMain($5,$7);}

;

Liste_Declaration: Declaration Liste_Declaration{$$ = CreerNoeudListeInit($1,$2);}
| { $$ = NULL; }
;

Declaration : VAR Liste_Initialisation';'{$$ = $2;}
;

Liste_Initialisation : Initialisation { $$ = CreerNoeudListeInit($1,NULL); }
| Initialisation ',' Liste_Initialisation { $$ = CreerNoeudListeInit($1,$3);}
;

Initialisation : ID {$$ = CreerNoeudInitialisation($1,NULL);}
| ID '=' EXP {$$ = CreerNoeudInitialisation($1,$3);}
;

Liste_Instruction: Instruction  Liste_Instruction {$$ = CreerNoeudLI($1,$2);}
| { $$ = NULL; }
;

Instruction : AFF';' {$$ = $1;}
| TANTQUE {$$ = $1;}
| CONDITION {$$ = $1;}
;

//rajouter le TQ
//pour le parsesr comparaison deux caracteres %left: equ, donc dans la grammaire EXP EQU EXP
//OU RACOURCI EQU "=="
//voir si definir le token avant 

TANTQUE : TQ EXP FAIRE Liste_Instruction FTQ {$$ = CreerNoeudTQ($2,$4);}
;
CONDITION : SI EXP ALORS Liste_Instruction FSI {$$ = CreerNoeudSi($2, CreerNoeudSiCorps($4, NULL));}
| SI EXP ALORS Liste_Instruction SINON Liste_Instruction FSI {$$ = CreerNoeudSi($2, CreerNoeudSiCorps($4, $6));}
;
EXP : NB {$$ = CreerFeuilleNB($1);}
| ID'('ListeArgument')' {$$ = CreerNoeudAppel($1,$3);}
| ID { $$ = CreerFeuilleID($1);}
| EXP '+' EXP {$$ = CreerNoeud('+',$1,$3);}
| EXP '*' EXP {$$ = CreerNoeud('*',$1,$3);}
| EXP '-' EXP {$$ = CreerNoeud('-',$1,$3);}
| EXP '/' EXP {$$ = CreerNoeud('/',$1,$3);}
| EXP '%' EXP {$$ = CreerNoeud('%',$1,$3);}
| '('EXP')' {$$ = $2;}
| EXP "==" EXP {$$ = CreerNoeudComp("==", $1, $3);}
| EXP "!=" EXP {$$ = CreerNoeudComp("!=", $1, $3);}
| EXP "<" EXP {$$ = CreerNoeudComp("<", $1, $3);}
| EXP ">" EXP {$$ = CreerNoeudComp(">", $1, $3);}
| EXP "<=" EXP {$$ = CreerNoeudComp("<=", $1, $3);}
| EXP ">=" EXP {$$ = CreerNoeudComp(">=", $1, $3);}
;

AFF : ID '=' EXP {$$ = CreerNoeudAFF('=',$3,$1);}

;
//pour tester on fait ./arc nom_fichier_test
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
  if (argc == 4 && strcmp("-o", argv[2]) == 0) {
    strcpy(exename, argv[3]);
  }
  if (argc == 3){
    strcpy(exename, argv[2]);
  }
  yyparse();
  PrintAst(arbre);
  semantic(arbre);
  afficher_tables(liste);
  exefile = fopen(exename,"w");
  if (exefile == NULL) {
    print_file_error(argv[0], "Impossible de creer le fichier");
    exit(1);
  }
  codegen(arbre);
  fclose(exefile);
  liberer_tables(liste);
  FreeAst(arbre);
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


//ordre etape : rajouter les operateur dans ast.c les appeler dans ast.h modifier le parser pour adapter à la grammaire et modifier le lexer puis appeler ./arc src/test.algo
