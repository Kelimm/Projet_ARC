#include <stdio.h>
#include <stdlib.h>
#include "ast.h"
#include "tab_symb.h"

tab_symb tab;

void semantic(ast *p) {
  if (p == NULL) {
    return;
  }

  switch (p->type) {
    case AST_DECLA:
      semantic(p->fg);
      semantic(p->fd);
      break;

    case AST_INIT:
      add_tab(p->id, tab);
      printf("DECLA %s\n", p->id);
  }
}
