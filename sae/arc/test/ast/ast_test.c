#include "ast.h"

int main(void){
  ast * p1 = CreerFeuilleID("toto");
  ast * p2 = CreerFeuilleNB(2);
  ast * p5 = CreerFeuilleNB(3);
  ast * p4 = CreerNoeud('*',p2,p5);
  ast * p3 = CreerNoeud('+',p1,p4);
    
  PrintAst(p3);

  FreeAst(p3);

  return 0;
}


