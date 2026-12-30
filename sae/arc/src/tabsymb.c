#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include"tabsymb.h"

noeud_table *liste = NULL;
extern char srcname[64];//var de parser
extern int mode_objet;

void check_existence(char* id,TypeSymbole type, int taille,noeud_table *n,int ligne){
  for(int i=1;i<n->limite_table;i++){
    if(strcmp(id,n->table[i].id)== 0){
      fprintf(stderr, "%s:%d: erreur semantique: '%s' deja declare dans la table %s\n",srcname, ligne, id, n->nom);
      exit(1);
    }
  }
  if(n->limite_table >= TAILLE_TABLE){
    fprintf(stderr, "%s:%d: erreur semantique: table des symboles pleine\n",srcname, ligne);
    exit(1);
  }
  strcpy(n->table[n->limite_table].id,id);
  n->table[n->limite_table].type = type;
  n->table[n->limite_table].taille = taille;
  n->table[n->limite_table].index = n->limite_table;
  n->table[n->limite_table].nb_lectures = 0;
  n->table[n->limite_table].nb_ecritures = 0;
  n->table[n->limite_table].ligne = ligne; //mise a jour dans check existence
  n->table[n->limite_table].est_externe = 0; // mis a 1 dans enregistrer_signatures pour les prototypes extern
  if (type != FONCTION && type != PROCEDURE) {
    n->table[n->limite_table].offset = n->case_libre; //on stock dans case libre la pose de la case libre dans ts et elel nous servira de offset en partant de FP dans codegen
    n->case_libre += taille;
  } else { // seul les variables prennent un offset
    n->table[n->limite_table].offset = 0;
  }
  ++n->limite_table ;
  printf("ajouté dans la table en index %d : %3s\n",n->table[n->limite_table-1].index,n->table[n->limite_table-1].id);
}

int rechercher_id(char *id, noeud_table *n) {
    for (int i = 1; i < n->limite_table; i++) {
      if (strcmp(id, n->table[i].id) == 0) {
        return n->table[i].index;
      }
    }
    return -1;
  }

noeud_table *chercher_table(noeud_table *liste, const char *nom){
  noeud_table *ptr = liste;
  while(ptr != NULL){
    if(strcmp(ptr->nom,nom) == 0) {return ptr;}
    ptr = ptr->suivant;
  }
  return NULL;
}

noeud_table *ajouter_table(noeud_table **liste, const char *nom, identificateur *tab_statique){ //** passage par adresse du C
  if (chercher_table(*liste, nom) != NULL) {
    fprintf(stderr, "erreur semantique: table %s deja existante\n", nom);
    exit(1);
  }
  noeud_table *nouveau = malloc(sizeof(noeud_table));
  if (nouveau == NULL) {
    perror("malloc");
    exit(1);
  }
  strcpy(nouveau->nom,nom);
  if (tab_statique != NULL) {
    nouveau->table = tab_statique;
  }
  else {
    nouveau->table = calloc(TAILLE_TABLE, sizeof(identificateur)); //si c'est une table de fonction afin de creer le nombre de table de symbole correspondant au nombre de fonction
    if (nouveau->table == NULL) {
      perror("calloc");
      exit(1);
    }
  }
  nouveau->limite_table = 1;
  nouveau->case_libre = 1;
  noeud_table *ptr = *liste;
  nouveau->suivant = NULL;
  if(*liste == NULL){
    *liste = nouveau;
    return nouveau;

  }
  while(ptr->suivant!=NULL){
    ptr = ptr->suivant;
  }
  ptr->suivant = nouveau;
  return nouveau;
}

void afficher_tables(noeud_table *liste) {
  for (noeud_table *t = liste; t != NULL; t = t->suivant) {
    printf("=== Table %s ===\n", t->nom);
    for (int i = 1; i < t->limite_table; i++) {
      switch (t->table[i].type){
        case ENTIER:
          printf("  [%d] id=%s type=%s taille=%d\n offset=%d\n",
                  t->table[i].index,
                  t->table[i].id,
                  "ENTIER",
                  t->table[i].taille,
                  t->table[i].offset);
          break;
        case FONCTION:
          printf("  [%d] id=%s type=%s taille=%d\n",
                  t->table[i].index,
                  t->table[i].id,
                  "FONCTION",
                  t->table[i].taille);
          break;
        case PROCEDURE:
          printf("  [%d] id=%s type=%s taille=%d\n",
                  t->table[i].index,
                  t->table[i].id,
                  "PROCEDURE",
                  t->table[i].taille);
          break;
        case TABLEAU:
          printf("  [%d] id=%s type=%s taille=%d\n offset=%d\n",
                  t->table[i].index,
                  t->table[i].id,
                  "TABLEAU",
                  t->table[i].taille,
                  t->table[i].offset);
          break;
        case POINTEUR:
	  printf("  [%d] id=%s type=%s taille=%d\n offset=%d\n",
                  t->table[i].index,
                  t->table[i].id,
                  "POINTEUR",
                  t->table[i].taille,
                  t->table[i].offset);
          break;
      }
    }
  }
}

void verifier_variables_inutilisees(noeud_table *liste) { //appelé dans parser 
  for (noeud_table *t = liste; t != NULL; t = t->suivant) {
    for (int i = 1; i < t->limite_table; i++) {
      identificateur *sym = &t->table[i];
      if (sym->type == FONCTION){ //code mort de fonctions c'est a dire celle jamais appelé mais initialisé
        // en mode objet une fonction exportee est appelee depuis un autre fichier
        if (sym->nb_lectures == 0 && !mode_objet && !sym->est_externe) {
          fprintf(stderr, "%s:%d: avertissement: fonction '%s' jamais appelee\n",srcname, sym->ligne, sym->id);
        }
        continue;
      }
      else if (sym->type == PROCEDURE) {
        if (sym->nb_lectures == 0 && !mode_objet && !sym->est_externe) {
          fprintf(stderr, "%s:%d: avertissement: procedure '%s' jamais appelee\n",srcname, sym->ligne, sym->id);
        }
        continue;
      }
      if (sym->nb_lectures == 0 && sym->nb_ecritures > 0) { //differencie si jamais utilise ou jamais initialisé
        fprintf(stderr, "%s:%d: avertissement: variable '%s' (table %s) ecrite mais jamais lue\n",
                srcname, sym->ligne, sym->id, t->nom);
      } else if (sym->nb_lectures == 0) {
        fprintf(stderr, "%s:%d: avertissement: variable '%s' (table %s) jamais utilisee\n",
                srcname, sym->ligne, sym->id, t->nom);
      }
    }
  }
}
void liberer_tables(noeud_table *liste) {
  while (liste != NULL) {
    noeud_table *suiv = liste->suivant;
    if (strcmp(liste->nom, "GLOBAL") != 0 && strcmp(liste->nom, "MAIN") != 0) {
      free(liste->table);
    }
    free(liste);
    liste = suiv;
  }
}
