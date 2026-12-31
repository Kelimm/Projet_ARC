#ifndef LINKER_H
#define LINKER_H

// assemble plusieurs fichiers objets (.o) en un seul fichier ram executable
int lier_objets(char **fichiers, int nb_fichiers, char *sortie);
#endif
