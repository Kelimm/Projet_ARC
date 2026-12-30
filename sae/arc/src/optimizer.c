#include "optimizer.h"
#include "ast.h"
#include "tabsymb.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern char srcname[64];

// table de symbole temporaire et plus légère permettant de
// verifier si une variable est modifié plus a un endroit du code
typedef struct tab_var {
  char id[32];
  int val;
  int valide;
} tab_var;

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
      } else if (p->filsD == NULL &&
          p->op == '~' &&
          p->filsG != NULL &&
          p->filsG->type == AST_OP &&
          p->filsG->op == '~' &&
          p->filsG->filsG != NULL
          ) {
          // Optimisation des ~ en cascade 2 par 2
          // Permet d'optimiser sur les variablies non constantes
          // contrairement au premier
          ast* fils = p->filsG;
          ast* petit_fils = p->filsG->filsG;
          *p = *petit_fils;
          free(fils);
          free(petit_fils);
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

void remplir_table(ast* p, tab_var* tab , int* limite_table){
  if (p == NULL) {
    return;
  }
  remplir_table(p->filsG, tab, limite_table);
  remplir_table(p->filsD, tab, limite_table);

  if (p->type == AST_INIT &&
      p->filsG != NULL && // ne peut etre de la forme VAR x;
      p->filsG->type == AST_NB && // filsG est une constante (ou de type AST_NB + AST_NB qui est optimiser par optimisation_constantes(...))
      p->est_pointeur == 0 && // si c'est un pointeur alors il peut etre modifié par une autre
      *limite_table < 64
      ) {
    strcpy(tab[*limite_table].id, p->id);
    tab[*limite_table].val = p->filsG->valeur;
    tab[*limite_table].valide = 1;
    (*limite_table)++;
  }
}

int rechercher_var(char *id, tab_var *tab, int limite_table) {
  for (int i = 0; i < limite_table; i++) {
    if (strcmp(id, tab[i].id) == 0) {
      return i;
    }
  }
  return -1;
}

void invalider_var(ast* p, tab_var* tab, int limite_table) {
  if (p == NULL) {
    return;
  }

  invalider_var(p->filsG,  tab, limite_table);
  invalider_var(p->filsD, tab, limite_table);

  if (p->type == AST_AFF || p->type == AST_ADDR) {
    int i = rechercher_var(p->id, tab, limite_table);
    if (i != -1) {
      tab[i].valide = 0;
    }
  }
}


void remplacer_var(ast* p, tab_var* tab, int limite_table) {
  if (p == NULL) {
    return;
  }
  remplacer_var(p->filsG, tab, limite_table);
  remplacer_var(p->filsD, tab, limite_table);

  if (p->type == AST_ID) {
    int i = rechercher_var(p->id, tab, limite_table);
    if (i != -1 && tab[i].valide){
      p->type = AST_NB;
      strcpy(p->type_str, "NB");
      p->valeur = tab[i].val;
    }
  }
}

void supprimer_constantes_morte(ast* p, tab_var *tab, int limite_table) {
  if (p == NULL){
    return;
  }
  if (p->filsG != NULL &&
      p->filsG->type == AST_INIT) {
    int i = rechercher_var(p->filsG->id, tab, limite_table);
    if (i != -1 && tab[i].valide) {
      FreeAst(p->filsG);
      p->filsG = NULL;
    }
  }

  supprimer_constantes_morte(p->filsG, tab, limite_table);
  supprimer_constantes_morte(p->filsD, tab, limite_table);
}

void opitimisation_variables(ast* p) {
  if (p == NULL) {
    return;
  }

  if (p->type == AST_MAIN) {
    tab_var tab[64];
    int limite_table = 0;
    remplir_table(p->filsG, tab, &limite_table);
    invalider_var(p->filsG, tab, limite_table);
    invalider_var(p->filsD, tab, limite_table);
    remplacer_var(p->filsG, tab, limite_table);
    remplacer_var(p->filsD, tab, limite_table);
    supprimer_constantes_morte(p->filsG, tab, limite_table);
  } else if (p->type == AST_FONCT || p->type == AST_PROC) {
    tab_var tab[64];
    int limite_table = 0;
    remplir_table(p->filsD->filsG, tab, &limite_table);
    invalider_var(p->filsD->filsG, tab, limite_table);
    invalider_var(p->filsD->filsD, tab, limite_table);
    remplacer_var(p->filsD->filsG, tab, limite_table);
    remplacer_var(p->filsD->filsD, tab, limite_table);
    supprimer_constantes_morte(p->filsD->filsG, tab, limite_table);

  } else {
    opitimisation_variables(p->filsG);
    opitimisation_variables(p->filsD);
  }
}

