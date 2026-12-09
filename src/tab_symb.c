#include <stdio.h>
#include <stdlib.h>
#include "tab_symb.h"
#include <string.h>

int lim_tab = 0;

void add_tab(char *id, tab_symb tab) {
  int i = 0;
  while (i < lim_tab && (strcmp(tab[i].id, id)) != 0 && i<16) {
    i++;
  }
  if (i >= 15) {
    printf("Erreur table de symbole pleine\n");
  } else if ((strcmp(tab[i].id,id)) == 0) {
    printf("Erreur variable déjà déclaré\n");
  } else {
    strcpy(tab[i].id, id);
    printf("Ajout de %s à l'index %d\n", id, i);
    lim_tab++;
  }
}
