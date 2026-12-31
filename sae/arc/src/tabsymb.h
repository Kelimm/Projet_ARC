#ifndef TABSYMB_H
#define TABSYMB_H

#include<stdio.h>
#include<stdlib.h>
#include <string.h>

typedef enum {
    FONCTION,
    ENTIER,
    TABLEAU,
    POINTEUR,
    PROCEDURE,
} TypeSymbole;

typedef struct identificateur {
    char id[32];
    TypeSymbole type;
    int index;
    int val; // pour les fonc point de depart 
    int taille; // nb parame pour les fonctions
    int nb_lectures;
    int nb_ecritures;
    int ligne;
    int offset; // pointe sur la premiere case de la variable
    int est_externe; // 1 si prototype declare avec extern donc defini dans un autre fichier et relie par son nom au link
} identificateur;
#define TAILLE_TABLE 64

typedef identificateur table_symbole[TAILLE_TABLE];

typedef struct noeud_table {
    char nom[32];//GLOBAL MAIN ou nom de fonction
    int limite_table;
    identificateur  *table;        
    struct noeud_table *suivant;  
    int case_libre; // curseur de la prochaine case libre

} noeud_table;

extern noeud_table *liste;
void check_existence(char* id, TypeSymbole type, int taille, noeud_table *n, int ligne);
int rechercher_id(char *id,noeud_table *n);
noeud_table *chercher_table(noeud_table *liste, const char *nom);
noeud_table *ajouter_table(noeud_table **liste, const char *nom, identificateur *tab_statique);
void afficher_tables(noeud_table *liste);
void verifier_variables_inutilisees(noeud_table *liste);
void liberer_tables(noeud_table *liste);


#endif
