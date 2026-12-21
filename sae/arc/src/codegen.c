#include<stdio.h>
#include<stdlib.h>
#include "ast.h"
#include "tabsymb.h"
#include "semantic.h"
int numligne = 0;
int nb_params_courant = 0;
noeud_table *ts_courante = NULL;
noeud_table *ts_global = NULL;
int est_global = 0;

#define REG_SP  1   /* Sommet de pile avant géré en C maintenant direct en adresse,choix fait apres probleme rencontreé sur le if/else */
#define REG_RET 2   /* Valeur / adresse de retour */
#define REG_FP  3   /* depart fonction dans pile */
#define REG_TMP 4   /* Registre temporaire pour adressage indirect (@4) */

static int compter_params(ast *p) {
    if (p == NULL || p->type != AST_PARAM) return 0;
    return 1 + compter_params(p->filsG);
}

static int compter_locales(ast *p) {
    if (p == NULL) return 0;
    if (p->type == AST_INIT) return 1;
    if (p->type == AST_DECLA) return compter_locales(p->filsG) + compter_locales(p->filsD);
    return 0;
}

//Le nombre retourné est le nombre de cases à ajouter (ou retirer) à FP pour tomber exactement sur la bonne variable dans la pile
static int offset_var(const char *id, int *est_global) {
    int idx = -1;

    if (ts_courante != NULL) {
        idx = rechercher_id(id, ts_courante);
        if (idx != -1) {
            *est_global = 0;
            if (idx <= nb_params_courant) { // si < c'est un param et pas une local car dans la table de la fonction on empile parametre avant variable local
                return -2 - (nb_params_courant - idx); // -2 pour sauter FP et ancien FP neg donc on recule
            } else {
                return idx - nb_params_courant; // pos donc on avance
            }
        }
    }

    if (ts_global != NULL) {
        idx = rechercher_id(id, ts_global);
        if (idx != -1) {
            *est_global = 1;
            return 4 + idx; // 4 car 4 rep reserve au depart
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
    case AST_PROG:
      codegen(p->filsG);
      codegen(p->filsD);
      break;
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
    numligne += 5;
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
      break;
    case AST_NB:
      printf("LOAD %d \nADD #1 \nSTORE %d ",REG_SP,REG_SP);
      printf("LOAD #%d \nSTORE %d\n",p->valeur,REG_SP);
      numligne += 5;
      break;
    case AST_TQ:{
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
}

