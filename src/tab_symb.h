#ifndef TABSYMB_H
#define TABSYMB_H

#include <stdio.h>
#include <stdlib.h>

typedef struct tab_symb {
  char id[32];
  int idx;
} tab_symb[16];


void add_tab(char *id, tab_symb tab);

#endif
