#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include"tabsymb.h"

noeud_table *liste = NULL;

void check_existence(char* id,TypeSymbole type, int taille,noeud_table *n){
  int i = 0;
  int check = 0;
  for(i=1;i<n->limite_table;i++){
    if(strcmp(id,n->table[i].id)== 0)
      {
	check = 1;
	printf("variable deja declare dans la table %4s\n", n->table[i].id);
	break;
      }
    }
  if(check == 0)
    {
      if(n->limite_table >= 16){                                                      
        fprintf(stderr, "erreur semantique: table des symboles pleine\n");           
        exit(1);                                                                     
      }    
      strcpy(n->table[n->limite_table].id,id);
      n->table[n->limite_table].type = type;
      n->table[n->limite_table].taille = taille;
      n->table[n->limite_table].index = n->limite_table;
      ++n->limite_table ;
      printf("ajouté dans la table en index %d : %3s\n",n->table[n->limite_table-1].index,n->table[n->limite_table-1].id);
    }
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
    nouveau->table = calloc(16, sizeof(identificateur)); //si c'est une table de fonction afin de creer le nombre de table de symbole correspondant au nombre de fonction
    if (nouveau->table == NULL) {
      perror("calloc");
      exit(1);
    }
  }
  nouveau->limite_table = 1;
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
      printf("  [%d] id=%s type=%s taille=%d\n",
             t->table[i].index,
             t->table[i].id,
             t->table[i].type == FONCTION ? "FONCTION" : "ENTIER",
             t->table[i].taille);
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
