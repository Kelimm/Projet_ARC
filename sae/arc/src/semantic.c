#include<stdio.h>
#include<stdlib.h>
#include"ast.h"
#include"tabsymb.h"
#include"semantic.h"

extern char srcname[64]; //var definie dans le parser
extern int opti; // niveau d'optimisation defini dans le parser (-O1, -O2)
static table_symbole ts_global; //definitons des tables + pointeur courant et pointeur sur les tabgles global et main
static table_symbole ts_main;
noeud_table *ptr_global = NULL;
noeud_table *ptr_main = NULL;
noeud_table *ts_courant = NULL;

static int resoudre_var(char *id,int ligne, int est_ecriture, TypeSymbole type_attendu) { //controle de declaration plus renvoie info si la variables est global ou non
  //ecirture pour incrementer le bon et appeler verifier variable unuse de tabsymb
  int idx = rechercher_id(id, ts_courant);
  noeud_table *t = ts_courant;
  if (idx == -1 && ts_courant != ptr_global) {
    idx = rechercher_id(id, ptr_global);
    t = ptr_global;
  }
  if (idx == -1) {
    fprintf(stderr, "%s:%d: erreur semantique: variable '%s' non declaree\n",srcname, ligne, id);
    exit(1);
  }
  int type_ok = (t->table[idx].type == type_attendu) || (type_attendu == ENTIER && t->table[idx].type == POINTEUR);
  if (!type_ok) {
    fprintf(stderr, "%s:%d: erreur semantique: '%s' type incompatible\n", srcname, ligne, id);
    exit(1);
  }
  if (est_ecriture) {
    t->table[idx].nb_ecritures++;
  } else {
    t->table[idx].nb_lectures++;
  }
  return t == ptr_global;
}

static int compter_locales_sem(ast *p) { //comte le nombre de variables local
  if (p == NULL) return 0;
  if (p->type == AST_INIT) return 1;
  if (p->type == AST_DECLA) return compter_locales_sem(p->filsG) + compter_locales_sem(p->filsD);
  if (p->type == AST_DECLA_TAB) return p->valeur;
  return 0;
}

int compter_params(ast *p){ //comte le nombre de parametre d'une fonction 
  if (p == NULL || p->type != AST_PARAM) return 0;
  return 1 + compter_params(p->filsG);
}

static void enregistrer_signatures(ast *p) { //enregistrement dans la table de symbole de toutes les fonctions
  if (p == NULL) return;
  if (p->type == AST_LF) {
    enregistrer_signatures(p->filsG);
    enregistrer_signatures(p->filsD);
  } else if (p->type == AST_FONCT) {
    check_existence(p->id, FONCTION, compter_params(p->filsG), ptr_global,p->ligne);
  } else if (p->type == AST_PROC) {
    check_existence(p->id, PROCEDURE, compter_params(p->filsG), ptr_global,p->ligne);
  // enregistre la signature du prototype externe comme une fonction ou procedure pour verifier les appels avec la meme convention d appel
  // la vraie liaison se fera par le nom au moment du link entre extern et export des fichiers objets
  } else if (p->type == AST_EXTERN_FONCT) {
    check_existence(p->id, FONCTION, compter_params(p->filsG), ptr_global, p->ligne);
    int idx = rechercher_id(p->id, ptr_global);
    if (idx != -1) ptr_global->table[idx].est_externe = 1;
  } else if (p->type == AST_EXTERN_PROC) {
    check_existence(p->id, PROCEDURE, compter_params(p->filsG), ptr_global, p->ligne);
    int idx = rechercher_id(p->id, ptr_global);
    if (idx != -1) ptr_global->table[idx].est_externe = 1;
  }
}

void semantic(ast* p)
{
  if (p == NULL){return;}
  switch(p->type){
  case AST_DECLA: //decla appel les enfants donc codegen n'augmente pas
  case AST_LI: //Meme case on les mets donc tous ensembles
  case AST_BLOC:
  case AST_CORPS:
  case AST_ARG:
  case AST_LF:
    semantic(p->filsG);
    semantic(p->filsD);
    p->codelen = (p->filsG ? p->filsG->codelen : 0) + (p->filsD ? p->filsD->codelen : 0);
    break;
  case AST_INIT: // filsG est EXP
    semantic(p->filsG);
    if(p->est_pointeur == 1){
      check_existence(p->id,POINTEUR,1,ts_courant,p->ligne); //ajout dans la table si pas encore presente
    }
    else{
      check_existence(p->id,ENTIER,1,ts_courant,p->ligne); //ajout dans la table si pas encore presente
    }
    if(p->filsG != NULL){
      int idx = rechercher_id(p->id, ts_courant);
      if (idx != -1) ts_courant->table[idx].nb_ecritures++;
      p->codelen = p->filsG->codelen + (ts_courant == ptr_global ? 5 : 8); //en fonction de global ou non
    } else {
      p->codelen = 0;
    }
    break;
  case AST_OP:
    semantic(p->filsG);
    if (p->filsD != NULL) {
      semantic(p->filsD);
      if (p->op == '&') {
        p->codelen = p->filsG->codelen + p->filsD->codelen + 13;
      } else if (p->op == '|') {
        p->codelen = p->filsG->codelen + p->filsD->codelen + 14;
      }else {
        p->codelen = p->filsG->codelen + p->filsD->codelen + 8;
      }
    }else if (p->op == '~') {
	p->codelen = p->filsG->codelen + 5;
    }else {
      p->codelen = p->filsG->codelen + 6;
    }
    break;
  case AST_AFF: {
    int est_global = resoudre_var(p->id, p->ligne, 1, ENTIER); //pour savoir si la variabes est global et donc adapte la longeur du codelen
    semantic(p->filsG);
    p->codelen = p->filsG->codelen + (est_global ? 5 : 8);
    break;
  }
  case AST_ID: {
    int est_global = resoudre_var(p->id, p->ligne, 0, ENTIER); //pareil que pour AFF
    p->codelen = est_global ? 7 : 10;
    break;
  }
  case AST_NB: 
    p->codelen = 5;
    break;
  case AST_TQ: //on calcul la longeur du tq, pas d'action special a part appeler les enfants
    semantic(p->filsG);
    semantic(p->filsD);
    if (p->filsG != NULL && p->filsG->type == AST_NB && p->filsG->valeur == 0) {
      if (p->filsD != NULL) { //si 0 alors quoi qu'il arrive on ne rentrera jamais dans la boucle, on ne bloque pas si le corps est vide
        fprintf(stderr, "%s:%d: avertissement: code mort (boucle jamais executee)\n",
                srcname, p->ligne);
      }
      if (opti > 0) {
        FreeAst(p->filsG);
        FreeAst(p->filsD);
        p->type = AST_LI;
        strcpy(p->type_str, "LI");
        p->filsG = NULL;
        p->filsD = NULL;
        p->codelen = 0;
        break;
      }
    }
    p->codelen = p->filsG->codelen + (p->filsD ? p->filsD->codelen : 0) + 8;
    break;
  case AST_PROG: //on fais pointer les pointeurs de table sur les bonnes tables
    ptr_main = ajouter_table(&liste,"MAIN",ts_main);
    ptr_global = ajouter_table(&liste,"GLOBAL",ts_global);
    ts_courant = ptr_global; //la courante actuel est la global
    semantic(p->filsG);
    semantic(p->filsD);
    break;
  case AST_LF_MAIN:
    enregistrer_signatures(p->filsG); //on enregistre recursivement toutes les fonctions dans la ts global
    semantic(p->filsG);
    semantic(p->filsD);
    break;
  case AST_MAIN:
    ts_courant = ptr_main; //la ts_courante est main
    semantic(p->filsG);
    semantic(p->filsD);
    int nb_locales_main = compter_locales_sem(p->filsG);
    p->codelen = 2 + (nb_locales_main > 0 ? 3 : 0) + (p->filsG ? p->filsG->codelen : 0) + (p->filsD ? p->filsD->codelen : 0) + 1;
    break;
  case AST_RETOUR:
    semantic(p->filsG);
    p->codelen = (p->filsG ? p->filsG->codelen : 0) + 5; //rien de special on calcul juste le codelen
    break;
  case AST_APPEL: {
    int idx = rechercher_id(p->id, ptr_global); //rechercher de la fonction dans ts_global
    if (idx == -1 || ptr_global->table[idx].type != FONCTION) { //si pas declare
      fprintf(stderr, "%s:%d: erreur semantique: fonction '%s' non declaree\n",srcname, p->ligne, p->id);
      exit(1);
    }
    int nb_args = 0;
    for (ast *a = p->filsD; a != NULL; a = a->filsD) {
      nb_args++; //on compte le nb d'arg en fonction du nombre de feuille du filsD
    }
    if (nb_args != ptr_global->table[idx].taille) { //on verifie si le nombre d'arg correspond
      fprintf(stderr, "%s:%d: erreur semantique: '%s' attend %d arg(s), %d recu(s)\n",srcname, p->ligne, p->id, ptr_global->table[idx].taille, nb_args); //.taille rempli dans check existence
      exit(1);
    }
    ptr_global->table[idx].nb_lectures++; //por reperer les fonctions inutilisé
    semantic(p->filsD);
    p->codelen = (p->filsD ? p->filsD->codelen : 0) + 11 + (nb_args > 0 ? 3 : 0);
    break;
  }
  case AST_APPEL_PROC:
    {
    int idx = rechercher_id(p->id, ptr_global); //rechercher de la fonction dans ts_global
    if (idx == -1 || ptr_global->table[idx].type != PROCEDURE) { //si pas declare
      fprintf(stderr, "%s:%d: erreur semantique: procedure '%s' non declaree\n",srcname, p->ligne, p->id);
      exit(1);
    }
    int nb_args = 0;
    for (ast *a = p->filsD; a != NULL; a = a->filsD) {
      nb_args++; //on compte le nb d'arg en fonction du nombre de feuille du filsD
    }
    if (nb_args != ptr_global->table[idx].taille) { //on verifie si le nombre d'arg correspond
      fprintf(stderr, "%s:%d: erreur semantique: '%s' attend %d arg(s), %d recu(s)\n",srcname, p->ligne, p->id, ptr_global->table[idx].taille, nb_args); //.taille rempli dans check existence
      exit(1);
    }
    ptr_global->table[idx].nb_lectures++; //por reperer les fonctions inutilisé
    semantic(p->filsD);
    p->codelen = (p->filsD ? p->filsD->codelen : 0) + 6 + (nb_args > 0 ? 3 : 0);
    break;
    }
  // un prototype externe ne genere pas de code ici son code ram deja compile viendra d un autre fichier objet au link
  case AST_EXTERN_FONCT:
  case AST_EXTERN_PROC:
    p->codelen = 0;
    break;
  case AST_PROC:
  case AST_FONCT:{
    noeud_table *ancienne = ts_courant; //permet de gerer les fonction imbrique
    ts_courant = ajouter_table(&liste, p->id, NULL);
    semantic(p->filsG);
    ts_courant->case_libre = 1; // car semantic(p->filsG) l'a incrementer donc on remet a 1 et que les parametre sont empilé avant FP
    semantic(p->filsD);
    int nb_locales = p->filsD ? compter_locales_sem(p->filsD->filsG) : 0;
    p->codelen = 20 + (nb_locales > 0 ? 3 : 0) + (p->filsD ? p->filsD->codelen : 0);
    ts_courant = ancienne;
    break;
  }//Tout l'intérieur d'un switch partage une seule portée par défaut sans { ... }
  case AST_PARAM:
    if(p->est_pointeur == 1){
      check_existence(p->id,POINTEUR,1,ts_courant,p->ligne); //ajout dans la table si pas encore presente
    }
    else{
      check_existence(p->id,ENTIER,1,ts_courant,p->ligne); //ajout dans la table si pas encore presente
    }
    semantic(p->filsG);
    break;
  case AST_COMP:
    semantic(p->filsG);
    semantic(p->filsD);
    p->codelen = p->filsG->codelen + p->filsD->codelen + 12;
    break;

  case AST_SI:
    semantic(p->filsG);
    semantic(p->filsD);

    ast* alors = p->filsD->filsG;
    ast* sinon = p->filsD->filsD;
    int len_alors = alors ? alors->codelen : 0;
    int len_sinon = sinon ? sinon->codelen : 0;

    if (p->filsG != NULL && p->filsG->type == AST_NB) { //gestion de si ou alotrs jamais utilsie car utilisation comme condition de booleen 0 et 1
      if (p->filsG->valeur == 0 && alors != NULL) { // si faux on a 0 on saute en evitant le alors 
        fprintf(stderr, "%s:%d: avertissement: code mort (branche alors jamais executee)\n",
                srcname, p->ligne);
      } else if (p->filsG->valeur != 0 && sinon != NULL) { //si vrai on saute pas au debut mais apres le alors
        fprintf(stderr, "%s:%d: avertissement: code mort (branche sinon jamais executee)\n",
                srcname, p->ligne);
      }
      if (opti > 0) {
        ast* corps = p->filsD;
        ast* vivant = (p->filsG->valeur == 0) ? sinon : alors;
        ast* mort   = (p->filsG->valeur == 0) ? alors : sinon;
        FreeAst(p->filsG);
        FreeAst(mort);
        free(corps); // libere seulement AST_SI_CORPS, pas la branche vivante
        p->type = AST_LI;
        strcpy(p->type_str, "LI");
        p->filsG = vivant;
        p->filsD = NULL;
        p->codelen = vivant ? vivant->codelen : 0;
        break;
      }
    }

    if (sinon == NULL) {
      p->codelen = p->filsG->codelen + len_alors + 7;
    } else {
      p->codelen = p->filsG->codelen + len_alors + len_sinon + 8;
    }
    break;

  case AST_SI_CORPS:
    semantic(p->filsG);
    semantic(p->filsD);
    break;

  case AST_DECLA_TAB:
    if (p->valeur <= 0) {
        fprintf(stderr, "%s:%d: erreur semantique: Impossible d'initialiser un tableau de taille <= 0\n",
            srcname, p->ligne);
        exit(1);
    }
    check_existence(p->id, TABLEAU, p->valeur, ts_courant, p->ligne);
    p->codelen = 0;
    break;

  case AST_AFFECT_TAB:
    {
    semantic(p->filsG);
    semantic(p->filsD);
    int est_global = resoudre_var(p->id, p->ligne, 1, TABLEAU);
    p->codelen = p->filsG->codelen + p->filsD->codelen + (est_global?11:12);
    break;
    }
  case AST_LECTURE_TAB:
    {
    semantic(p->filsG);
    int est_global = resoudre_var(p->id, p->ligne, 0, TABLEAU);
    p->codelen = p->filsG->codelen + (est_global?5:6);
    break;
    }
  case AST_ADDR: {
    int est_global = resoudre_var(p->id, p->ligne, 0, ENTIER); // refuse TABLEAU/FONCTION fait nb_lectures++
    p->codelen = est_global ? 5 : 6;
    break;
  }
  case AST_DEREF_LECT: {
    if (p->filsG->type == AST_ID) {
      resoudre_var(p->filsG->id, p->filsG->ligne, 0, POINTEUR);
    }
    semantic(p->filsG);
    p->codelen = p->filsG->codelen + 4;
    break;
  }
  case AST_DEREF_AFFECT: {
    resoudre_var(p->filsG->id, p->filsG->ligne, 0, POINTEUR);
    semantic(p->filsG);
    semantic(p->filsD);
    p->codelen = p->filsD->codelen + p->filsG->codelen + 10;
    break;
  }
  }

}


//regle simple : tout ce qui peut se trouver dans une boucle ou une fonction doit avoir un code len
//les conditions ternaire servent car si global le nb d'instruction est different de local
