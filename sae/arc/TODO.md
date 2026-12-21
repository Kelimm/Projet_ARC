# TODO — État du projet et bugs à corriger

> Note : les fonctions **sont déjà** stockées dans la table des symboles `GLOBAL` via `enregistrer_signatures()` (`src/semantic.c`, appelée sur `AST_LF_MAIN`). Il reste à remplir leur adresse (`val`) et à intégrer `codegen.c`.

## 1. Erreurs bloquantes (compilation & exécution)

### `src/codegen.c`
- [ ] **Typo bloquante (lignes 186–187)** : `dx_f` est déclaré mais `idx_f` est utilisé (`init_ligne` ligne 185 inutilisée). Vérifier aussi que `rechercher_id` ne renvoie pas `-1`.
- [ ] **Bug d'indexation 1-based dans `offset_var()` (lignes 28–51)** — `limite_table` démarre à `1` dans `src/tabsymb.c` :
  - Paramètres : `if (idx <= nb_params_courant)` au lieu de `idx < nb_params_courant` (sinon le dernier paramètre est traité comme une locale).
  - Offset paramètre : `-2 - (nb_params_courant - idx)` au lieu de `-2 - (nb_params_courant - 1 - idx)`.
  - Offset locale / `main` : `idx - nb_params_courant` au lieu de `idx - nb_params_courant + 1`.
  - Offset globale : `4 + idx` au lieu de `5 + idx` (sinon la dernière globale écrase la première case de la pile).
- [ ] **`codelen` faux ou manquant** (casse `JUMP` dans `AST_LF_MAIN` et `JUMZ` dans `AST_TQ`) :
  - Les `codelen` calculés dans `src/semantic.c` ne correspondent plus au code émis (`AST_NB`, `AST_ID`, `AST_OP`, `AST_AFF`, `AST_TQ`).
  - `codelen` vaut toujours `0` pour `AST_LF`, `AST_FONCT`, `AST_CORPS`, `AST_BLOC`, `AST_RETOUR`, `AST_INIT`, `AST_DECLA`, `AST_APPEL`, `AST_ARG`.
  - Solution recommandée : générer des labels ou faire une passe de résolution des adresses dans `codegen.c`. Vérifier aussi si la machine cible numérote les lignes à partir de `0` ou `1`.
- [ ] **Opérateur `%` non géré** dans `AST_OP` (lignes 67–74).
- [ ] **Appels avant définition** : `ts_global->table[idx].val` n'est rempli qu'au passage sur `AST_FONCT` (donc `addr_fonct == 0` si appelée avant d'être définie).
- [ ] **Sortie sur `exefile`** : remplacer `printf(...)` par `fprintf(exefile, ...)`.

### `makefile` & `src/parser.y`
- [ ] `makefile` ligne 10 : retirer `$(SRCDIR)/codegen.c` du `filter-out` pour le compiler et le lier.
- [ ] `makefile` ligne 24 : `$(INCDIR)/parser.h` utilise `INCDIR` non défini (utiliser `$(SRCDIR)/parser.h`).
- [ ] `makefile` ligne 37 : `clean` utilise `$(EXEC)` non défini (utiliser `$(TARGET)`) et supprime `$(SRCDIR)/lexer.[ch]` au lieu de `$(SRCDIR)/parser.h`.
- [ ] `src/parser.y` (lignes 153–160) : appeler `codegen(arbre)`, vérifier que `fopen(exename, "w")` ne renvoie pas `NULL`, et appeler `fclose(exefile)`.

## 2. Autres bugs existants

- [ ] `src/ast.c` (`PrintAst`) :
  - `AST_PARAM` (ligne 260) parcourt `filsD` alors que `CreerNoeudParam` stocke `suiv` dans `filsG` (ligne 179).
  - `AST_APPEL` (ligne 264) parcourt `filsG` alors que `CreerNoeudAppel` stocke `args` dans `filsD` (ligne 196).
- [ ] `src/tabsymb.c` :
  - `check_existence` (lignes 11–18) affiche un `printf` sur double déclaration sans `stderr` ni `exit(1)` (et sans distinguer conflit fonction/variable globale).
  - `liberer_tables` (ligne 103) teste les noms `"GLOBAL"` / `"MAIN"` au lieu d'un flag `est_statique` dans `noeud_table`.
- [ ] `src/lexer.lex` :
  - Ligne 6 : `extern void yyerror(char *);` → ajouter `const`.
  - Ligne 49 : `[+*%/=();,()-]` contient `()` en double.
  - Aucune borne sur la longueur de `{IDENT}` (risque de débordement sur `id[32]`).
- [ ] `test/codegen/codegen_test.c` : segfault (`semantic` appelé sans table créée, `'+'` avec un nœud `AST_INIT`, `semantic(p8)` au lieu de `semantic(p6)`, `codegen(p6)` sans `ts_global`).
- [ ] `test/ast/makefile` et `test/codegen/makefile` : `$(MAKE) -c` invalide (doit être `-C`, et déjà dans le bon dossier) ; `make test` à la racine ne lance pas les binaires.

## 3. Fonctionnalités & hygiène restantes

- [ ] Autoriser les listes vides dans `parser.y` si nécessaire (`ListeDeclaG`, `ListeFonction`, `Liste_Declaration`, `Liste_Instruction`).
- [ ] Ajouter comparaisons (`==`, `!=`, `<`, `<=`, `>`, `>=`), moins unaire (`-x`), `SI / SINON / FSI`, commentaires dans le lexer, et appel de fonction en instruction autonome (selon le cahier des charges).
- [ ] Inclure `"semantic.h"` dans `src/semantic.c` et `"codegen.h"` dans `src/codegen.c`.
- [ ] Rendre la table des symboles plus grande ou dynamique (actuellement limitée à 15 entrées utiles car `16 - 1`).
- [ ] Nettoyer les fichiers parasites (`make` vide, `src/tabsymb.o`, `a.out`).
