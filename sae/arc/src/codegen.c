#include<stdio.h>
#include<stdlib.h>
#include "ast.h"
#include "tabsymb.h"
#include "semantic.h"
#include "codegen.h"

extern FILE *exefile;
extern int mode_objet;
int numligne = 0;
int nb_params_courant = 0;
noeud_table *ts_courante = NULL;
noeud_table *ts_global = NULL;

// ecrit un saut interne (jump jumz juml jumg)
// avant la compilation separee ces adresses etaient ecrites en dur car un seul fichier commencait toujours a la ligne 0
// avec la compilation separee un module peut etre place plus loin dans le ram final donc on prefixe par REL: pour que le linker ajoute +base sans toucher aux vrais nombres
//on a donc du rempalcer tout les JUMP des tq etc par ca pour calculer leur decalage a chaque fois
static void ecrire_saut(const char *op, int addr) {
  if (mode_objet) {
    fprintf(exefile, "%s REL:%d\n", op, addr);
  } else {
    fprintf(exefile, "%s %d\n", op, addr);
  }
}

// ecrit le chargement de l adresse de retour avant un appel de fonction ou procedure
// en mode objet RET: evite de confondre une adresse de retour avec un entier ordinaire LOAD #n
static void ecrire_addr_retour(int addr) {
  if (mode_objet) {
    fprintf(exefile, "LOAD #RET:%d\n", addr);
  } else {
    fprintf(exefile, "LOAD #%d\n", addr);
  }
}

// ecrit un acces a une variable globale (ou son adresse si imm vaut 1)
// en mode objet GLOB: permet au linker de decaler les cases memoire si plusieurs fichiers ont des globales
// hors mode objet on ajoute les 4 registres reserves ici (en mode objet linker.c ajoute 4 + base_globale)
static void ecrire_globale(const char *op, int imm, int off) {
  if (mode_objet) {
    fprintf(exefile, "%s %sGLOB:%d\n", op, imm ? "#" : "", off);
  } else {
    fprintf(exefile, "%s %s%d\n", op, imm ? "#" : "", 4 + off);
  }
}

// table de symbole ne gere plus les valeurs elle sert juste a instancier les variables depuis l'ast dans la bonne table de symbole
//toutes les variables sont stocké dans la pile et on retrouve leurs valeurs grace a la fonction offset qui part de l'adresse de depart des local

#define REG_SP  1   /* Sommet de pile avant géré en C maintenant direct en adresse,choix fait apres probleme rencontreé sur le if/else depare à 1 car acc vaut 0 */
#define REG_RET 2   /* Valeur / adresse de retour */
#define REG_FP  3   /* depart fonction dans pile */
#define REG_TMP 4   /* Registre temporaire pour adressage indirect (@4) */

  //calcul le point de depart de la fonction suivante : celle apres celle ci
static int calculer_adresses_fonctions(ast *p, int addr) {
    if (p == NULL) return addr;
    if (p->type == AST_LF) {
        addr = calculer_adresses_fonctions(p->filsG, addr);
        return calculer_adresses_fonctions(p->filsD, addr);
    } else if (p->type == AST_FONCT || p->type == AST_PROC) {
        int idx = rechercher_id(p->id, ts_global);
        ts_global->table[idx].val = addr; //stock le point de depart de la fonction acuelle
        return addr + p->codelen;
    }
    return addr;
}

static int compter_locales(ast *p) { //conter
    if (p == NULL) return 0;
    if (p->type == AST_INIT) return 1;
    if (p->type == AST_DECLA) return compter_locales(p->filsG) + compter_locales(p->filsD);
    if (p->type == AST_DECLA_TAB) return p->valeur;
    return 0;
}

//Le nombre retourné est le nombre de cases à ajouter (ou retirer) à FP pour tomber exactement sur la bonne variable dans la pile
// ORDRE : PARAMETRE RETOUR ANCIEN FP VARIABLES
static int offset_var(char *id, int *est_global) {
    int idx = -1;

    if (ts_courante != NULL && ts_courante != ts_global) {
        idx = rechercher_id(id, ts_courante);
        if (idx != -1) {
            *est_global = 0;
            if (idx <= nb_params_courant) { // si <= c'est un param et pas une locale alors il est avant  dans la table de la fonction on empile parametre avant variable local (idx commence à 1) 
                return -2 - (nb_params_courant - idx); // -2 pour sauter ancien FP (en FP) et addr_ret (en FP-1), neg donc on recule
            } else {
                return ts_courante->table[idx].offset; // pos donc on avance (idx commence à 1) calculé avant present dans la table
            }
        }
    }

    if (ts_global != NULL) {
        idx = rechercher_id(id, ts_global);
        if (idx != -1) {
            *est_global = 1;
            return ts_global->table[idx].offset; // offset brut (sans +4) ajoute par ecrire_globale ou linker.c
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
      if (p->op == '!') {
        codegen(p->filsG);
        fprintf(exefile, "LOAD @%d\n", REG_SP);
        ecrire_saut("JUMZ", numligne + 4);
        fprintf(exefile, "LOAD #0\n"); //cas vrai donc on inverse
        ecrire_saut("JUMP", numligne + 5); //saut au load 
        fprintf(exefile, "LOAD #1\n"); //cas faux on met 1 pour inverser 
        fprintf(exefile, "STORE @%d\n", REG_SP);
        numligne += 6;
        break;
      }
      if (p->op =='~') {
	codegen(p->filsG);
	fprintf(exefile, "LOAD @%d\n", REG_SP);
        fprintf(exefile, "STORE %d\n", REG_TMP); //oblige d'utiliser tmp car on peut pas SUB @
        fprintf(exefile, "LOAD #0\n");
        fprintf(exefile, "SUB %d\n", REG_TMP);
        fprintf(exefile, "STORE @%d\n", REG_SP);
        numligne += 5;
	break;
      }
      codegen(p->filsG);
      codegen(p->filsD);
      fprintf(exefile, "LOAD @%d\n", REG_SP); //recupere le nb empilé dans la pile
      fprintf(exefile, "STORE %d\n", REG_TMP);
      fprintf(exefile, "LOAD %d\n", REG_SP); //mise a jour sommet pile
      fprintf(exefile, "SUB #1\n");
      fprintf(exefile, "STORE %d\n", REG_SP);
      numligne += 5;
      //ici sommet pile a fils g et tmp a fils d
      fprintf(exefile, "LOAD @%d\n", REG_SP);

      numligne += 1;
      switch (p->op) { //gestion des differentes oprations
        case '+': fprintf(exefile, "ADD %d\n", REG_TMP); numligne += 1; break;
        case '-': fprintf(exefile, "SUB %d\n", REG_TMP); numligne += 1; break;
        case '*': fprintf(exefile, "MUL %d\n", REG_TMP); numligne += 1; break;
        case '/': fprintf(exefile, "DIV %d\n", REG_TMP); numligne += 1; break;
	case '%': fprintf(exefile, "MOD %d\n", REG_TMP); numligne += 1; break;
	case '&':
          ecrire_saut("JUMZ", numligne + 5); //saute direct a la fin car sera 0 de sur
          fprintf(exefile, "LOAD %d\n", REG_TMP);
          ecrire_saut("JUMZ", numligne + 5); //test de la deuxieme valeur pour deduire la valeur
          fprintf(exefile, "LOAD #1\n");
          ecrire_saut("JUMP", numligne + 6); //saute le jump 0
          fprintf(exefile, "LOAD #0\n");
          numligne += 6;
          break;
        case '|':
          ecrire_saut("JUMZ", numligne + 2); //on prend en compte que y en a un qui vaut 0 
          ecrire_saut("JUMP", numligne + 4); //sera vrai quoi qu'il arrive
          fprintf(exefile, "LOAD %d\n", REG_TMP);
          ecrire_saut("JUMZ", numligne + 6); //Si aussi 0 alors les deux faux
          fprintf(exefile, "LOAD #1\n");
          ecrire_saut("JUMP", numligne + 7);
          fprintf(exefile, "LOAD #0\n");
          numligne += 7;
	  break;
        default:
            fprintf(stderr, "Erreur codegen : opérateur inconnu '%c'\n", p->op);
            exit(1);
        }
        fprintf(exefile, "STORE @%d\n", REG_SP);
        numligne += 1;
        break;
    case AST_ID: {
      int est_global = 0;
      int off = offset_var(p->id, &est_global); //verifie si on a une variable local ou global et calcul sa position dans la pile
      //gestion de la pile en fonction 
      if (est_global) {
        ecrire_globale("LOAD", 0, off);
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
      int off = offset_var(p->id, &est_global);//pareil que pour id
      if (est_global) { //si var global
	fprintf(exefile, "LOAD @%d\n", REG_SP);
	ecrire_globale("STORE", 0, off);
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
      //mise a jour sommet pile -1 car on a stocke la valeur a la bonne position dans la pile
      fprintf(exefile, "LOAD %d\n", REG_SP);
      fprintf(exefile, "SUB #1\n");
      fprintf(exefile, "STORE %d\n", REG_SP);
      numligne += 3 ;
      break;
    }
    case AST_INIT: //declaration d'une expression on ne gere pas sa position dans la pile c'est deja fais avec compter_local dans main fonc et prog
      if (p->filsG != NULL) { //Si on a initialise valeur a la declaration on la stocke a la pose de la var dans la pile
        codegen(p->filsG);
        int est_global = 0;
        int off = offset_var(p->id, &est_global);
        if (est_global) {
          fprintf(exefile, "LOAD @%d\n", REG_SP);
          ecrire_globale("STORE", 0, off);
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
    case AST_NB: //Ajout d'un nombre dans la pile
      fprintf(exefile, "LOAD %d\nADD #1\nSTORE %d\n",REG_SP,REG_SP);
      fprintf(exefile, "LOAD #%d\nSTORE @%d\n",p->valeur,REG_SP);
      numligne += 5;
      break;
    case AST_TQ:{
      int num_d = numligne;
      codegen(p->filsG);//condition de boucle, le code apparait avant tout
      // Sauvegarde de la condition, dépile, recharger pour JUMZ 
      fprintf(exefile, "LOAD @%d\nSTORE %d\n", REG_SP, REG_TMP); //charge le resultat de la condition et store dans tmp 4
      fprintf(exefile, "LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP);
      fprintf(exefile, "LOAD %d\n", REG_TMP);
      numligne += 6;
      ecrire_saut("JUMZ", numligne + (p->filsD ? p->filsD->codelen : 0) + 2); //si cond non valide on saute a la fin du tq filsg est deja dans num ligne +2 pour les 2 jump
      numligne ++;
      codegen(p->filsD);
      ecrire_saut("JUMP", num_d);//retour avant la condition
      numligne ++;
      break;
    }
    // ne genere rien pour un prototype externe son code est dans un autre fichier objet et son adresse sera resolue par le linker via son nom
    case AST_EXTERN_FONCT:
    case AST_EXTERN_PROC:
      break;
    case AST_PROC:
    case AST_FONCT:{
      int dx_f = rechercher_id(p->id, ts_global);
      if (ts_global->table[dx_f].val != numligne) { //verifie que la position dans la pile de la fonctions et bien la bonne calcule au debut 
        fprintf(stderr, "Erreur interne codegen : adresse de '%s' attendue %d, obtenue %d\n",
                p->id, ts_global->table[dx_f].val, numligne);
        exit(1);
      }
      //sauvegarde du contexte pour les fonctions imbriqué
      noeud_table* ts_save = ts_courante; 
      int nb_params_save = nb_params_courant;

      //recuperations de toutes les donnes de la fonctions pour les appels 
      ts_courante = chercher_table(liste,p->id);
      nb_params_courant = compter_params(p->filsG);

      //compte le nombre de var a stocker dans la pile
      int nb_locales = p->filsD ? compter_locales(p->filsD->filsG) : 0;

      //ancien FP
      fprintf(exefile, "LOAD %d\nADD #1\nSTORE %d\n", REG_SP, REG_SP);
      fprintf(exefile, "LOAD %d\nSTORE @%d\n", REG_FP, REG_SP); //Stockage de l'ancien FP pour retourner au bon endroit de la pile apres fin fonction
      numligne += 5;

      //nouveau FP pour la gestions de toutes les exp tq etc dans la fonction
      fprintf(exefile, "LOAD %d\nSTORE %d\n", REG_SP, REG_FP);
      numligne += 2;

      //incremente sommet pile au nombre de VAR local pour leur reserver l'espace
      if (nb_locales > 0) {
        fprintf(exefile, "LOAD %d\nADD #%d\nSTORE %d\n", REG_SP, nb_locales, REG_SP);
        numligne += 3;
      }
      codegen(p->filsD); //execution du corps de la fonction
      
      fprintf(exefile, "LOAD %d\nSTORE %d\n", REG_FP, REG_SP); //remet le sommet pile a l'ancienne fonction ou main
      fprintf(exefile, "LOAD @%d\nSTORE %d\n", REG_SP, REG_FP); //Retour à l'ancien FP pour preparer le JUMP
      fprintf(exefile, "LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP); //recule de 1 plus besoind de l'ancien FP
      numligne += 7;

      //retour au main ou fonc dans fonc
      fprintf(exefile, "LOAD @%d\nSTORE %d\n", REG_SP, REG_TMP);
      fprintf(exefile, "LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP);
      fprintf(exefile, "JUMP @%d\n", REG_TMP);
      numligne += 6;

      //pas de gestion de retout deja géré dans le case de ast_retour
      
      ts_courante = ts_save;
      nb_params_courant = nb_params_save;
      break;
    }
    case AST_RETOUR:
      codegen(p->filsG);
      fprintf(exefile, "LOAD @%d\nSTORE %d\n",REG_SP,REG_RET);//on stock la valeur de retour dans repertoire 2
      fprintf(exefile, "LOAD %d\nSUB #1\nSTORE %d\n",REG_SP,REG_SP);//on l'enleve de la pile
      numligne += 5;
      break;
    case AST_LF_MAIN: // on met le jump vers le main avant d'ecrire le code ram de toutes les fonctions, pas de jump si pas de fonction
      // en mode objet le linker ecrit le saut initial vers main apres avoir assemble tous les fichiers objet
      if (!mode_objet && p->filsG != NULL) {
	fprintf(exefile, "JUMP %d\n", numligne + p->filsG->codelen + 1);
	numligne++;
	codegen(p->filsG);
      } else {
	codegen(p->filsG);
      }
      codegen(p->filsD);
      break;

    // tous les memes justes des appels aux autres code gen
    case AST_LF:
    case AST_DECLA:
    case AST_LI:
    case AST_CORPS:
    case AST_BLOC:
    case AST_ARG:
      codegen(p->filsG);
      codegen(p->filsD);
      break;
      
    case AST_APPEL_PROC:{
      int idx = rechercher_id(p->id, ts_global);
      int nb_args = ts_global->table[idx].taille; //taille stock le nb parametre de la fonction
      int addr_fonct = ts_global->table[idx].val; //point de depart de la fonc calcule au debut 

      //Empiler les arguments ID NB OP sa depend ce qu'on y met 
      codegen(p->filsD);

      // Empiler l'adresse de retour et sauter
      int addr_ret = numligne + 6;
      fprintf(exefile, "LOAD %d\nADD #1\nSTORE %d\n", REG_SP, REG_SP);
      // ecrire_addr_retour ajoute RET: pour que le linker ajoute +base si ce fichier n est pas place a la ligne 0 (y compris un module sans main)
      ecrire_addr_retour(addr_ret);
      fprintf(exefile, "STORE @%d\n", REG_SP);
      // le jump ne passe pas par ecrire_addr_retour car il vise une autre fonction qui peut etre dans un autre fichier
      // en mode objet on ecrit donc le nom de la procedure pour que le linker le remplace par base du module cible + offset
      if (mode_objet) {
        fprintf(exefile, "JUMP %s\n", p->id);
      } else {
        fprintf(exefile, "JUMP %d\n", addr_fonct);
      }
      numligne += 6;

      if (nb_args > 0) { //On depile les arguments car apres appel on en a plus besoin
        fprintf(exefile, "LOAD %d\nSUB #%d\nSTORE %d\n", REG_SP, nb_args, REG_SP);
        numligne += 3;
      }

      break;
    }
    case AST_APPEL:{
      int idx = rechercher_id(p->id, ts_global);
      int nb_args = ts_global->table[idx].taille; //taille stock le nb parametre de la fonction
      int addr_fonct = ts_global->table[idx].val; //point de depart de la fonc calcule au debut 

      //Empiler les arguments ID NB OP sa depend ce qu'on y met 
      codegen(p->filsD);

      // Empiler l'adresse de retour et sauter
      int addr_ret = numligne + 6;
      fprintf(exefile, "LOAD %d\nADD #1\nSTORE %d\n", REG_SP, REG_SP);
      ecrire_addr_retour(addr_ret);
      fprintf(exefile, "STORE @%d\n", REG_SP);
      if (mode_objet) {
        fprintf(exefile, "JUMP %s\n", p->id);
      } else {
        fprintf(exefile, "JUMP %d\n", addr_fonct);
      }
      numligne += 6;

      if (nb_args > 0) { //On depile les arguments car apres appel on en a plus besoin
        fprintf(exefile, "LOAD %d\nSUB #%d\nSTORE %d\n", REG_SP, nb_args, REG_SP);
        numligne += 3;
      }

      //On empile la valeur de retour calcule dans fonc qui se trouve dans le repertoire 2
      fprintf(exefile, "LOAD %d\nADD #1\nSTORE %d\n", REG_SP, REG_SP);
      fprintf(exefile, "LOAD %d\nSTORE @%d\n", REG_RET, REG_SP);
      numligne += 5;
      break;
    }
    case AST_PROG: { //point de depart de tous 
      ts_global = chercher_table(liste, "GLOBAL");
      ts_courante = ts_global; //la courante est globale pour l'instant
      nb_params_courant = 0;

      if (mode_objet) {
        int a_main = (p->filsD != NULL && p->filsD->filsD != NULL) ? 1 : 0;
        int len_foncts = (p->filsD != NULL && p->filsD->filsG != NULL) ? p->filsD->filsG->codelen : 0;
        int len_main = a_main ? p->filsD->filsD->codelen : 0;
        int taille_init = p->filsG ? p->filsG->codelen : 0;
        int nb_glob = ts_global->case_libre - 1;
        int decalage_main = a_main ? len_foncts : -1;

        // les fonctions sont placees a partir de 0 dans la section code du fichier objet
        if (p->filsD != NULL && p->filsD->filsG != NULL) {
          calculer_adresses_fonctions(p->filsD->filsG, 0);
        }

        // ecrit l en tete objet avec les fonctions exportees et les prototypes externes
        fprintf(exefile, "A_MAIN %d\n", a_main);
        fprintf(exefile, "DECALAGE_MAIN %d\n", decalage_main);
        fprintf(exefile, "GLOBALES %d\n", nb_glob);
        fprintf(exefile, "TAILLE_INIT %d\n", taille_init);
        fprintf(exefile, "TAILLE_CODE %d\n", len_foncts + len_main);
        for (int i = 1; i < ts_global->limite_table; i++) {
          identificateur *sym = &ts_global->table[i];
          if (sym->type == FONCTION || sym->type == PROCEDURE) {
            const char *genre = (sym->type == FONCTION) ? "FONCTION" : "PROCEDURE";
            if (sym->est_externe == 0) {
              // exporte publie une fonction definie dans ce fichier objet avec son offset de depart dans code
              // au link le linker calcule adresse finale = base du module + offset et la branche sur les externe du meme nom
              fprintf(exefile, "EXPORTE %s %s %d %d\n", sym->id, genre, sym->taille, sym->val); //afin de retrouver dans link
            }
          }
        }

        // section init des globales : on remet numligne a 0 donc chaque REL: dans init est relatif au debut de init
        fprintf(exefile, "INIT\n");
        numligne = 0;
        codegen(p->filsG);

        // section code des fonctions et du main : on remet encore numligne a 0 pour ne pas compter les lignes de init
        // comme ca init et code sont deux sections independantes que le linker peut placer chacune a sa base (base_init et base_code)
        fprintf(exefile, "CODE\n");
        numligne = 0;
        codegen(p->filsD);
        break;
      } //code et init a 0 seulement en mode objet

      int addr_fonctions = 4 + (p->filsG ? p->filsG->codelen : 0) + 1; //point de depart de la premiere fonctions
      if (p->filsD != NULL && p->filsD->filsG != NULL) {
        calculer_adresses_fonctions(p->filsD->filsG, addr_fonctions); //calcul recursivement le point de depart de chaque fonction et stock dans ts
      }

      int base = 4 + compter_locales(p->filsG); //point de depart de la pile
      fprintf(exefile, "LOAD #%d\nSTORE %d\n", base, REG_SP);
      fprintf(exefile, "LOAD %d\nSTORE %d\n", REG_SP, REG_FP); //stock le depart apres global sois de main soit de fonction
      numligne += 4;

      codegen(p->filsG);
      codegen(p->filsD); 
      break;
    }
    case AST_MAIN: {
      ts_courante = chercher_table(liste, "MAIN"); //recupere la table de main
      nb_params_courant = 0;
      int nb_locales = compter_locales(p->filsG); //conte pour l'ajout dans la pile des var locales

      // FP = SP pour retourner si appel fonction
      fprintf(exefile, "LOAD %d\nSTORE %d\n", REG_SP, REG_FP); //stock le point de repere de main dans la pile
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
        ecrire_saut("JUMZ", numligne + 3);
        fprintf(exefile, "LOAD #0\n");
        ecrire_saut("JUMP", numligne + 4);
        fprintf(exefile, "LOAD #1\n");
        fprintf(exefile, "STORE @%d\n", REG_SP);
        numligne += 5;
      }
      else if (strcmp(p->comp, "!=") == 0) {
        // != : si a - b == 0 -> 0, sinon 1
        ecrire_saut("JUMZ", numligne + 3);
        fprintf(exefile, "LOAD #1\n");
        ecrire_saut("JUMP", numligne + 4);
        fprintf(exefile, "LOAD #0\n");
        fprintf(exefile, "STORE @%d\n", REG_SP);
        numligne += 5;
      }

      else if (strcmp(p->comp, "<") == 0) {
        // < : si a - b < 0 -> 1, sinon 0
        ecrire_saut("JUML", numligne + 3);
        fprintf(exefile, "LOAD #0\n");
        ecrire_saut("JUMP", numligne + 4);
        fprintf(exefile, "LOAD #1\n");
        fprintf(exefile, "STORE @%d\n", REG_SP);
        numligne += 5;
      }

      else if (strcmp(p->comp, ">") == 0) {
        // > : si a - b > 0 -> 0, sinon 1
        ecrire_saut("JUMG", numligne + 3);
        fprintf(exefile, "LOAD #0\n");
        ecrire_saut("JUMP", numligne + 4);
        fprintf(exefile, "LOAD #1\n");
        fprintf(exefile, "STORE @%d\n", REG_SP);
        numligne += 5;
      }

      else if (strcmp(p->comp, ">=") == 0) {
        // >= : si a - b < 0 -> 0, sinon 1
        ecrire_saut("JUML", numligne + 3);
        fprintf(exefile, "LOAD #1\n");
        ecrire_saut("JUMP", numligne + 4);
        fprintf(exefile, "LOAD #0\n");
        fprintf(exefile, "STORE @%d\n", REG_SP);
        numligne += 5;
      }

      else if (strcmp(p->comp, "<=") == 0) {
        // > : si a - b > 0 -> 0, sinon 1
        ecrire_saut("JUMG", numligne + 3);
        fprintf(exefile, "LOAD #1\n");
        ecrire_saut("JUMP", numligne + 4);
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

      // On empile la condition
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
        ecrire_saut("JUMZ", numligne + len_alors + 1);
        numligne++;
        codegen(alors);
      } else {
        // + 2 car on saute apres le JUMP et comme au dessus on compte JUMZ
        ecrire_saut("JUMZ", numligne + len_alors + 2);
        numligne++;
        codegen(alors);
        // + 1 car on compte que JUMP comme pour le premier JUMZ
        ecrire_saut("JUMP", numligne + len_sinon + 1);
        numligne++;
        codegen(sinon);
      }
      break;

      }
  case AST_LECTURE_TAB:
  {
    int est_global = 0;
    int off = offset_var(p->id, &est_global);
    codegen(p->filsG);
    fprintf(exefile, "LOAD @%d\n", REG_SP);
    if (!est_global) {
      fprintf(exefile, "ADD %d\n", REG_FP);
      numligne++;
      fprintf(exefile, "ADD #%d\n", off);
    } else {
      ecrire_globale("ADD", 1, off);
    }
    fprintf(exefile, "STORE %d\n", REG_TMP);
    fprintf(exefile, "LOAD @%d\nSTORE @%d\n", REG_TMP, REG_SP);
    numligne += 5;
    break;
  }
  case AST_AFFECT_TAB:
    {
      int est_global = 0;
      int off = offset_var(p->id, &est_global);
      codegen(p->filsD);
      codegen(p->filsG);
      fprintf(exefile, "LOAD @%d\n", REG_SP);
      if (!est_global) {
        fprintf(exefile, "ADD %d\n", REG_FP);
        numligne++;
        fprintf(exefile, "ADD #%d\n", off);
      } else {
        ecrire_globale("ADD", 1, off);
      }
      fprintf(exefile, "STORE %d\n", REG_TMP);
      fprintf(exefile, "LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP);
      fprintf(exefile, "LOAD @%d\nSTORE @%d\n", REG_SP, REG_TMP);
      fprintf(exefile, "LOAD %d\n", REG_SP);
      fprintf(exefile, "SUB #1\n");
      fprintf(exefile, "STORE %d\n", REG_SP);
      numligne += 11;
      break;
    }
    case AST_ADDR: { // pour le & on met dans ptr l'adresse de x c'est a dire sa pose dans la pile 
    int est_global = 0;
    int off = offset_var(p->id, &est_global);
    // sp += 1 (3 lignes)
    fprintf(exefile, "LOAD %d\nADD #1\nSTORE %d\n", REG_SP, REG_SP);
    numligne += 3;
    if (est_global) {
      // global adresse absolue = 4 + base_globale + off (2 lignes total = 5)
      ecrire_globale("LOAD", 1, off);
      fprintf(exefile, "STORE @%d\n", REG_SP);
      numligne += 2;
    } else if (off < 0) {
      // parametre fp - (-off) (3 lignes total = 6)
      fprintf(exefile, "LOAD %d\nSUB #%d\nSTORE @%d\n", REG_FP, -off, REG_SP);
      numligne += 3;
    } else {
      // locale fp + off (3 lignes total = 6)
      fprintf(exefile, "LOAD %d\nADD #%d\nSTORE @%d\n", REG_FP, off, REG_SP);
      numligne += 3;
    }
    break;
  }
  case AST_DEREF_LECT: {
    codegen(p->filsG); // empile l'adresse pointee
    // remplace l'adresse en sommet de pile par la valeur a cette adresse (4 lignes)
    fprintf(exefile, "LOAD @%d\nSTORE %d\n", REG_SP, REG_TMP);
    fprintf(exefile, "LOAD @%d\nSTORE @%d\n", REG_TMP, REG_SP);
    numligne += 4;
    break;
  }
  case AST_DEREF_AFFECT: {
    codegen(p->filsD); // empile la valeur (val)
    codegen(p->filsG); // empile l'adresse (addr) en sommet de pile
    // sauvegarde addr dans reg_tmp (2 lignes)
    fprintf(exefile, "LOAD @%d\nSTORE %d\n", REG_SP, REG_TMP);
    // depile addr (3 lignes)
    fprintf(exefile, "LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP);
    // ecrit val a @reg_tmp (2 lignes)
    fprintf(exefile, "LOAD @%d\nSTORE @%d\n", REG_SP, REG_TMP);
    // depile val (3 lignes)
    fprintf(exefile, "LOAD %d\nSUB #1\nSTORE %d\n", REG_SP, REG_SP);
    numligne += 10;
    break;
  }
  }
}
