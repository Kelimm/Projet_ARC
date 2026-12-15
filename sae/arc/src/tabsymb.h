#ifndef TABSYMB_H
#define TABSYMB_H

#include<stdio.h>
#include<stdlib.h>
#include <string.h>


struct identificateur {
char id [32];
int index ;
  int val ;
};
typedef struct identificateur table_symbole[16];
extern table_symbole tabsymb;
void check_existence(char* id,table_symbole tabsymb);
int rechercher_id(char *id,table_symbole tabsymb);


#endif
