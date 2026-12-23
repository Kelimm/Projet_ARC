#include<stdio.h>
#include<stdlib.h>
#include "ast.h"
#include "tabsymb.h"
#include "semantic.h"
#include "codegen.h"

extern FILE *exefile;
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
      fprintf(exefile, "LOAD @%d\n", REG_SP);
      fprintf(exefile, "STORE %d\n", REG_TMP);
      fprintf(exefile, "LOAD %d\n", REG_SP);
      fprintf(exefile, "SUB #1\n");
      fprintf(exefile, "STORE %d\n", REG_SP);
      numligne += 5;

      fprintf(exefile, "LOAD @%d\n", REG_SP);
      switch (p->op) {
        case '+': fprintf(exefile, "ADD %d\n", REG_TMP); break;
        case '-': fprintf(exefile, "SUB %d\n", REG_TMP); break;
        case '*': fprintf(exefile, "MUL %d\n", REG_TMP); break;
        case '/': fprintf(exefile, "DIV %d\n", REG_TMP); break;
	case '%': fprintf(exefile, "MOD %d\n", REG_TMP); break; 
        default:
            fprintf(stderr, "Erreur codegen : opérateur inconnu '%c'\n", p->op);
            exit(1);
    }
      fprintf(exefile, "STORE @%d\n", REG_SP);
      numligne += 3;
      break;
    case AST_ID: {
      int est_global = 0;
      int off = offset_var(p->id, &est_global);
      if (est_global) {
        fprintf(exefile, "LOAD %d\n", off);
	numligne += 1;
    } else if (off < 0) {
        fprintf(exefile, "LOAD 3\n");
        fprintf(exefile, "SUB #%d\n", -off);
        fprintf(exefile, "STORE 4\n");
        fprintf(exefile, "LOAD @4\n");
	numligne += 4;
    } else {
        fprintf(exefile, "LOAD 3\n");
        fprintf(exefile, "ADD #%d\n", off);
        fprintf(exefile, "STORE 4\n");
        fprintf(exefile, "LOAD @4\n");
	numligne += 4;
    }
    fprintf(exefile, "STORE %d\nLOAD %d\nADD #1\nSTORE %d\nLOAD %d\nSTORE @%d\n",REG_TMP, REG_SP, REG_SP, REG_TMP, REG_SP);
    numligne += 6;
    break;
    }
    case AST_AFF:{
      codegen(p->filsG);
      int est_global = 0;
      int off = offset_var(p->id, &est_global);
      if (est_global) { //si var global
	fprintf(exefile, "LOAD @%d\n", REG_SP);
	fprintf(exefile, "STORE %d\n",off);
	numligne += 2 ;
      } else if (off < 0) { //si parametre
        fprintf(exefile, "LOAD 3\n");
        fprintf(exefile, "SUB #%d\n", -off);
        fprintf(exefile, "STORE 4\n");
	fprintf(exefile, "LOAD @%d\n", REG_SP);
        fprintf(exefile, "STORE @4\n");
	numligne += 5 ;
      } else { //si var local
        fprintf(exefile, "LOAD 3\n");
        fprintf(exefile, "ADD #%d\n", off);
        fprintf(exefile, "STORE 4\n");
	fprintf(exefile, "LOAD @%d\n", REG_SP);
        fprintf(exefile, "STORE @4\n");
	numligne += 5 ;
    }
      //mise a jour sommet pile
      fprintf(exefile, "LOAD %d\n", REG_SP);
      fprintf(exefile, "SUB #1\n");
      fprintf(exefile, "STORE %d\n", REG_SP);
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
          fprintf(exefile, "LOAD @%d\nSTORE %d\n", REG_SP, off);
          numligne += 2;
        } else if (off < 0) {
          fprintf(exefile, "LOAD %d\nSUB #%d\nSTORE %d\nLOAD @%d\nSTORE @%d\n",
                 REG_FP, -off, REG_TMP, REG_SP, REG_TMP);
          numligne += 5;
        } else {
          fprintf(exefile, "LOAD %d\nADD #%d\nSTORE %d\nLOAD @%d\nSTORE @%d\n",
                 REG_FP, off, REG_TMP, REG_SP, REG_TMP);
          numligne += 5;
        }
        fprintf(exefile, "LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP);
        numligne += 3;
      }
      break;
    case AST_NB:
      fprintf(exefile, "LOAD %d\nADD #1\nSTORE %d\n",REG_SP,REG_SP);
      fprintf(exefile, "LOAD #%d\nSTORE @%d\n",p->valeur,REG_SP);
      numligne += 5;
      break;
    case AST_TQ:{
      int num_d = numligne;
      codegen(p->filsG);
      // Sauvegarde de la condition, dépile, recharger pour JUMZ 
      fprintf(exefile, "LOAD @%d\nSTORE %d\n", REG_SP, REG_TMP);
      fprintf(exefile, "LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP);
      fprintf(exefile, "LOAD %d\n", REG_TMP);
      numligne += 6;
      fprintf(exefile, "JUMZ %d\n", numligne + (p->filsD ? p->filsD->codelen : 0) + 2); 
      numligne ++;
      codegen(p->filsD);
      fprintf(exefile, "JUMP %d\n",num_d);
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
      fprintf(exefile, "LOAD %d\nADD #1\nSTORE %d\n", REG_SP, REG_SP);
      fprintf(exefile, "LOAD %d\nSTORE @%d\n", REG_FP, REG_SP);
      numligne += 5;

      //nouveau FP
      fprintf(exefile, "LOAD %d\nSTORE %d\n", REG_SP, REG_FP);
      numligne += 2;

      //incremente sommet pile au nombre de VAR local
      if (nb_locales > 0) {
        fprintf(exefile, "LOAD %d\nADD #%d\nSTORE %d\n", REG_SP, nb_locales, REG_SP);
        numligne += 3;
      }
      codegen(p->filsD);
      
      fprintf(exefile, "LOAD %d\nSTORE %d\n", REG_FP, REG_SP);
      fprintf(exefile, "LOAD @%d\nSTORE %d\n", REG_SP, REG_FP); //Retour à l'ancien FP
      fprintf(exefile, "LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP);
      numligne += 7;

      //retour au main ou fonc dans fonc
      fprintf(exefile, "LOAD @%d\nSTORE %d\n", REG_SP, REG_TMP);
      fprintf(exefile, "LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP);
      fprintf(exefile, "JUMP @%d\n", REG_TMP);
      numligne += 6;
      
      ts_courante = ts_save;
      nb_params_courant = nb_params_save;
      break;
    }
    case AST_RETOUR:
      codegen(p->filsG);
      fprintf(exefile, "LOAD @%d\nSTORE %d\n",REG_SP,REG_RET);//on stock la valeur de retour dans repertoire 2
      fprintf(exefile, "LOAD %d\nSUB #1\nSTORE %d\n",REG_SP,REG_SP);
      numligne += 5;
      break;
    case AST_LF_MAIN:
      if (p->filsG != NULL) {
	fprintf(exefile, "JUMP %d\n", numligne + p->filsG->codelen + 1);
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
      fprintf(exefile, "LOAD %d\nADD #1\nSTORE %d\n", REG_SP, REG_SP);
      fprintf(exefile, "LOAD #%d\nSTORE @%d\n", addr_ret, REG_SP);
      fprintf(exefile, "JUMP %d\n", addr_fonct);
      numligne += 6;

      if (nb_args > 0) { //On depile les arguments car apres appel on en a plus besoin
        fprintf(exefile, "LOAD %d\nSUB #%d\nSTORE %d\n", REG_SP, nb_args, REG_SP);
        numligne += 3;
      }

      //On empile la valeur de retour qui se trouve dans le repertoire 2
      fprintf(exefile, "LOAD %d\nADD #1\nSTORE %d\n", REG_SP, REG_SP);
      fprintf(exefile, "LOAD %d\nSTORE @%d\n", REG_RET, REG_SP);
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
      fprintf(exefile, "LOAD #%d\nSTORE %d\n", base, REG_SP);
      fprintf(exefile, "LOAD %d\nSTORE %d\n", REG_SP, REG_FP);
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
      fprintf(exefile, "LOAD %d\nSTORE %d\n", REG_SP, REG_FP);
      numligne += 2;

      // Réserver les variables locales de main 
      if (nb_locales > 0) {
        fprintf(exefile, "LOAD %d\nADD #%d\nSTORE %d\n", REG_SP, nb_locales, REG_SP);
        numligne += 3;
      }

      codegen(p->filsG); // decls 
      codegen(p->filsD); // instructions

      fprintf(exefile, "STOP\n"); 
      numligne += 1;
      break;
   }
   case AST_COMP:
      // a <comp> b
      codegen(p->filsG);
      codegen(p->filsD);
      // SP contient adresse de b donc on load b et on store dans REG_TMP
      fprintf(exefile, "LOAD @%d\nSTORE %d\n", REG_SP, REG_TMP);
      // On decremente REG_SP
      fprintf(exefile, "LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP);
      // On load a et on sub b
      fprintf(exefile, "LOAD @%d\nSUB %d\n", REG_SP, REG_TMP);
      numligne += 7;

      if (strcmp(p->comp, "==") == 0) {
        // == : si a - b == 0 -> 1, sinon 0
        fprintf(exefile, "JUMZ %d\n", numligne + 3);
        fprintf(exefile, "LOAD #0\nJUMP %d\n", numligne + 4);
        fprintf(exefile, "LOAD #1\n");
        fprintf(exefile, "STORE @%d\n", REG_SP);
        numligne += 5;
      }
      else if (strcmp(p->comp, "!=") == 0) {
        // != : si a - b == 0 -> 0, sinon 1
        fprintf(exefile, "JUMZ %d\n", numligne + 3);
        fprintf(exefile, "LOAD #1\nJUMP %d\n", numligne + 4);
        fprintf(exefile, "LOAD #0\n");
        fprintf(exefile, "STORE @%d\n", REG_SP);
        numligne += 5;
      }

      else if (strcmp(p->comp, "<") == 0) {
        // < : si a - b < 0 -> 1, sinon 0
        fprintf(exefile, "JUML %d\n", numligne + 3);
        fprintf(exefile, "LOAD #0\nJUMP %d\n", numligne + 4);
        fprintf(exefile, "LOAD #1\n");
        fprintf(exefile, "STORE @%d\n", REG_SP);
        numligne += 5;
      }

      else if (strcmp(p->comp, ">") == 0) {
        // > : si a - b > 0 -> 0, sinon 1
        fprintf(exefile, "JUMG %d\n", numligne + 3);
        fprintf(exefile, "LOAD #0\nJUMP %d\n", numligne + 4);
        fprintf(exefile, "LOAD #1\n");
        fprintf(exefile, "STORE @%d\n", REG_SP);
        numligne += 5;
      }

      else if (strcmp(p->comp, ">=") == 0) {
        // >= : si a - b < 0 -> 0, sinon 1
        fprintf(exefile, "JUML %d\n", numligne + 3);
        fprintf(exefile, "LOAD #1\nJUMP %d\n", numligne + 4);
        fprintf(exefile, "LOAD #0\n");
        fprintf(exefile, "STORE @%d\n", REG_SP);
        numligne += 5;
      }

      else if (strcmp(p->comp, "<=") == 0) {
        // > : si a - b > 0 -> 0, sinon 1
        fprintf(exefile, "JUMG %d\n", numligne + 3);
        fprintf(exefile, "LOAD #1\nJUMP %d\n", numligne + 4);
        fprintf(exefile, "LOAD #0\n");
        fprintf(exefile, "STORE @%d\n", REG_SP);
        numligne += 5;
      }


      else {
        fprintf(stderr, "Erreur interne codegen : Comparateur '%s' inconnu",
                p->comp);
        exit(1);
      }
      break;

   case AST_SI :
      {
      ast* alors = p->filsD->filsG;
      ast* sinon = p->filsD->filsD;
      int len_alors = alors ? alors->codelen : 0;
      int len_sinon = sinon ? sinon->codelen : 0;

      codegen(p->filsG);
      // On dépile la condition
      fprintf(exefile, "LOAD @%d\nSTORE %d\n", REG_SP, REG_TMP);
      // On decremente la pile
      fprintf(exefile, "LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP);
      // On load le resultat de la condition
      fprintf(exefile, "LOAD %d\n", REG_TMP);
      numligne += 6;

      if (sinon == NULL) {
        // + 1 car on compte la ligne du JUMZ car numligne incrementé après
        fprintf(exefile, "JUMZ %d\n", numligne + len_alors + 1);
        numligne++;
        codegen(alors);
      } else {
        // + 2 car on saute apres le JUMP et comme au dessus on compte JUMZ
        fprintf(exefile, "JUMZ %d\n", numligne + len_alors + 2);
        numligne++;
        codegen(alors);
        // + 1 car on compte que JUMP comme pour le premier JUMZ
        fprintf(exefile, "JUMP %d\n", numligne + len_sinon + 1);
        numligne++;
        codegen(sinon);
      }
      break;

      }
  }

}

