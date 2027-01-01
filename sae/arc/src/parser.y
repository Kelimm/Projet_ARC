 %{
  #include <stdio.h>
  #include <ctype.h>
  #include <string.h>
  #include "ast.h"
  #include "semantic.h"
  #include "codegen.h"
  #include "tabsymb.h"
  #include "optimizer.h"
   #include "linker.h"
  extern int yylex();
  static void print_file_error(char * s, char *errmsg);
  void yyerror(const char * s);
  ast* arbre;
  char srcname[64];
  char exename[64] = "out.ram";
  FILE * exefile;
  int opti = 0;
  int mode_objet = 0; // 1 si -c pour generer un fichier objet relogeable (.o)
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
%token VAR TQ FAIRE FTQ DEBUT FIN ALGO EXTERN MAIN RETOUR SI ALORS SINON FSI VRAI FAUX ET OU NON
%token EGAL "==" DIFF "!=" INF "<" SUP ">" INFEG "<=" SUPEG ">="
//type que prendre exp
%type <ptr> EXP AFF Instruction Liste_Instruction Liste_Declaration Declaration Liste_Initialisation Initialisation TANTQUE ListeDeclaG CONDITION
%type <ptr> ListeFonction Fonction Parametre ListeArgument ProgMAIN PROG UNAIRE

%right '='
%left OU
%left ET
%left NON
%left "==" "!=" "<" ">" "<=" ">="
%left '+' '-'
%right '&'
%left '*' '/' '%'
%right '~'


%start PROG

%%

// main est optionnel pour pouvoir compiler un module seul qui ne fournit que des fonctions ou procedures
PROG : ListeDeclaG ListeFonction ProgMAIN {arbre = CreerProg($1,$2,$3);}
     | ListeDeclaG ListeFonction          {arbre = CreerProg($1,$2,NULL);}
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
{ $$ = CreerNoeudFonction($2,$4,$6,$8,$10); $$->ligne = @2.first_line; }
| ALGO ID'('Parametre')'
           Liste_Declaration
           DEBUT
           Liste_Instruction
           FIN
{ $$ = CreerNoeudProcedure($2, $4, $6, $8); $$->ligne = @2.first_line;}
// place dans fonction pour reutiliser listefonction ast_lf et enregistrer_signatures sans ajouter de nouvelle regle
// extern permet au semantique de connaitre le nom le type et le nb de params quand le fichier est compile seul sans lire le fichier objet
// retourner sert a differencier une fonction qui utilise reg_ret d une procedure car le langage n a pas de type de retour
| EXTERN ALGO ID'('Parametre')' RETOUR ';'
{ $$ = CreerNoeudExtern(AST_EXTERN_FONCT, $3, $5); $$->ligne = @3.first_line; }
| EXTERN ALGO ID'('Parametre')' ';'
{ $$ = CreerNoeudExtern(AST_EXTERN_PROC, $3, $5); $$->ligne = @3.first_line; }
;

/*
 * utilisation de first_line comprise sur internet
 * on stock que sur certaines regles les lignes qui nous interesse celle ou il peut y avoir des erreurs semantiques
 * first_line stock dans le code la ligne de l'id car creernoeud ne mettrai pas a jour car appele a la fin de l'instru
 * on utilise @2 dans Fonction car $1 = ALGO et $2 = ID ; @1 partout ailleurs.
 * on ne le fait que sur les noeuds portant un ID car ce sont les seuls
 *   a declencher des erreurs dans semantic.c
 * first line associe une ligne a tous les jetons et non terminaux donc par exemple pour tq on pointe sur le token TQ et on garde sa ligne a mettre a jour en cas de warning dessus
 */

Parametre : ID ',' Parametre { $$ = CreerNoeudParam($1,$3); $$->ligne = @1.first_line; }
| ID { $$ = CreerNoeudParam($1,NULL); $$->ligne = @1.first_line; }
| '*' ID {$$ = CreerNoeudParam($2,NULL);$$->est_pointeur = 1; $$->ligne = @2.first_line;}
| '*' ID ',' Parametre{$$ = CreerNoeudParam($2,$4);$$->est_pointeur = 1; $$->ligne = @2.first_line;}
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

Initialisation : ID {$$ = CreerNoeudInitialisation($1,NULL); $$->ligne = @1.first_line;}
| ID '=' EXP {$$ = CreerNoeudInitialisation($1,$3); $$->ligne = @1.first_line;}
| ID '[' NB ']' {$$ = CreerNoeudDeclaTableau($1, $3); $$->ligne = @1.first_line;}
| '*' ID {$$ = CreerNoeudInitialisation($2,NULL);$$->est_pointeur = 1; $$->ligne = @2.first_line;}
;
Liste_Instruction: Instruction  Liste_Instruction {$$ = CreerNoeudLI($1,$2);}
| { $$ = NULL; }
;

Instruction : AFF';' {$$ = $1;}
| TANTQUE {$$ = $1;}
| CONDITION {$$ = $1;}
| ID '('ListeArgument')'';' {$$ = CreerNoeudAppelProcedure($1, $3); $$->ligne = @1.first_line;}
;


TANTQUE : TQ EXP FAIRE Liste_Instruction FTQ {$$ = CreerNoeudTQ($2,$4);$$->ligne = @1.first_line;}
;
CONDITION : SI EXP ALORS Liste_Instruction FSI {$$ = CreerNoeudSi($2, CreerNoeudSiCorps($4, NULL));$$->ligne = @1.first_line;}
| SI EXP ALORS Liste_Instruction SINON Liste_Instruction FSI {$$ = CreerNoeudSi($2, CreerNoeudSiCorps($4, $6));$$->ligne = @1.first_line;}
;
EXP : UNAIRE         { $$ = $1; }
    | '~' EXP        { $$ = CreerNoeud('~', $2, NULL); }
    | EXP '+' EXP    { $$ = CreerNoeud('+', $1, $3); }
    | EXP '*' EXP    { $$ = CreerNoeud('*', $1, $3); }
    | EXP '-' EXP    { $$ = CreerNoeud('-', $1, $3); }
    | EXP '/' EXP    { $$ = CreerNoeud('/', $1, $3); }
    | EXP '%' EXP    { $$ = CreerNoeud('%', $1, $3); }
    | EXP "==" EXP   { $$ = CreerNoeudComp("==", $1, $3); }
    | EXP "!=" EXP   { $$ = CreerNoeudComp("!=", $1, $3); }
    | EXP "<" EXP    { $$ = CreerNoeudComp("<", $1, $3); }
    | EXP ">" EXP    { $$ = CreerNoeudComp(">", $1, $3); }
    | EXP "<=" EXP   { $$ = CreerNoeudComp("<=", $1, $3); }
    | EXP ">=" EXP   { $$ = CreerNoeudComp(">=", $1, $3); }
    | EXP ET EXP     { $$ = CreerNoeud('&', $1, $3); }
    | EXP OU EXP     { $$ = CreerNoeud('|', $1, $3); }
    | NON EXP        { $$ = CreerNoeud('!', $2, NULL); }
    ;

UNAIRE : '*' UNAIRE               { $$ = CreerNoeudDerefLect($2); $$->ligne = @1.first_line; }
       | '&' ID                   { $$ = CreerNoeudAddr($2); $$->ligne = @2.first_line; }
       | NB                       { $$ = CreerFeuilleNB($1); }
       | VRAI                     { $$ = CreerFeuilleNB(1); }
       | FAUX                     { $$ = CreerFeuilleNB(0); }
       | ID '(' ListeArgument ')' { $$ = CreerNoeudAppel($1, $3); $$->ligne = @1.first_line; }
       | ID                       { $$ = CreerFeuilleID($1); $$->ligne = @1.first_line; }
       | '(' EXP ')'              { $$ = $2; }
       | ID '[' EXP ']'           { $$ = CreerNoeudLectureTableau($1, $3); $$->ligne = @1.first_line; }
       ;

AFF : ID '=' EXP {$$ = CreerNoeudAFF('=',$3,$1); $$->ligne = @1.first_line;}
| '*' ID '=' EXP {ast *cible = CreerFeuilleID($2);cible->ligne = @2.first_line;$$ = CreerNoeudDerefAffect(cible, $4);$$->ligne = @2.first_line;
      }
| ID '[' EXP ']' '=' EXP {$$ = CreerNoeudAffectTableau($1, $3, $6);}
;
//pour tester on fait ./arc nom_fichier_test
%%

static int est_objet(char *nom) {
  int n = strlen(nom);
  return n >= 2 && nom[n - 2] == '.' && nom[n - 1] == 'o';
}

int main( int argc, char * argv[] ) {
  extern FILE *yyin;
  int a_sortie = 0;
  char *objets[64];
  int nb_objets = 0;
  srcname[0] = '\0';

  for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-O1") == 0) {
          opti = 1;
        } else if (strcmp(argv[i], "-O2") == 0){
          opti = 2;
        } else if (strcmp(argv[i], "-c") == 0){
          mode_objet = 1;
        } else if (strcmp(argv[i], "-o") == 0) {
          if (i + 1 >= argc){
            print_file_error(argv[0], "nom de fichier manquant apres -o");
            exit(1);
          }
          strcpy(exename, argv[++i]);
          a_sortie = 1;
        } else if (est_objet(argv[i])) {
          if (nb_objets >= 64) {
            print_file_error(argv[0], "trop de fichiers objets (max 64)");
            exit(1);
          }
          objets[nb_objets++] = argv[i];
        } else if (srcname[0] == '\0') {
          strcpy(srcname, argv[i]);
        } else {
          char errmsg[256];
          sprintf(errmsg, "option inconnue : '%s'", argv[i]);
          print_file_error(argv[0], errmsg);
          exit(1);
        }
  }

  // si on a des fichiers .o, on lie directement sans passer par yyparse
  if (nb_objets > 0) {
    if (mode_objet || srcname[0] != '\0') {
      print_file_error(argv[0], "ne pas melanger fichiers .o avec -c ou un fichier .algo");
      exit(1);
    }
    return lier_objets(objets, nb_objets, exename);
  }

  if (mode_objet && !a_sortie) {
    strcpy(exename, "out.o");
  }
  if (srcname[0] == '\0') {
    print_file_error(argv[0], "Veuillez preciser un fichier en entrée");
    exit(1);
  }

  if ((yyin = fopen(srcname,"r")) == NULL){
    char errmsg[256];
    sprintf(errmsg,"fichier \x1b[1m\x1b[33m' %s '\x1b[0m introuvable",srcname);
    print_file_error(argv[0],errmsg);
    exit(1);
  }
  yyparse();
  if (opti == 2) {
    optimisation_constantes(arbre);
    while (optimisation_variables(arbre)) {
      optimisation_constantes(arbre);
    }
  } else if (opti == 1) {
    optimisation_constantes(arbre);
  }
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
  verifier_variables_inutilisees(liste);
  liberer_tables(liste);
  FreeAst(arbre);
  fclose(yyin);
}


static void print_file_error(char * prog, char *errmsg){
  fprintf(stderr,
	  "\x1b[1m%s:\x1b[0m \x1b[31m\x1b[1merreur fatale:\x1b[0m %s\nechec de la compilation\n",
	  prog, errmsg);
}

void print_ligne_erreur(char* fichier, int num_ligne){
  FILE *f = fopen(fichier, "r");
  if (f == NULL) return;
  char buff[256];
  int n = 1;
  while (fgets(buff, sizeof(buff), f) != NULL) {
    if (n == num_ligne){
      fprintf(stderr, "\t%d: %s", num_ligne, buff);
      break;
    }
    n++;
  }
  fclose(f);
}

void yyerror(const char * s)
{
  fprintf(stderr, "%s:%d: erreur syntaxique: %s\n", srcname, yylloc.first_line, s);
  exit(1);
}
//yylloc.first_line : ligne de début du jeton qui a declenche l'erreur
// s : message precisant le jeton inattendu et ceux attendus


//ordre etape : rajouter les operateur dans ast.c les appeler dans ast.h modifier le parser pour adapter à la grammaire et modifier le lexer puis appeler ./arc src/test.algo
