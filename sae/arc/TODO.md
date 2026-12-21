
## 1. Erreurs bloquantes (compilation & exécution)

### `src/codegen.c`
- [ ] **`codelen` faux ou manquant** (casse `JUMP` dans `AST_LF_MAIN` et `JUMZ` dans `AST_TQ`) :
  - Les `codelen` calculés dans `src/semantic.c` ne correspondent plus au code émis (`AST_NB`, `AST_ID`, `AST_OP`, `AST_AFF`, `AST_TQ`).
  - `codelen` vaut toujours `0` pour `AST_LF`, `AST_FONCT`, `AST_CORPS`, `AST_BLOC`, `AST_RETOUR`, `AST_INIT`, `AST_DECLA`, `AST_APPEL`, `AST_ARG`.
  - Solution recommandée : générer des labels ou faire une passe de résolution des adresses dans `codegen.c`. Vérifier aussi si la machine cible numérote les lignes à partir de `0` ou `1`.
- [ ] **Appels avant définition** : `ts_global->table[idx].val` n'est rempli qu'au passage sur `AST_FONCT` (donc `addr_fonct == 0` si appelée avant d'être définie).

## 2. Autres bugs existants
*
## 3. Fonctionnalités & hygiène restantes

- [ ] Ajouter comparaisons (`==`, `!=`, `<`, `<=`, `>`, `>=`), moins unaire (`-x`), `SI / SINON / FSI`, commentaires dans le lexer, et appel de fonction en instruction autonome (selon le cahier des charges).
- [ ] Inclure `"semantic.h"` dans `src/semantic.c` et `"codegen.h"` dans `src/codegen.c`.
- [ ] Rendre la table des symboles plus grande ou dynamique (actuellement limitée à 15 entrées utiles car `16 - 1`).
- [ ] Nettoyer les fichiers parasites (`make` vide, `src/tabsymb.o`, `a.out`).
