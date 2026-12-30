#include "ast.h"

extern int yylineno;

static void PrintNB(ast *p, char * indent);
static void PrintOP(ast *p, char* indent);
static void PrintID(ast *p, char *indent);
static void PrintAFF(ast *p, char *indent);
static void PrintListeI(ast *p, char* indent);
static void PrintComp(ast* p, char* indent);

ast * InitNoeud(){
  ast * p;
  if (( p = malloc(sizeof(ast))) == NULL) {
    ErrorAst("echec allocation mémoire");
  } else {
    p->type = 0;
    p->type_str[0] = '\0';
    p->valeur = 0;
    p->op = 0;
    p->filsG = NULL;
    p->filsD = NULL;
    p->id[0] = '\0';
    p->codelen = 0;
    p->comp[0] = '\0';
    p->ligne = yylineno;
    p->est_pointeur = 0;
  }
  return p;
}

ast * CreerFeuilleID(char * ID){
  ast * p = InitNoeud();

  p->type = AST_ID;
  strcpy(p->type_str,"ID");
  strcpy(p->id,ID);
  return p;
}

void FreeAst(ast * p){
  if (p == NULL) return;
  FreeAst(p->filsG);
  FreeAst(p->filsD);
  free(p);
}

ast * CreerFeuilleNB(int nb){
  ast * p = InitNoeud();

  p->type = AST_NB;
  strcpy(p->type_str,"NB");
  p->valeur = nb;
  return p;
}

ast *CreerNoeud(int op, ast * p1,ast * p2)
{
  ast * p = InitNoeud();
  p->type = AST_OP;
  strcpy(p->type_str,"OP");
  p->op = op;
  p->filsG = p1;
  p->filsD = p2;
  return p;
}

ast* CreerNoeudAFF(int op, ast*p1,char* id)
{
  ast * p = InitNoeud();
  p->type = AST_AFF;
  strcpy(p->type_str,"AFF");
  p->op = op;
  p->filsG = p1;
  strcpy(p->id,id);
  return p;
}

ast* CreerNoeudLI(ast*p1,ast* p2)
{
  ast * p = InitNoeud();
  p->type = AST_LI;
  strcpy(p->type_str,"LI");
  p->filsG = p1;
  p->filsD = p2;
  return p;
}

ast* CreerNoeudListeInit(ast*p1,ast*p2){
  ast * p = InitNoeud();
  p->type = AST_DECLA;
  strcpy(p->type_str,"DECLA");
  p->filsG = p1;
  p->filsD = p2;
  return p;
}

ast* CreerNoeudInitialisation(char* id,ast*p1){
  ast * p = InitNoeud();
  p->type = AST_INIT;
  strcpy(p->type_str,"INIT");
  strcpy(p->id,id);
  p->filsG = p1;
  return p;
}

ast* CreerNoeudTQ(ast* p1, ast* p2){
  ast* p = InitNoeud();
  p->type = AST_TQ;
  strcpy(p->type_str,"TQ");
  p->filsG = p1;
  p->filsD = p2;
  return p;
}

ast* CreerProg(ast* declaG, ast* lf, ast* main){
  ast* lf_main = InitNoeud();
  lf_main->type = AST_LF_MAIN;
  strcpy(lf_main->type_str, "LF_MAIN"); //liste fontion et main
  lf_main->filsG = lf;
  lf_main->filsD = main;

  ast* p = InitNoeud();
  p->type = AST_PROG;
  strcpy(p->type_str, "PROG"); //var global
  p->filsG = declaG;
  p->filsD = lf_main;
  return p;
}

ast* CreerNoeudMain(ast* decls, ast* instrs){
  ast* p = InitNoeud();
  p->type = AST_MAIN;
  strcpy(p->type_str,"MAIN");
  p->filsG = decls;
  p->filsD = instrs;
  return p;
}

ast* CreerNoeudLF(ast* listeF, ast* fonct){
  ast* p = InitNoeud();
  p->type = AST_LF;
  strcpy(p->type_str,"LF");
  p->filsG = listeF;
  p->filsD = fonct;
  return p;
}

ast* CreerNoeudFonction(char* id, ast* params, ast* decls, ast* instrs, ast* retour){
  ast* bloc = InitNoeud();
  bloc->type = AST_BLOC;
  strcpy(bloc->type_str, "BLOC"); //corps executable 
  bloc->filsG = instrs;
  bloc->filsD = CreerNoeudRetour(retour);

  ast* corps = InitNoeud();
  corps->type = AST_CORPS;
  strcpy(corps->type_str, "CORPS");// var + exec
  corps->filsG = decls;
  corps->filsD = bloc;

  ast* p = InitNoeud();
  p->type = AST_FONCT;
  strcpy(p->type_str, "FONCT"); //total 
  strcpy(p->id, id);
  p->filsG = params;
  p->filsD = corps;
  return p;
}

ast* CreerNoeudRetour(ast* exp){
  ast* p = InitNoeud();
  p->type = AST_RETOUR;
  strcpy(p->type_str,"RET");
  p->filsG = exp;
  return p;
}

ast* CreerNoeudParam(char* id, ast* suiv){
  ast* p = InitNoeud();
  p->type = AST_PARAM;
  strcpy(p->type_str,"PARAM");
  strcpy(p->id,id);
  p->filsG = suiv;
  return p;
} //suiv pour stocker tout les parametres sous forme de liste chaine 

ast* CreerNoeudArg(ast* exp, ast* suiv){
  ast* p = InitNoeud();
  p->type = AST_ARG   ;
  strcpy(p->type_str,"ARG");
  p->filsG = exp;
  p->filsD = suiv;
  return p;
}

ast* CreerNoeudAppel(char* id, ast* args){
  ast* p = InitNoeud();
  p->type = AST_APPEL ;
  strcpy(p->type_str,"APPL");
  strcpy(p->id,id);
  p->filsD = args;
  return p;
}

ast* CreerNoeudComp(char* comp, ast* p1, ast* p2){
  ast* p = InitNoeud();
  p->type = AST_COMP;
  strcpy(p->type_str, "COMP");
  strcpy(p->comp, comp);
  p->filsG = p1;
  p->filsD = p2;
  return p;
}

ast* CreerNoeudSi(ast* p1, ast* p2) {
  ast* p = InitNoeud();
  p->type = AST_SI;
  strcpy(p->type_str, "SI");
  p->filsG = p1;
  p->filsD = p2;
  return p;
}

ast* CreerNoeudSiCorps(ast* p1, ast* p2) {
  ast* p = InitNoeud();
  p->type = AST_SI_CORPS;
  strcpy(p->type_str, "SI_CORPS");
  p->filsG = p1;
  p->filsD = p2;
  return p;
}

ast* CreerNoeudDeclaTableau(char *id, int taille){
  ast* p = InitNoeud();
  p->type = AST_DECLA_TAB;
  strcpy(p->type_str, "DECLA_TAB");
  strcpy(p->id, id);
  p->valeur = taille;
  return p;
}

ast* CreerNoeudLectureTableau(char* id, ast* p1){
  ast* p = InitNoeud();
  p->type = AST_LECTURE_TAB;
  strcpy(p->type_str, "LECTURE_TAB");
  strcpy(p->id, id);
  p->filsG = p1;
  return p;
}

ast* CreerNoeudAddr(char* id) {
    ast* p = InitNoeud();
    p->type = AST_ADDR;
    strcpy(p->type_str, "ADDR");
    strcpy(p->id, id);
    return p;
}

ast* CreerNoeudDerefLect(ast* expr) {
    ast* p = InitNoeud();
    p->type = AST_DEREF_LECT;
    strcpy(p->type_str, "DEREF_LECT");
    p->filsG = expr;
    return p;
}

ast* CreerNoeudDerefAffect(ast* cible, ast* val) {
    ast* p = InitNoeud();
    p->type = AST_DEREF_AFFECT;
    strcpy(p->type_str, "DEREF_AFF");
    p->filsG = cible;
    p->filsD = val;
    return p;
}

ast* CreerNoeudAffectTableau(char* id, ast* p1, ast* p2){
  ast* p = InitNoeud();
  p->type = AST_AFFECT_TAB;
  strcpy(p->type_str, "AFFECT_TAB");
  strcpy(p->id, id);
  p->filsG = p1;
  p->filsD = p2;
  return p;
}

ast* CreerNoeudProcedure(char* id, ast* params, ast* decls, ast* instrs){
  ast* bloc = InitNoeud();
  bloc->type = AST_BLOC;
  strcpy(bloc->type_str, "BLOC"); //corps executable
  bloc->filsG = instrs;
  bloc->filsD = NULL;

  ast* corps = InitNoeud();
  corps->type = AST_CORPS;
  strcpy(corps->type_str, "CORPS");// var + exec
  corps->filsG = decls;
  corps->filsD = bloc;

  ast* p = InitNoeud();
  p->type = AST_PROC;
  strcpy(p->type_str, "PROC"); //total
  strcpy(p->id, id);
  p->filsG = params;
  p->filsD = corps;
  return p;
}

ast* CreerNoeudAppelProcedure(char* id, ast* args){
  ast* p = InitNoeud();
  p->type = AST_APPEL_PROC ;
  strcpy(p->type_str,"APPL_PROC");
  strcpy(p->id,id);
  p->filsD = args;
  return p;
}

// cree un prototype sans corps pour que le semantique connaisse la signature avant le link
ast* CreerNoeudExtern(int type, char* id, ast* params){
  ast* p = InitNoeud();
  p->type = type;
  strcpy(p->type_str, type == AST_EXTERN_FONCT ? "EXT_FONCT" : "EXT_PROC");
  strcpy(p->id, id);
  p->filsG = params;
  p->filsD = NULL;
  return p;
}


int indentation = -1;
void PrintAst(ast * p){
  if (p == NULL) return;
  indentation ++;
  char indent[32] ="";
  int max_indent = indentation < 31 ? indentation : 31; 
  for(int i = 0;i<max_indent;i++)
    {
      indent[i] = '\t';
    }
  indent[max_indent] = '\0';
  switch(p->type){
  case AST_NB:
    PrintNB(p,indent);
    break;
  case AST_OP:
    PrintOP(p,indent);
    PrintAst(p->filsG);
    PrintAst(p->filsD);
    break;
  case AST_ID:
    PrintID(p,indent);
    break;
  case AST_AFF:
    PrintAFF(p,indent);
    PrintAst(p->filsG);
    break;
  case AST_LI:
    PrintListeI(p, indent);
    break;
  case AST_DECLA:
    PrintListeI(p,indent);
    break;
  case AST_INIT:
    PrintID(p,indent);
    PrintAst(p->filsG);
    break;
  case AST_TQ:
    PrintListeI(p,indent);
    break;
  case AST_PROG: //tous le meme print
  case AST_LF_MAIN:
  case AST_MAIN:
  case AST_LF:
  case AST_CORPS:
  case AST_BLOC:
  case AST_RETOUR:
  case AST_ARG:
    PrintListeI(p, indent);
    break;
  case AST_PROC:
  case AST_FONCT:
    PrintID(p, indent);
    PrintAst(p->filsG);
    PrintAst(p->filsD);
    break;
  case AST_EXTERN_FONCT:
  case AST_EXTERN_PROC:
    PrintID(p, indent);
    PrintAst(p->filsG);
    break;
  case AST_PARAM:
    PrintID(p, indent);
    PrintAst(p->filsG);
    break;
  case AST_APPEL_PROC:
  case AST_APPEL:
    PrintID(p, indent);
    PrintAst(p->filsD);
    break;
  case AST_COMP:
    PrintComp(p, indent);
    PrintAst(p->filsG);
    PrintAst(p->filsD);
    break;
  case AST_SI:
  case AST_SI_CORPS:
    PrintListeI(p, indent);
    break;
  case AST_DECLA_TAB:
    PrintID(p, indent);
    break;
  case AST_LECTURE_TAB:
    PrintID(p, indent);
    PrintAst(p->filsG);
    break;
  case AST_AFFECT_TAB:
    PrintID(p, indent);
    PrintAst(p->filsG);
    PrintAst(p->filsD);
    break;
  case AST_ADDR:
    PrintID(p, indent);
    break;
  case AST_DEREF_LECT:
  case AST_DEREF_AFFECT:
    PrintListeI(p, indent); // affiche type_str + parcourt filsG (et filsD si non NULL)
    break;
  default:
    fprintf(stderr,"[Erreur] type <%d>: %s non reconnu\n",p->type,p->type_str);
    break;
  }
  indentation--;
}

void ErrorAst(const char * errmsg){
  fprintf(stderr,"[AST error] %s\n",errmsg);
  exit(1);
}

static void PrintNB(ast *p, char *indent){
  printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "Noeud:  " TXT_NULL BKG_GREEN "%20s" TXT_NULL "\n", indent,  p->type_str);
  printf("%s" BKG_GRAY TXT_BOLD           "Adresse:" TXT_NULL BKG_GRAY  "%20p" TXT_NULL "\n" ,indent, p);
  printf("%s" BKG_GRAY TXT_BOLD            "Valeur: " TXT_NULL BKG_GRAY  "%20d" TXT_NULL "\n" ,indent, p->valeur);
}

static void PrintOP(ast *p, char* indent)
{
  printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "Noeud:  " TXT_NULL BKG_GREEN "%20s" TXT_NULL "\n", indent,  p->type_str);
  printf("%s" BKG_GRAY TXT_BOLD           "Adresse:" TXT_NULL BKG_GRAY  "%20p" TXT_NULL "\n" ,indent, p);
  printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "Operateur:  " TXT_NULL BKG_GREEN "%20c" TXT_NULL "\n", indent,  p->op);
  printf("%s" BKG_GRAY TXT_BOLD           "filsG:" TXT_NULL BKG_GRAY  "%20p" TXT_NULL "\n" ,indent, p->filsG);
;
 printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "filsD:  " TXT_NULL BKG_GREEN "%20p" TXT_NULL "\n", indent,  p->filsD);

}

static void PrintID(ast *p, char *indent){
  printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "Noeud:  " TXT_NULL BKG_GREEN "%20s" TXT_NULL "\n", indent,  p->type_str);
  printf("%s" BKG_GRAY TXT_BOLD           "Adresse:" TXT_NULL BKG_GRAY  "%20p" TXT_NULL "\n" ,indent, p);
  printf("%s" BKG_GRAY TXT_BOLD            "id: " TXT_NULL BKG_GRAY  "%20s" TXT_NULL "\n" ,indent, p->id);
}

static void PrintAFF(ast *p, char* indent)
{
  printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "Noeud:  " TXT_NULL BKG_GREEN "%20s" TXT_NULL "\n", indent,  p->type_str);
  printf("%s" BKG_GRAY TXT_BOLD           "Adresse:" TXT_NULL BKG_GRAY  "%20p" TXT_NULL "\n" ,indent, p);
  printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "Operateur:  " TXT_NULL BKG_GREEN "%20c" TXT_NULL "\n", indent,  p->op);
  printf("%s" BKG_GRAY TXT_BOLD           "filsG:" TXT_NULL BKG_GRAY  "%20p" TXT_NULL "\n" ,indent, p->filsG);
  printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "filsD:  " TXT_NULL BKG_GREEN "%20s" TXT_NULL "\n", indent,  p->id);

}

static void PrintListeI(ast *p, char* indent)
{
  printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "Noeud:  " TXT_NULL BKG_GREEN "%20s" TXT_NULL "\n", indent,  p->type_str);
  printf("%s" BKG_GRAY TXT_BOLD           "Adresse:" TXT_NULL BKG_GRAY  "%20p" TXT_NULL "\n" ,indent, p);
  PrintAst(p->filsG);
  PrintAst(p->filsD);

}

static void PrintComp(ast *p, char* indent) {
  printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "Noeud:  " TXT_NULL BKG_GREEN "%20s" TXT_NULL "\n", indent,  p->type_str);
  printf("%s" BKG_GRAY TXT_BOLD           "Adresse:" TXT_NULL BKG_GRAY  "%20p" TXT_NULL "\n" ,indent, p);
  printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "Comparateur:  " TXT_NULL BKG_GREEN "%20s" TXT_NULL "\n", indent,  p->comp);
  printf("%s" BKG_GRAY TXT_BOLD           "filsG:" TXT_NULL BKG_GRAY  "%20p" TXT_NULL "\n" ,indent, p->filsG);
 printf("%s" TXT_BOLD BKG_GREEN  TXT_BLUE "filsD:  " TXT_NULL BKG_GREEN "%20p" TXT_NULL "\n", indent,  p->filsD);
}

