#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include"tabsymb.h"
int limite_table = 1;

void check_existence(char* id,table_symbole tabsymb){
  int i = 0;
  int check = 0;
  for(i=1;i<limite_table;i++){
    if(strcmp(id,tabsymb[i].id)== 0)
      {
	check = 1;
	printf("variable deja declare dans la table %4s\n", tabsymb[i].id);
      }
    }
  if(check == 0)
    {
      if(limite_table >= 16){                                                      
        fprintf(stderr, "erreur semantique: table des symboles pleine\n");           
        exit(1);                                                                     
      }    
      strcpy(tabsymb[limite_table].id,id);
      tabsymb[limite_table].index = limite_table;
      ++limite_table ;
      printf("ajouté dans la table en index %d : %3s\n",tabsymb[limite_table-1].index,tabsymb[limite_table-1].id);
    }
  }
  
  
int rechercher_id(char *id, table_symbole tabsymb) {                                                     
    for (int i = 1; i < limite_table; i++) {                                     
      if (strcmp(id, tabsymb[i].id) == 0) {                                      
        return tabsymb[i].index;
      }
    }
    return -1;
  }
  
