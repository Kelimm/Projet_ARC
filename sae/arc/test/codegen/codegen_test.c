#include "ast.h"
#include "tabsymb.h"
#include "semantic.h"
#include "codegen.h"

#include<stdio.h>
#include<stdlib.h>


int main(void){
  ast * p1 = CreerNoeudInitialisation("a", NULL);
  ast * decl = CreerNoeudListeInit(p1, NULL);
  ast * id_a = CreerFeuilleID("a");
  ast * p2 = CreerFeuilleNB(2);
  ast * p3 = CreerFeuilleNB(3);
  ast * p7 = CreerNoeud('+', id_a, p3);
  ast * p8 = CreerNoeudAFF('=', p7, "a");
  ast * p6 = CreerNoeudTQ(p2, p8);
  ast * main_node = CreerNoeudMain(decl, p6);
  ast * prog = CreerProg(NULL, NULL, main_node);

  semantic(prog);
  PrintAst(prog);
  codegen(prog);
  liberer_tables(liste);
  FreeAst(prog);

  return 0;
}
