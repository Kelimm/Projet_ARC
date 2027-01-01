#include "optimizer.h"
#include "ast.h"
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

static void remplacer_par_fils(ast* p, ast* conserve, ast* supprime){
  /**
   Remplace les données de p par celles de son fils conserve et libere ses 2 fils
   **/
  *p = *conserve;
  FreeAst(supprime);
  free(conserve);
}

void optimisation_constantes(ast*p){
  /**
    Option -O1
    Parcours l'arbre pour :
      - Calculer les constantes (2 + 3 prend 5, ~2 prend -2...)
      - Renvoie une erreur en cas de divion ou modulo par 0
      - Simplifier les ~ par paire (~~x prend x, ~~~x prend ~x)
      - Operation inutile (x + 0, x*1...)
  **/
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
              print_ligne_erreur(srcname, p->ligne);
              exit(1);
            }
            res = p->filsG->valeur / p->filsD->valeur;
            opti = 1;
            break;

          case '%':
            if (p->filsD->valeur == 0) {
              fprintf(stderr, "%s:%d: erreur semantique: division par zero\n", srcname, p->ligne);
              print_ligne_erreur(srcname, p->ligne);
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
      } else if (p->filsG != NULL && p->filsD != NULL){
          // Verification utile pour les simplification de la forme :
          // x + 0, 0 + x, ...
          int fd_nb = (p->filsD->type == AST_NB);
          int fg_nb = (p->filsG->type == AST_NB);
          switch (p->op) {
            case '+':
              if (fd_nb && p->filsD->valeur == 0) { remplacer_par_fils(p, p->filsG, p->filsD); }
              else if (fg_nb && p->filsG->valeur == 0){ remplacer_par_fils(p, p->filsD, p->filsG); }
              break;
            case '-':
              if (fd_nb && p->filsD->valeur == 0) { remplacer_par_fils(p, p->filsG, p->filsD); }
              else if (fg_nb && p->filsG->valeur == 0){
                // si on a 0 - x alors on remplace par -x
                FreeAst(p->filsG);
                p->op = '~';
                p->filsG = p->filsD;
                p->filsD = NULL;
              } else if (p->filsG->type == AST_ID &&
                  p->filsD->type == AST_ID &&
                  strcmp(p->filsG->id, p->filsD->id) == 0) {
                  // cas ou on a x-x
                  res = 0;
                  opti = 1;
              }
              break;
            case '*':
              // cas ou on a x*0 ou 0*x
              if (((fd_nb && p->filsD->valeur == 0) || (fg_nb && p->filsG->valeur == 0)) &&
                  (p->filsG->type == AST_ID || p->filsD->type == AST_ID)) {res = 0; opti = 1;}
              // cas ou on a x*1 ou 1*x
              else if (fd_nb && p->filsD->valeur == 1) { remplacer_par_fils(p, p->filsG, p->filsD); }
              else if (fg_nb && p->filsG->valeur == 1) { remplacer_par_fils(p, p->filsD, p->filsG); }
              break;
            case '/':
              // cas ou un a x/1
              if (fd_nb && p->filsD->valeur == 1) { remplacer_par_fils(p, p->filsG, p->filsD); }
              else if (fd_nb && p->filsD->valeur == 0) {
                fprintf(stderr, "%s:%d: erreur semantique: division par zero\n", srcname, p->ligne);
                print_ligne_erreur(srcname, p->ligne);
                exit(1);
              }
              break;
            case '%':
              if (fd_nb && p->filsD->valeur == 1 && p->filsG->type == AST_ID) {
                // x % 1 = 0
                res = 0;
                opti = 1;
              }
              else if (fd_nb && p->filsD->valeur == 0) {
                fprintf(stderr, "%s:%d: erreur semantique: division par zero\n", srcname, p->ligne);
                print_ligne_erreur(srcname, p->ligne);
                exit(1);
              }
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

static void remplir_table(ast* p, tab_var* tab , int* limite_table){
  /*
  Parcours les declarations d'un bloc (MAIN, PROC, FONCTION) et enregistre
  dans sa table de symbole les variables initialisé (VAR x = 2;)
  Ignore les variables non initialisé (VAR x;) et les pointeur
  */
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

static int rechercher_var(char *id, tab_var *tab, int limite_table) {
  /**
    Cherche une variable dans une table via son id
    Renvoie son indice si elle est enregistrer et -1 sinon
  **/
  for (int i = 0; i < limite_table; i++) {
    if (strcmp(id, tab[i].id) == 0) {
      return i;
    }
  }
  return -1;
}

static void invalider_var(ast* p, tab_var* tab, int limite_table) {
  /**
    Si une variable est modifié ou pointé dans le corps alors on passe valide a 0
    car sa valeur n'est pas constante
  **/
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


static int remplacer_var(ast* p, tab_var* tab, int limite_table) {
  /**
   Remplace chaque variable valide (valide = 1) par sa valeur
   (VAR x = 2; n'a jamais été modifié donc on remplace x + 2 par 2 + 2)
  **/
  if (p == NULL) {
    return 0;
  }
  int modif = 0;
  if (remplacer_var(p->filsG, tab, limite_table)) modif = 1;
  if (remplacer_var(p->filsD, tab, limite_table)) modif = 1;

  if (p->type == AST_ID) {
    int i = rechercher_var(p->id, tab, limite_table);
    if (i != -1 && tab[i].valide){
      p->type = AST_NB;
      strcpy(p->type_str, "NB");
      p->valeur = tab[i].val;
      modif = 1;
    }
  }
  return modif;
}

static void supprimer_constantes_morte(ast* p, tab_var *tab, int limite_table) {
  /**
    Supprime les declarations qui ne sont plus utile apres optimisation (remplacé par leur valeur)
    ainsi que les variable jamais utilisé
  **/
  if (p == NULL){
    return;
  }
  if (p->filsG != NULL &&
      p->filsG->type == AST_INIT) {
    int i = rechercher_var(p->filsG->id, tab, limite_table);
    if (i != -1 && tab[i].valide) {
      // si tab[i].valide est a 1 et i != -1 alors la variable a soit ete remplacer soit n'est jamais utilisé
      FreeAst(p->filsG);
      p->filsG = NULL;
    }
  }

  supprimer_constantes_morte(p->filsG, tab, limite_table);
  supprimer_constantes_morte(p->filsD, tab, limite_table);
}

int optimisation_variables(ast* p) {
  /*
   Option -O2
   Optimise MAIN toutes les fonction/procedures séparement :
    - Chaque bloc possède sa table de symbole reduite (id, valeur, valide)
    - Remplie la table de p si c'est MAIN/PROC/FONCT et instancie valide a 1
    - invalide toutes les variables pointé et/ou modifié
    - remplace les variables restantes (a valeur constante) par leur valeur
    - supprime les declarations de ces constantes
   */
  if (p == NULL) {
    return 0;
  }

  int modif = 0;

  if (p->type == AST_MAIN) {
    tab_var tab[64];
    int limite_table = 0;
    remplir_table(p->filsG, tab, &limite_table);
    invalider_var(p->filsG, tab, limite_table);
    invalider_var(p->filsD, tab, limite_table);
    if (remplacer_var(p->filsG, tab, limite_table)) modif = 1;
    if (remplacer_var(p->filsD, tab, limite_table)) modif = 1;
    supprimer_constantes_morte(p->filsG, tab, limite_table);
  } else if (p->type == AST_FONCT || p->type == AST_PROC) {
    tab_var tab[64];
    int limite_table = 0;
    remplir_table(p->filsD->filsG, tab, &limite_table);
    invalider_var(p->filsD->filsG, tab, limite_table);
    invalider_var(p->filsD->filsD, tab, limite_table);
    if (remplacer_var(p->filsD->filsG, tab, limite_table)) modif = 1;
    if (remplacer_var(p->filsD->filsD, tab, limite_table)) modif = 1;
    supprimer_constantes_morte(p->filsD->filsG, tab, limite_table);

  } else {
    if (optimisation_variables(p->filsG)) modif = 1;
    if (optimisation_variables(p->filsD)) modif = 1;
  }
  return modif;
}


