#include<stdio.h>
#include<stdlib.h>
#include"ast.h"
#include"tabsymb.h"

static table_symbole ts_global;
static table_symbole ts_main;
noeud_table *ptr_global = NULL;
noeud_table *ptr_main = NULL;
noeud_table *ts_courant = NULL;

static void resoudre_var(char *id) {
  int idx = rechercher_id(id, ts_courant);
  noeud_table *t = ts_courant;
  if (idx == -1 && ts_courant != ptr_global) {
    idx = rechercher_id(id, ptr_global);
    t = ptr_global;
  }
  if (idx == -1) {
    fprintf(stderr, "erreur semantique: variable '%s' non declaree\n", id);
    exit(1);
  }
  if (t->table[idx].type != ENTIER) {
    fprintf(stderr, "erreur semantique: '%s' est une fonction, pas une variable\n", id);
    exit(1);
  }
}

static int compter_params(ast *p){
  if (p == NULL || p->type != AST_PARAM) return 0;
  return 1 + compter_params(p->filsG);
}

static void enregistrer_signatures(ast *p) {
  if (p == NULL) return;
  if (p->type == AST_LF) {
    enregistrer_signatures(p->filsG);
    enregistrer_signatures(p->filsD);
  } else if (p->type == AST_FONCT) {
    check_existence(p->id, FONCTION, compter_params(p->filsG), ptr_global);
  }
}

void semantic(ast* p)
{
  if (p == NULL){return;}
  switch(p->type){
  case AST_DECLA:
    semantic(p->filsG);
    semantic(p->filsD);
    break;
  case AST_INIT:
    semantic(p->filsG);
    check_existence(p->id,ENTIER,1,ts_courant);
    break;
  case AST_LI:
    semantic(p->filsG);
    semantic(p->filsD);
    p->codelen = p->filsG->codelen + (p->filsD ? p->filsD->codelen : 0); //gestion ptr vide
    break;
  case AST_OP:                                                                     
    semantic(p->filsG);
    semantic(p->filsD);
    p->codelen = p->filsG->codelen + p->filsD->codelen + 3;
    break;
  case AST_AFF:
    resoudre_var(p->id);
    semantic(p->filsG);
    p->codelen = p->filsG->codelen + 2;
    break;
  case AST_ID:
    resoudre_var(p->id);
    p->codelen = 2;
    break;
  case AST_NB:
    p->codelen = 2;
    break;
  case AST_TQ:
    semantic(p->filsG);
    semantic(p->filsD);
    p->codelen = 2 + p->filsG->codelen + p->filsD->codelen;
    break;
  case AST_PROG:
    ptr_main = ajouter_table(&liste,"MAIN",ts_main);
    ptr_global = ajouter_table(&liste,"GLOBAL",ts_global);
    ts_courant = ptr_global;
    semantic(p->filsG);
    semantic(p->filsD);
    break;
  case AST_LF_MAIN:
    enregistrer_signatures(p->filsG);
    semantic(p->filsG);
    semantic(p->filsD);
    break;
  case AST_MAIN:
    ts_courant = ptr_main;
    semantic(p->filsG);
    semantic(p->filsD);
    break;
  case AST_BLOC:
    semantic(p->filsG);
    semantic(p->filsD);
    break;
  case AST_CORPS:
    semantic(p->filsG);
    semantic(p->filsD);
    break;
  case AST_RETOUR:
    semantic(p->filsG);
    break;
  case AST_APPEL: {
    int idx = rechercher_id(p->id, ptr_global);
    if (idx == -1 || ptr_global->table[idx].type != FONCTION) {
      fprintf(stderr, "erreur semantique: fonction '%s' non declaree\n", p->id);
      exit(1);
    }
    int nb_args = 0;
    for (ast *a = p->filsD; a != NULL; a = a->filsD) {
      nb_args++;
    }
    if (nb_args != ptr_global->table[idx].taille) {
      fprintf(stderr, "erreur semantique: '%s' attend %d arg(s), %d recu(s)\n",
              p->id, ptr_global->table[idx].taille, nb_args);
      exit(1);
    }
    semantic(p->filsD);
    break;
  }  case AST_ARG:
    semantic(p->filsG);
    semantic(p->filsD);
    break;
  case AST_LF:
    semantic(p->filsG);
    semantic(p->filsD);
    break;
  case AST_FONCT:{
    noeud_table *ancienne = ts_courant; //permet de gerer les fonction imbrique
    ts_courant = ajouter_table(&liste, p->id, NULL);
    semantic(p->filsG);
    semantic(p->filsD);
    ts_courant = ancienne;
    break;
  }//Tout l'intérieur d'un switch partage une seule portée par défaut sans { ... }
  case AST_PARAM:
    check_existence(p->id,ENTIER,1,ts_courant);
    semantic(p->filsG);
    break;
  }
}
