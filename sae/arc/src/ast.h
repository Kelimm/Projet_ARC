#ifndef AST_H
#define AST_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define  TXT_RED    "\x1b[31m"
#define  TXT_GREEN  "\x1b[32m"
#define  TXT_BLUE   "\x1b[34m"
#define  BKG_GREEN  "\x1b[48;2;30;60;30m" //48: bkg 2:rgb 40;60;40: RGB
#define  BKG_GRAY  "\x1b[48;2;60;60;60m" //48: bkg 2:rgb 40;60;40: RGB
#define  TXT_BOLD   "\x1b[1m"
#define  TXT_NULL   "\x1b[0m"

enum {AST_NB = 256,AST_OP,AST_ID,AST_AFF,AST_LI,AST_DECLA,AST_INIT,AST_TQ,AST_PROG} ;

typedef struct ast{
  // Le type du noeud et son nom sous forme de chaine de caractère
  int  type;
  char type_str[32];
  // Le champ <valeur> pour les feuilleNB
  int valeur;
  int op;
  struct ast* filsG;
  struct ast* filsD;
  char id[32];
  int codelen;
} ast;


ast * InitNoeud();
ast * CreerFeuilleNB(int nb);
ast * CreerFeuilleID(char *ID);
ast * CreerNoeud(int op, ast * p1,ast * p2);
ast* CreerNoeudAFF(int op,ast* p2,char* id);
ast* CreerNoeudLI(ast*p1,ast* p2);
ast* CreerNoeudInitialisation(char* id,ast*p1);
ast* CreerNoeudListeInit(ast*p1,ast*p2);
ast* CreerNoeudTQ(ast* p1, ast* p2);
ast* CreerProg(ast* p1, ast* p2);

void FreeAst(ast * p);

void PrintAst(ast * p);
void ErrorAst(const char * errmsg);


#endif
