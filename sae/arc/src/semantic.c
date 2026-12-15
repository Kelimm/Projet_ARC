#include<stdio.h>
#include<stdlib.h>
#include"ast.h"
#include"tabsymb.h"

table_symbole tabsymb;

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
    check_existence(p->id,tabsymb);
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
    if (rechercher_id(p->id, tabsymb) == -1) {
      fprintf(stderr, "erreur semantique: variable '%s' non declaree\n", p->id);   
      exit(1);
    }
    semantic(p->filsG);
    p->codelen = p->filsG->codelen + 2;
    break;
  case AST_ID:
    if (rechercher_id(p->id, tabsymb) == -1) {
      fprintf(stderr, "erreur semantique: variable '%s' non declaree\n", p->id);   
      exit(1);
    }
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
    semantic(p->filsG);
    semantic(p->filsD);
    break;
  }
}
