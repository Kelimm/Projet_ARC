#include<stdio.h>
#include<stdlib.h>
#include "ast.h"
#include "tabsymb.h"
#include "semantic.h"
int sommet_pile = 16;
int numligne = 0;
void codegen(ast *p)
{
  if (p == NULL){return;}
  switch(p->type)
    {
    case AST_PROG:
      codegen(p->filsG);
      codegen(p->filsD);
      break;
    case AST_OP:
      codegen(p->filsG);
      codegen(p->filsD);
      printf("LOAD %d \nADD %d \nSTORE %d\n",sommet_pile-2,sommet_pile-1,sommet_pile-2);
      sommet_pile--;
      numligne += 3;
      break;
    case AST_ID:
      printf("LOAD %d \nSTORE %d\n",rechercher_id(p->id,tabsymb),sommet_pile++);
      numligne += 2;
      break;
    case AST_AFF:
      codegen(p->filsG);
      printf("LOAD %d\nSTORE %d\n",sommet_pile-1,rechercher_id(p->id,tabsymb));
      sommet_pile--;
      numligne += 2 ;
      break;
    case AST_LI:
      codegen(p->filsG);
      codegen(p->filsD);
      break;
    case AST_DECLA:
      codegen(p->filsG);
      codegen(p->filsD);
      break;
    case AST_INIT:
      break;
    case AST_NB:
      printf("LOAD #%d \nSTORE %d\n",p->valeur,sommet_pile++);
      numligne += 2;
      break;
    case AST_TQ:
      int num_d = numligne;
      codegen(p->filsG);
      sommet_pile--;
      printf("JUMZ %d\n",numligne +  p->filsD->codelen + 2); //on enleve code len filsG car numligne le comte a cause du codgen dessus
      numligne ++;
      codegen(p->filsD);
      printf("JUMP %d\n",num_d);
      numligne ++;
      break;
    }
}

