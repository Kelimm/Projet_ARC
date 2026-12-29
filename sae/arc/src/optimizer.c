#include "optimizer.h"
#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern char srcname[64];

void optimisation_constantes(ast*p){
  if (p == NULL){
    return;
  }
  int opti = 0; // variable qui verifie si une optimisation a été faite
  int res;
  // Optimisation des fils avant d'optimisé p
  optimisation_constantes(p->filsG);
  optimisation_constantes(p->filsD);
  if (p->type == AST_OP){

    // operateurs BINAIRE
    if (p->filsG != NULL && p->filsD != NULL &&
        p->filsG->type == AST_NB &&
        p->filsD->type == AST_NB){
      switch (p->op) {
          case '+':
            res = p->filsG->valeur + p->filsD->valeur;
            opti = 1;
            break;

          case '-':
            res = p->filsG->valeur - p->filsD->valeur;
            opti = 1;
            break;

          case '*':
            res = p->filsG->valeur * p->filsD->valeur;
            opti = 1;
            break;

          case '/':
            if (p->filsD->valeur == 0) {
              fprintf(stderr, "%s:%d: erreur semantique: division par zero\n", srcname, p->ligne);
              exit(1);
            }
            res = p->filsG->valeur / p->filsD->valeur;
            opti = 1;
            break;

          case '%':
            if (p->filsD->valeur == 0) {
              fprintf(stderr, "%s:%d: erreur semantique: division par zero\n", srcname, p->ligne);
              exit(1);
            }
            res = p->filsG->valeur % p->filsD->valeur;
            opti = 1;
            break;

          case '&':
            res = p->filsG->valeur && p->filsD->valeur;
            opti = 1;
            break;

          case '|':
            res = p->filsG->valeur || p->filsD->valeur;
            opti = 1;
            break;
        }
    } else if (p->filsD == NULL &&
        p->filsG != NULL &&
        p->filsG->type == AST_NB) {
        // operateurs UNAIRE
        switch (p->op) {
          case '!':
            res = !p->filsG->valeur;
            opti = 1;
            break;

          case '~':
            res = -p->filsG->valeur;
            opti = 1;
            break;
        }
      }
    }
  else if (p->type == AST_COMP &&
           p->filsG->type == AST_NB &&
           p->filsD->type == AST_NB){

      if (strcmp(p->comp, "==") == 0) {
        res = p->filsG->valeur == p->filsD->valeur;
        opti = 1;

      } else if (strcmp(p->comp, "!=") == 0) {
        res = p->filsG->valeur != p->filsD->valeur;
        opti = 1;

      } else if (strcmp(p->comp, "<=") == 0) {
        res = p->filsG->valeur <= p->filsD->valeur;
        opti = 1;

      } else if (strcmp(p->comp, ">=") == 0) {
        res = p->filsG->valeur >= p->filsD->valeur;
        opti = 1;

      } else if (strcmp(p->comp, ">") == 0) {
        res = p->filsG->valeur > p->filsD->valeur;
        opti = 1;

      } else if (strcmp(p->comp, "<") == 0) {
        res = p->filsG->valeur < p->filsD->valeur; 
        opti = 1;
      }
    }
  if (opti) {
    p->valeur = res;
    p->type = AST_NB;
    strcpy(p->type_str, "NB");
    FreeAst(p->filsD);
    FreeAst(p->filsG);
    p->filsG = NULL;
    p->filsD = NULL;
  }
  }


