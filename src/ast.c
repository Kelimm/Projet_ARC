#include "ast.h"

static void PrintNB(ast *p, char * indent);
static void PrintOP(ast *p, char * indent);
static void PrintID(ast *p, char * indent);
static void PrintAffect(ast *p, char * indent);

ast *InitNoeud(){
  ast * p;
  if (( p = malloc(sizeof(ast))) == NULL) {
    ErrorAst("echec allocation mémoire");
  } else {
    p->type = 0;
    p->type_str[0] = '\0';
    p->valeur = 0;
  }
  return p;
}

// --------------------------------------------
// Feuilles
ast *CreerFeuilleNB(int nb){
  ast * p = InitNoeud();

  p->type = AST_NB;
  strcpy(p->type_str,"NB");
  p->valeur = nb;
  return p;
}

ast *CreerFeuilleID(char* id) {
  ast * p = InitNoeud();
  p->type = AST_ID;
  strcpy(p->type_str, "ID");
  strcpy(p->id, id);
  return p;
}
// --------------------------------------------

// Noeuds
ast *CreerNoeudOP(int op, ast *p1, ast *p2){
  ast *p = InitNoeud();
  p->type=AST_OP;
  strcpy(p->type_str, "OP");
  p->op = op;
  p->fg = p1;
  p->fd = p2;
  return p;
}

ast *CreerNoeudAffect(char *id, ast *p1) {
  ast *p = InitNoeud();
  p->type=AST_AFFECT;
  strcpy(p->type_str, "ID");
  strcpy(p->id, id);
  p->fg = p1;
  return p;
}

ast *CreerNoeudLI(ast *p1, ast *p2) {
  ast *p = InitNoeud();
  p->type = AST_LI;
  strcpy(p->type_str, "LI");
  p->fg = p1;
  p->fd = p2;
  return p;
}

ast *CreerNoeudDECLA(ast *p1, ast *p2) {
  ast *p = InitNoeud();
  p->type = AST_DECLA;
  strcpy(p->type_str, "DECLA");
  p->fg = p1;
  p->fd = p2;
  return p;
}

ast *CreerNoeudINIT(char *id, ast *p2) {
  ast *p = InitNoeud();
  p->type = AST_INIT;
  strcpy(p->type_str, "INIT");
  strcpy(p->id, id);
  p->fd = p2;
  return p;
}
// --------------------------------------------

void FreeAst(ast * p){
  if (p == NULL) return;
  FreeAst(p->fg);
  FreeAst(p->fd);
  free(p);
}

// --------------------------------------------
// Partie Print
int indentation = -1;

void PrintAst(ast * p){
  if (p == NULL) return;
  indentation++;
  char indent[32];
  int i;
  for (i = 0; i<indentation; i++) {
    indent[i] = '\t';
  }
  indent[i] = '\0';
  switch(p->type){

  case AST_OP:
    PrintOP(p, indent);
    PrintAst(p->fg);
    PrintAst(p->fd);
    break;

  case AST_NB:
    PrintNB(p,indent);
    break;

  case AST_ID:
    PrintID(p, indent);
    break;

  case AST_AFFECT:
    PrintAffect(p, indent);
    break;

  case AST_LI:
    PrintAst(p->fg);
    PrintAst(p->fd);
    break;

  case AST_DECLA:
    PrintAst(p->fg);
    PrintAst(p->fd);
    break;

  case AST_INIT :
    PrintID(p, indent);
    PrintAst(p->fd);
    break;

  default:
    fprintf(stderr,"[Erreur] type <%d>: %s non reconnu\n",p->type,p->type_str);
    break;
  }
  indentation--;
}

static void PrintOP(ast *p, char* indent){
  printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "OP:  " TXT_NULL BKG_GREEN "%20c" TXT_NULL "\n", indent,  p->op);
  printf("%s" BKG_GRAY TXT_BOLD           "Adresse:" TXT_NULL BKG_GRAY  "%20p" TXT_NULL "\n" ,indent, p);
  printf("%s" BKG_GRAY TXT_BOLD           "fg:" TXT_NULL BKG_GRAY  "%20p" TXT_NULL "\n" ,indent, p->fg);
  printf("%s" BKG_GRAY TXT_BOLD            "fd: " TXT_NULL BKG_GRAY  "%20p" TXT_NULL "\n" ,indent, p->fd);

}

static void PrintNB(ast *p, char *indent){
  printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "Noeud:  " TXT_NULL BKG_GREEN "%20s" TXT_NULL "\n", indent,  p->type_str);  printf("%s" BKG_GRAY TXT_BOLD           "Adresse:" TXT_NULL BKG_GRAY  "%20p" TXT_NULL "\n" ,indent, p);
  printf("%s" BKG_GRAY TXT_BOLD            "Valeur: " TXT_NULL BKG_GRAY  "%20d" TXT_NULL "\n" ,indent, p->valeur);
}

static void PrintID(ast *p, char *indent){
  printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "Noeud:  " TXT_NULL BKG_GREEN "%20s" TXT_NULL "\n", indent,  p->type_str);  printf("%s" BKG_GRAY TXT_BOLD           "Adresse:" TXT_NULL BKG_GRAY  "%20p" TXT_NULL "\n" ,indent, p);
  printf("%s" BKG_GRAY TXT_BOLD            "Valeur: " TXT_NULL BKG_GRAY  "%20s" TXT_NULL "\n" ,indent, p->id);
}

static void PrintAffect(ast *p, char *indent) {
  printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "Noeud:  " TXT_NULL BKG_GREEN "%20s" TXT_NULL "\n", indent,  p->type_str);  printf("%s" BKG_GRAY TXT_BOLD           "Adresse:" TXT_NULL BKG_GRAY  "%20p" TXT_NULL "\n" ,indent, p);
  printf("%s" BKG_GRAY TXT_BOLD            "Valeur: " TXT_NULL BKG_GRAY  "%20s" TXT_NULL "\n" ,indent, p->id);

  printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "Noeud:  " TXT_NULL BKG_GREEN "%20s" TXT_NULL "\n", indent,  p->fg->type_str);  printf("%s" BKG_GRAY TXT_BOLD           "Adresse:" TXT_NULL BKG_GRAY  "%20p" TXT_NULL "\n" ,indent, p->fg);
  printf("%s" BKG_GRAY TXT_BOLD            "Valeur: " TXT_NULL BKG_GRAY  "%20d" TXT_NULL "\n" ,indent, p->fg->valeur);
}

// --------------------------------------------

void ErrorAst(const char * errmsg){
  fprintf(stderr,"[AST error] %s\n",errmsg);
  exit(1);
}

