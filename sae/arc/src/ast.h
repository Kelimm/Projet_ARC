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

enum {AST_NB = 256,
  AST_OP,
  AST_ID,
  AST_AFF,
  AST_LI,
  AST_DECLA,
  AST_INIT,
  AST_TQ,
  AST_PROG,
  AST_LF_MAIN,
  AST_MAIN,
  AST_LF,
  AST_FONCT,
  AST_CORPS,
  AST_BLOC,
  AST_RETOUR,
  AST_PARAM,
  AST_ARG,
  AST_APPEL,
  AST_COMP,
  AST_SI,
  AST_SI_CORPS,
  AST_DECLA_TAB,
  AST_AFFECT_TAB,
  AST_LECTURE_TAB,
  AST_ADDR,
  AST_DEREF_LECT,
  AST_DEREF_AFFECT,
  AST_PROC,
  AST_APPEL_PROC,
  AST_EXTERN_FONCT, // prototype externe avec retour
  AST_EXTERN_PROC, // prototype externe sans retour
} ;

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
  char comp[3];
  int ligne;
  int est_pointeur;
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
ast* CreerNoeudComp(char* comp, ast* p1, ast* p2);

ast* CreerNoeudProcedure(char* id, ast* params, ast* decls, ast* instrs);
ast* CreerNoeudAppelProcedure(char* id, ast* args);
ast* CreerNoeudExtern(int type, char* id, ast* params);
ast* CreerNoeudLectureTableau(char* id, ast* p1);
ast* CreerNoeudAffectTableau(char* id, ast* p1, ast* p2);
ast* CreerNoeudDeclaTableau(char *id, int taille);
ast* CreerNoeudSi(ast* p1, ast* p2);
ast* CreerNoeudSiCorps(ast* p1, ast* p2);
ast* CreerProg(ast* declaG, ast* lf, ast* main);
ast* CreerNoeudMain(ast* decls, ast* instrs);
ast* CreerNoeudLF(ast* liste, ast* fonct);
ast* CreerNoeudFonction(char* id, ast* params, ast* decls, ast* instrs, ast* retour);
ast* CreerNoeudRetour(ast* exp);
ast* CreerNoeudParam(char* id, ast* suiv);
ast* CreerNoeudArg(ast* exp, ast* suiv);
ast* CreerNoeudAppel(char* id, ast* args);
ast* CreerNoeudAddr(char* id);
ast* CreerNoeudDerefLect(ast* expr);
ast* CreerNoeudDerefAffect(ast* cible, ast* val);

void FreeAst(ast * p);

void PrintAst(ast * p);
void ErrorAst(const char * errmsg);
void print_ligne_erreur(char* fichier, int num_ligne);


#endif
