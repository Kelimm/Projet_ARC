#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "linker.h"

//ATTENTION LA METHODE A ETAIT GUIDE PAR INTERNET CAR NOUS N AVIONS AUCUNE IDEE DE COMMENT PROCEDER, NOUS AVONS DONC IMPLANTÉ CELA GRACE AUX CONSEILS SUR INTERNET ET DES REPONSES DE LLM A NOS QUESTIONS EN REVANCHE LE CODE EST ECRIT PAR NOUS ET NOUS MAITRISONS LA METHODE UTILISÉ

#define MAX_SYM 64
#define MAX_LIGNE 256

// represente une fonction ou procedure declaree dans un fichier objet (exporte) chaque fonction a une struct
typedef struct symbole_objet {
  char nom[32];
  int decalage; // ligne de depart de la fonction dans la section code de son module
  int adresse_finale; // vraie ligne dans le ram final = base_code + decalage
} symbole_objet;

// represente un fichier objet (.o) charge en memoire avec une partie etant les infos du .O
typedef struct module_objet {
  int a_main; // 1 si ce fichier contient le main
  int decalage_main; // position du main dans la section code de ce module
  int nb_globales; // nombre de cases ram utilisees par les globales de ce module
  int taille_init; // nombre de lignes dans la section init separe de code pour faciliter le calcul des adresses
  int taille_code; // nombre de lignes dans la section code
  int base_globale; // ajoute a chaque GLOB: de ce fichier pour eviter les collisions entre fichiers ou doit demarrer la prochaine global
  int base_init; // ajoute a chaque REL: ou #RET: dans la section init de ce fichier
  int base_code; // ajoute a chaque REL: ou #RET: dans la section code de ce fichier
  symbole_objet exports[MAX_SYM]; // liste des fonctions exporte de ce fichier ex carre (dans mon test)
  int nb_exports; // nombre de cases remplies dans exports pour savoir ou arreter les boucles, c'est a dire le nombre de fonction exporté
  char (*lignes_init)[MAX_LIGNE]; // tableau de lignes de taille fixe (256 octets) pour la section init
  char (*lignes_code)[MAX_LIGNE]; // tableau de lignes de taille fixe (256 octets) pour la section code (taille connue via TAILLE_CODE)
} module_objet;

// convertit un fichier texte .o en struct module_objet en memoire afin de traiter les informations
// lit ligne par ligne et range chaque ligne selon la zone courante (en-tete puis init puis code)
static void lire_module(char *chemin, module_objet *mod) {
  FILE *f = fopen(chemin, "r");
  if (!f) {
    fprintf(stderr, "erreur link: fichier '%s' introuvable\n", chemin);
    exit(1);
  }
  // -1 signifie pas de main car 0 est un decalage valide (main peut commencer a la ligne 0 de code)
  mod->decalage_main = -1;

  // tampon qui recoit une ligne du fichier .o a chaque tour de fgets
  char buf[MAX_LIGNE];
  // section : 0 = en-tete, 1 = lignes init, 2 = lignes code
  int section = 0;
  // curseurs pour remplir lignes_init et lignes_code case par case
  int i_init = 0;
  int i_code = 0;

  while (fgets(buf, sizeof(buf), f)) {
    // enleve le retour a la ligne (\r ou \n) pour que strcmp("INIT") et strcmp("CODE") fonctionnent
    buf[strcspn(buf, "\r\n")] = '\0';
    if (!buf[0]) continue;

    // quand on lit INIT ou CODE on change de section et on alloue exactement le bon nombre de lignes de 256 octets
    if (strcmp(buf, "INIT") == 0) {
      if (mod->taille_init > 0) mod->lignes_init = calloc((size_t)mod->taille_init, sizeof(*mod->lignes_init));
      section = 1; // premiere initiallisation en gros du tableau
    } else if (strcmp(buf, "CODE") == 0) {
      if (mod->taille_code > 0) mod->lignes_code = calloc((size_t)mod->taille_code, sizeof(*mod->lignes_code));
      section = 2; // premiere init tab de ligne de code
    } else if (section == 0) { // si on est dans l'entete
      // lecture des infos de l en-tete
      if (sscanf(buf, "A_MAIN %d", &mod->a_main) == 1) continue;
      if (sscanf(buf, "DECALAGE_MAIN %d", &mod->decalage_main) == 1) continue;
      if (sscanf(buf, "GLOBALES %d", &mod->nb_globales) == 1) continue;
      if (sscanf(buf, "TAILLE_INIT %d", &mod->taille_init) == 1) continue;
      if (sscanf(buf, "TAILLE_CODE %d", &mod->taille_code) == 1) continue;
      if (strncmp(buf, "EXPORTE ", 8) == 0) {
        // format : EXPORTE nom genre nb_params decalage
        // s pointe sur la prochaine case libre de exports et nb_exports est incremente juste apres
        symbole_objet *s = &mod->exports[mod->nb_exports++];
        // variables temporaires pour absorber genre et nb_params
        char genre[16];
        int nb_params;
        // buf + 8 saute les 8 caracteres de "EXPORTE " (7 lettres + espace) car buf est le debut de ligne
        // %31s et %15s limitent la taille pour ne pas depasser nom[32] et genre[16]
        sscanf(buf + 8, "%31s %15s %d %d", s->nom, genre, &nb_params, &s->decalage);
      }
    } else if (section == 1) {
      // copie la ligne dans la case fixe pour qu elle ne soit pas ecrasee au prochain fgets
      strcpy(mod->lignes_init[i_init], buf);
      i_init++;
    } else {
      // copie la ligne de code dans la case suivante
      strcpy(mod->lignes_code[i_code], buf);
      i_code++;
    }
  }
  fclose(f);
}

// cherche l adresse finale d une fonction exportee par son nom dans tous les modules
static int trouver_adresse(module_objet *mods, int nb_mods, char *nom) {
  for (int i = 0; i < nb_mods; i++) {
    for (int j = 0; j < mods[i].nb_exports; j++) {
      if (strcmp(mods[i].exports[j].nom, nom) == 0) { // on cherche le JUMP avec le nom de la fonction qu'on remplacera par la bonne valeur au jump
        return mods[i].exports[j].adresse_finale;
      }
    }
  }
  return -1;
}

// ecrit une instruction dans le ram final en remplacant les marqueurs par les vraies adresses
// codegen remet numligne a 0 au debut de init ET au debut de code sans compter init dans code
// base_section vaut base_init (pour init) ou base_code (pour code) donc base_section + decalage retombe exactement sur la bonne ligne dans out.ram
// cela evite de dupliquer cette fonction une fois pour init et une fois pour code
// shema init a.o initb.o code main.o = base_section (point de depart)
// decalage = position en partant de 0 dans math.o
static void ecrire_instruction(FILE *out, char *ligne, int base_section,
                               int base_globale, module_objet *mods, int nb_mods) {
  char op[32];
  char arg[64];

  // decoupe la ligne en 2 morceaux : op (ex LOAD ou JUMZ) et arg (ex #RET:43 ou REL:86)
  // les instructions sans argument comme STOP donnent 1 et sont recopiees tout en bas
  if (sscanf(ligne, "%31s %63s", op, arg) == 2) { // sscanf trouvé sur internet, cela decoupe en deux mot ligne
    // adresse de retour : atoi(arg + 5) saute "#RET:" pour recuperer le nombre puis on ajoute base_section
    if (strncmp(arg, "#RET:", 5) == 0) {
      fprintf(out, "%s #%d\n", op, base_section + atoi(arg + 5));
      return;
    }
    // adresse immediate d une globale (tableau ou pointeur) : 4 registres + base_globale + offset
    if (strncmp(arg, "#GLOB:", 6) == 0) {
      fprintf(out, "%s #%d\n", op, 4 + base_globale + atoi(arg + 6));
      return;
    }
    // acces direct a une variable globale : meme calcul sans le #
    if (strncmp(arg, "GLOB:", 5) == 0) {
      fprintf(out, "%s %d\n", op, 4 + base_globale + atoi(arg + 5));
      return;
    }
    // saut interne dans le module : atoi(arg + 4) saute "REL:" puis on ajoute base_section
    if (strncmp(arg, "REL:", 4) == 0) {
      fprintf(out, "%s %d\n", op, base_section + atoi(arg + 4));
      return;
    }
    // appel de fonction ou procedure : isalpha verifie que arg commence par une lettre (et pas JUMP @4)
    if (strcmp(op, "JUMP") == 0 && isalpha((unsigned char)arg[0])) { // si on a une lettre apres jump on saute vers une externe
      int addr = trouver_adresse(mods, nb_mods, arg);
      fprintf(out, "JUMP %d\n", addr);
      return;
    }
  }

  // instruction normale (LOAD #42, ADD #1, JUMP @4, etc) : recopiee telle quelle
  fprintf(out, "%s\n", ligne);
}

// assemble tous les fichiers objets en un seul fichier ram executable
int lier_objets(char **fichiers, int nb_fichiers, char *sortie) {
  module_objet *mods = calloc((size_t)nb_fichiers, sizeof(module_objet));

  // lire tous les .o et calculer ou vont leurs globales et leurs init
  // memoire : cases 1..4 = registres, ensuite toutes les globales cumulees, puis la pile a partir de 4 + total_globales
  // exemple : main.o a 2 globales (base_globale=0 -> cases 5 et 6) puis math.o a 1 globale (base_globale=2 -> case 7) sans collision
  // les lignes 0..3 du ram final servent a initialiser sp et fp donc init commence a 4
  int total_globales = 0;
  int total_init = 0;
  for (int i = 0; i < nb_fichiers; i++) {
    module_objet *mod = &mods[i];
    lire_module(fichiers[i], mod);
    mod->base_globale = total_globales;
    total_globales += mod->nb_globales;
    mod->base_init = 4 + total_init;
    total_init += mod->taille_init;
  }

  // calculer ou commence le code de chaque module et l adresse finale de chaque fonction exportee
  // apres les 4 lignes sp/fp et tous les init on ajoute 1 ligne pour le jump vers main
  int cur_code = 4 + total_init + 1; // jump vers main donc +1 cur code sera notre base code c'est a dire le point de depart de chaque fichier en adresse RAM
  int addr_main = 0;
  for (int i = 0; i < nb_fichiers; i++) {
    module_objet *mod = &mods[i];
    mod->base_code = cur_code;
    for (int j = 0; j < mod->nb_exports; j++) {
      symbole_objet *fonction = &mod->exports[j];
      fonction->adresse_finale = cur_code + fonction->decalage; // decalage present dans le format exporte
    } // adresse final est l'adresse de la premiere instruction de la fonction dans le code final
    if (mod->a_main) {
      addr_main = cur_code + mod->decalage_main; // Stock ou est main
    }
    cur_code += mod->taille_code; // mis a jour du current
  }

  // ecrire le fichier ram final dans l ordre sp/fp -> init -> jump main -> code
  FILE *out = fopen(sortie, "w");
  if (!out) {
    fprintf(stderr, "erreur link: impossible de creer '%s'\n", sortie);
    free(mods);
    return 1;
  }

  // sp et fp demarrent juste apres les 4 registres et toutes les globales cumulees
  int base_pile = 4 + total_globales; // def de la base pile
  fprintf(out, "LOAD #%d\nSTORE 1\n", base_pile); // store le sommet pile dans 1
  fprintf(out, "LOAD 1\nSTORE 3\n"); // et dans FP

  // ecrit toutes les sections init avec leurs adresses valide calculé par la methode ecrire_instruction SEULEMENT POUR INIT
  for (int i = 0; i < nb_fichiers; i++) {
    module_objet *mod = &mods[i];
    for (int j = 0; j < mod->taille_init; j++) {
      char *ligne_init = mod->lignes_init[j];
      ecrire_instruction(out, ligne_init, mod->base_init, mod->base_globale, mods, nb_fichiers);
    }
  }

  // saute au debut du main apres toutes les initialisations globales
  fprintf(out, "JUMP %d\n", addr_main);

  // ecrit toutes les sections code avec leurs adresses resolues
  for (int i = 0; i < nb_fichiers; i++) {
    module_objet *mod = &mods[i];
    for (int j = 0; j < mod->taille_code; j++) {
      char *ligne_code = mod->lignes_code[j];
      ecrire_instruction(out, ligne_code, mod->base_code, mod->base_globale, mods, nb_fichiers);
    }
  }

  // liberation de la memoire (un seul free par section, plus de boucle)
  fclose(out);
  for (int i = 0; i < nb_fichiers; i++) {
    module_objet *mod = &mods[i];
    free(mod->lignes_init);
    free(mod->lignes_code);
  }
  free(mods);
  return 0;
}//note a moi meme : l'integralité du .o est ecrit en code ram on utilisera pas seulement les fonctions appelé en extern
