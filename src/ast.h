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

enum {AST_NB = 256, AST_OP, AST_ID, AST_AFFECT, AST_LI, AST_DECLA, AST_INIT} ;

typedef struct ast{
  // Le type du noeud et son nom sous forme de chaine de caractère
  int  type;
  char type_str[32];
  // Le champ <valeur> pour les feuilleNB
  int valeur;
  int op;
  char id[32];

  struct ast *fg;
  struct ast *fd;
} ast;


ast *InitNoeud();
ast *CreerFeuilleNB(int nb);
ast *CreerNoeudOP(int op, ast *p1, ast *p2);
ast *CreerFeuilleID(char * id);
ast *CreerNoeudAffect(char *id, ast *p1);
ast *CreerNoeudLI(ast *p1, ast *p2);
ast *CreerNoeudINIT(char *p1, ast *p2);
ast *CreerNoeudDECLA(ast *p1, ast *p2);

void FreeAst(ast * p);

void PrintAst(ast * p);
void ErrorAst(const char * errmsg);


#endif
