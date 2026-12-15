#include "ast.h"
#include "tabsymb.h"
#include "semantic.h"
#include "codegen.h"

#include<stdio.h>
#include<stdlib.h>


int main(void){
  ast * p1 = CreerNoeudInitialisation("a",NULL);
  semantic(p1);
  ast * p2 = CreerFeuilleNB(2);
  ast * p3 = CreerFeuilleNB(3);
  ast * p7 = CreerNoeud('+',p1,p3);
  ast * p8 = CreerNoeudAFF('=',p7,"a");
  ast * p6 = CreerNoeudTQ(p2,p8);
  semantic(p8);

  
  PrintAst(p6);
  codegen(p6);
  FreeAst(p6);

  return 0;
}
