#include<stdio.h>
#include<stdlib.h>
#include "ast.h"
#include "tabsymb.h"
#include "semantic.h"
#include "codegen.h"

int numligne = 0;
int nb_params_courant = 0;
noeud_table *ts_courante = NULL;
noeud_table *ts_global = NULL;

// table de symbole ne gere plus les valeurs elle sert juste a instancier les variables depuis l'ast dans la bonne table de symbole
//toutes les variables sont stocké dans la pile et on retrouve leurs valeurs grace a la fonction offset qui part de l'adresse de depart des local

#define REG_SP  1   /* Sommet de pile avant géré en C maintenant direct en adresse,choix fait apres probleme rencontreé sur le if/else */
#define REG_RET 2   /* Valeur / adresse de retour */
#define REG_FP  3   /* depart fonction dans pile */
#define REG_TMP 4   /* Registre temporaire pour adressage indirect (@4) */

static int calculer_adresses_fonctions(ast *p, int addr) {
    if (p == NULL) return addr;
    if (p->type == AST_LF) {
        addr = calculer_adresses_fonctions(p->filsG, addr);
        return calculer_adresses_fonctions(p->filsD, addr);
    } else if (p->type == AST_FONCT) {
        int idx = rechercher_id(p->id, ts_global);
        ts_global->table[idx].val = addr;
        return addr + p->codelen;
    }
    return addr;
}

static int compter_locales(ast *p) {
    if (p == NULL) return 0;
    if (p->type == AST_INIT) return 1;
    if (p->type == AST_DECLA) return compter_locales(p->filsG) + compter_locales(p->filsD);
    return 0;
}

//Le nombre retourné est le nombre de cases à ajouter (ou retirer) à FP pour tomber exactement sur la bonne variable dans la pile
static int offset_var(char *id, int *est_global) {
    int idx = -1;

    if (ts_courante != NULL && ts_courante != ts_global) {
        idx = rechercher_id(id, ts_courante);
        if (idx != -1) {
            *est_global = 0;
            if (idx <= nb_params_courant) { // si <= c'est un param et pas une locale car dans la table de la fonction on empile parametre avant variable local (idx commence à 1)
                return -2 - (nb_params_courant - idx); // -2 pour sauter ancien FP (en FP) et addr_ret (en FP-1), neg donc on recule
            } else {
                return idx - nb_params_courant; // pos donc on avance (idx commence à 1)
            }
        }
    }

    if (ts_global != NULL) {
        idx = rechercher_id(id, ts_global);
        if (idx != -1) {
            *est_global = 1;
            return 4 + idx; // 4 registres réservés au départ (1..4) et idx commence à 1
        }
    }

    fprintf(stderr, "Erreur codegen : variable '%s' introuvable\n", id);
    exit(1);
}

void codegen(ast *p)
{
  if (p == NULL){return;}
  switch(p->type)
    {
    case AST_OP:
      codegen(p->filsG);
      codegen(p->filsD);
      printf("LOAD @%d\n", REG_SP);
      printf("STORE %d\n", REG_TMP);
      printf("LOAD %d\n", REG_SP);
      printf("SUB #1\n");
      printf("STORE %d\n", REG_SP);
      numligne += 5;

      printf("LOAD @%d\n", REG_SP);
      switch (p->op) {
        case '+': printf("ADD %d\n", REG_TMP); break;
        case '-': printf("SUB %d\n", REG_TMP); break;
        case '*': printf("MUL %d\n", REG_TMP); break;
        case '/': printf("DIV %d\n", REG_TMP); break;
	case '%': printf("MOD %d\n", REG_TMP); break; 
        default:
            fprintf(stderr, "Erreur codegen : opérateur inconnu '%c'\n", p->op);
            exit(1);
    }
      printf("STORE @%d\n", REG_SP);
      numligne += 3;
      break;
    case AST_ID: {
      int est_global = 0;
      int off = offset_var(p->id, &est_global);
      if (est_global) {
        printf("LOAD %d\n", off);
	numligne += 1;
    } else if (off < 0) {
        printf("LOAD 3\n");
        printf("SUB #%d\n", -off);
        printf("STORE 4\n");
        printf("LOAD @4\n");
	numligne += 4;
    } else {
        printf("LOAD 3\n");
        printf("ADD #%d\n", off);
        printf("STORE 4\n");
        printf("LOAD @4\n");
	numligne += 4;
    }
    printf("STORE %d\nLOAD %d\nADD #1\nSTORE %d\nLOAD %d\nSTORE @%d\n",REG_TMP, REG_SP, REG_SP, REG_TMP, REG_SP);
    numligne += 6;
    break;
    }
    case AST_AFF:{
      codegen(p->filsG);
      int est_global = 0;
      int off = offset_var(p->id, &est_global);
      if (est_global) { //si var global
	printf("LOAD @%d\n", REG_SP);
	printf("STORE %d\n",off);
	numligne += 2 ;
      } else if (off < 0) { //si parametre
        printf("LOAD 3\n");
        printf("SUB #%d\n", -off);
        printf("STORE 4\n");
	printf("LOAD @%d\n", REG_SP);
        printf("STORE @4\n");
	numligne += 5 ;
      } else { //si var local
        printf("LOAD 3\n");
        printf("ADD #%d\n", off);
        printf("STORE 4\n");
	printf("LOAD @%d\n", REG_SP);
        printf("STORE @4\n");
	numligne += 5 ;
    }
      //mise a jour sommet pile
      printf("LOAD %d\n", REG_SP);
      printf("SUB #1\n");
      printf("STORE %d\n", REG_SP);
      numligne += 3 ;
      break;
    }
    case AST_LI:
      codegen(p->filsG);
      codegen(p->filsD);
      break;
    case AST_DECLA:
      codegen(p->filsG);
      codegen(p->filsD);
      break;
    case AST_INIT:
      if (p->filsG != NULL) {
        codegen(p->filsG);
        int est_global = 0;
        int off = offset_var(p->id, &est_global);
        if (est_global) {
          printf("LOAD @%d\nSTORE %d\n", REG_SP, off);
          numligne += 2;
        } else if (off < 0) {
          printf("LOAD %d\nSUB #%d\nSTORE %d\nLOAD @%d\nSTORE @%d\n",
                 REG_FP, -off, REG_TMP, REG_SP, REG_TMP);
          numligne += 5;
        } else {
          printf("LOAD %d\nADD #%d\nSTORE %d\nLOAD @%d\nSTORE @%d\n",
                 REG_FP, off, REG_TMP, REG_SP, REG_TMP);
          numligne += 5;
        }
        printf("LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP);
        numligne += 3;
      }
      break;
    case AST_NB:
      printf("LOAD %d\nADD #1\nSTORE %d\n",REG_SP,REG_SP);
      printf("LOAD #%d\nSTORE @%d\n",p->valeur,REG_SP);
      numligne += 5;
      break;
    case AST_TQ:{
      int num_d = numligne;
      codegen(p->filsG);
      // Sauvegarde de la condition, dépile, recharger pour JUMZ 
      printf("LOAD @%d\nSTORE %d\n", REG_SP, REG_TMP);
      printf("LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP);
      printf("LOAD %d\n", REG_TMP);
      numligne += 6;
      printf("JUMZ %d\n", numligne + (p->filsD ? p->filsD->codelen : 0) + 2); 
      numligne ++;
      codegen(p->filsD);
      printf("JUMP %d\n",num_d);
      numligne ++;
      break;
    }
    case AST_FONCT:{
      int dx_f = rechercher_id(p->id, ts_global);
      if (ts_global->table[dx_f].val != numligne) {
        fprintf(stderr, "Erreur interne codegen : adresse de '%s' attendue %d, obtenue %d\n",
                p->id, ts_global->table[dx_f].val, numligne);
        exit(1);
      }
      //sauvegarde du contexte pour les fonctions imbriqué
      noeud_table* ts_save = ts_courante;
      int nb_params_save = nb_params_courant;
      
      ts_courante = chercher_table(liste,p->id);
      nb_params_courant = compter_params(p->filsG);
      int nb_locales = p->filsD ? compter_locales(p->filsD->filsG) : 0;

      //ancien FP
      printf("LOAD %d\nADD #1\nSTORE %d\n", REG_SP, REG_SP);
      printf("LOAD %d\nSTORE @%d\n", REG_FP, REG_SP);
      numligne += 5;

      //nouveau FP
      printf("LOAD %d\nSTORE %d\n", REG_SP, REG_FP);
      numligne += 2;

      //incremente sommet pile au nombre de VAR local
      if (nb_locales > 0) {
        printf("LOAD %d\nADD #%d\nSTORE %d\n", REG_SP, nb_locales, REG_SP);
        numligne += 3;
      }
      codegen(p->filsD);
      
      printf("LOAD %d\nSTORE %d\n", REG_FP, REG_SP);
      printf("LOAD @%d\nSTORE %d\n", REG_SP, REG_FP); //Retour à l'ancien FP
      printf("LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP);
      numligne += 7;

      //retour au main ou fonc dans fonc
      printf("LOAD @%d\nSTORE %d\n", REG_SP, REG_TMP);
      printf("LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP);
      printf("JUMP @%d\n", REG_TMP);
      numligne += 6;
      
      ts_courante = ts_save;
      nb_params_courant = nb_params_save;
      break;
    }
    case AST_RETOUR:
      codegen(p->filsG);
      printf("LOAD @%d\nSTORE %d\n",REG_SP,REG_RET);//on stock la valeur de retour dans repertoire 2
      printf("LOAD %d\nSUB #1\nSTORE %d\n",REG_SP,REG_SP);
      numligne += 5;
      break;
    case AST_LF_MAIN:
      if (p->filsG != NULL) {
	printf("JUMP %d\n", numligne + p->filsG->codelen + 1);
	numligne++;
	codegen(p->filsG);
      }
      codegen(p->filsD);
      break;
    case AST_LF:
    case AST_CORPS:
    case AST_BLOC:
    case AST_ARG:
      codegen(p->filsG);
      codegen(p->filsD);
      break;
    case AST_APPEL:{
      int idx = rechercher_id(p->id, ts_global);
      int nb_args = ts_global->table[idx].taille;
      int addr_fonct = ts_global->table[idx].val;

      //Empiler les arguments
      codegen(p->filsD);

      // Empiler l'adresse de retour et sauter
      int addr_ret = numligne + 6;
      printf("LOAD %d\nADD #1\nSTORE %d\n", REG_SP, REG_SP);
      printf("LOAD #%d\nSTORE @%d\n", addr_ret, REG_SP);
      printf("JUMP %d\n", addr_fonct);
      numligne += 6;

      if (nb_args > 0) { //On depile les arguments car apres appel on en a plus besoin
        printf("LOAD %d\nSUB #%d\nSTORE %d\n", REG_SP, nb_args, REG_SP);
        numligne += 3;
      }

      //On empile la valeur de retour qui se trouve dans le repertoire 2
      printf("LOAD %d\nADD #1\nSTORE %d\n", REG_SP, REG_SP);
      printf("LOAD %d\nSTORE @%d\n", REG_RET, REG_SP);
      numligne += 5;
      break;
    }
    case AST_PROG: {
      ts_global = chercher_table(liste, "GLOBAL");
      ts_courante = ts_global; //la courante est globale pour l'instant
      nb_params_courant = 0;

      int addr_fonctions = 4 + (p->filsG ? p->filsG->codelen : 0) + 1; //calcul du point de depart de chaque fonction pour pouvoir appeler des fonctions definis plus bas car avant cela nous faisait un JUMP 0 car pas encore traité
      if (p->filsD != NULL && p->filsD->filsG != NULL) {
        calculer_adresses_fonctions(p->filsD->filsG, addr_fonctions);
      }

      int base = 4 + compter_locales(p->filsG); //point de depart de la pile
      printf("LOAD #%d\nSTORE %d\n", base, REG_SP);
      printf("LOAD %d\nSTORE %d\n", REG_SP, REG_FP);
      numligne += 4;

      codegen(p->filsG);
      codegen(p->filsD); 
      break;
    }
    case AST_MAIN: {
      ts_courante = chercher_table(liste, "MAIN");
      nb_params_courant = 0;
      int nb_locales = compter_locales(p->filsG);

      // FP = SP pour retourner si appel fonction
      printf("LOAD %d\nSTORE %d\n", REG_SP, REG_FP);
      numligne += 2;

      // Réserver les variables locales de main 
      if (nb_locales > 0) {
        printf("LOAD %d\nADD #%d\nSTORE %d\n", REG_SP, nb_locales, REG_SP);
        numligne += 3;
      }

      codegen(p->filsG); // decls 
      codegen(p->filsD); // instructions

      printf("STOP\n"); 
      numligne += 1;
      break;
   }
   case AST_COMP:
      // a <comp> b
      codegen(p->filsG);
      codegen(p->filsD);
      // SP contient adresse de b donc on load b et on store dans REG_TMP
      printf("LOAD @%d\nSTORE %d\n", REG_SP, REG_TMP);
      // On decremente REG_SP
      printf("LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP);
      // On load a et on sub b
      printf("LOAD @%d\nSUB %d\n", REG_SP, REG_TMP);
      numligne += 7;

      if (strcmp(p->comp, "==") == 0) {
        // == : si a - b == 0 -> 1, sinon 0
        printf("JUMZ %d\n", numligne + 3);
        printf("LOAD #0\nJUMP %d\n", numligne + 4);
        printf("LOAD #1\n");
        printf("STORE @%d\n", REG_SP);
        numligne += 5;
      }
      else if (strcmp(p->comp, "!=") == 0) {
        // != : si a - b == 0 -> 0, sinon 1
        printf("JUMZ %d\n", numligne + 3);
        printf("LOAD #1\nJUMP %d\n", numligne + 4);
        printf("LOAD #0\n");
        printf("STORE @%d\n", REG_SP);
        numligne += 5;
      }

      else if (strcmp(p->comp, "<") == 0) {
        // < : si a - b < 0 -> 1, sinon 0
        printf("JUML %d\n", numligne + 3);
        printf("LOAD #0\nJUMP %d\n", numligne + 4);
        printf("LOAD #1\n");
        printf("STORE @%d\n", REG_SP);
        numligne += 5;
      }

      else if (strcmp(p->comp, ">") == 0) {
        // > : si a - b > 0 -> 0, sinon 1
        printf("JUMG %d\n", numligne + 3);
        printf("LOAD #0\nJUMP %d\n", numligne + 4);
        printf("LOAD #1\n");
        printf("STORE @%d\n", REG_SP);
        numligne += 5;
      }

      else if (strcmp(p->comp, ">=") == 0) {
        // >= : si a - b < 0 -> 0, sinon 1
        printf("JUML %d\n", numligne + 3);
        printf("LOAD #1\nJUMP %d\n", numligne + 4);
        printf("LOAD #0\n");
        printf("STORE @%d\n", REG_SP);
        numligne += 5;
      }

      else if (strcmp(p->comp, "<=") == 0) {
        // > : si a - b > 0 -> 0, sinon 1
        printf("JUMG %d\n", numligne + 3);
        printf("LOAD #1\nJUMP %d\n", numligne + 4);
        printf("LOAD #0\n");
        printf("STORE @%d\n", REG_SP);
        numligne += 5;
      }


      else {
        fprintf(stderr, "Erreur interne codegen : Comparateur '%s' inconnu",
                p->comp);
        exit(1);
      }
      break;
  }
}

