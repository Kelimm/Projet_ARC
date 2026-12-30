%{
  #include <string.h>
  #include "ast.h"
  #include "parser.h"

  //extern void yyerror(char *);

  //char errmsg[256]="";
  //const char charerr[] = "\x1b[1m\x1b[31m[erreur lexicale]\x1b[0m caractère \x1b[41m%c\x1b[0m inattendu";

  extern char srcname[64];
  
  /* MACRO défini 
   * Action executee avant chaque action semantique (meme vide)  
   * et rempli la variable Bison `yylloc` avec la position du token
   */
#define YY_USER_ACTION                                             \
  yylloc.first_line = yylloc.last_line;                            \
  yylloc.first_column = yylloc.last_column;                        \
  if (yylloc.last_line == yylineno)                                \
    yylloc.last_column += yyleng;                                  \
  else {                                                           \
    yylloc.last_line = yylineno;                                   \
    yylloc.last_column = 1;					   \
  }


  

%}
  
%option nounput
%option noinput
%option yylineno

NOMBRE          [0-9]+
IDENT           [a-zA-Z][a-zA-Z0-9]*

%%
"Retourner"   {return RETOUR;}
"main"  {return MAIN;}
"VAR"  {return VAR;}
"TQ"   {return TQ;}
"FAIRE" {return FAIRE;}
"FTQ"   {return FTQ;}
"DEBUT" {return DEBUT;}
"FIN"   {return FIN;}
"ALGO"  {return ALGO;}
"EXTERN" {return EXTERN;} // prototype d une fonction ou procedure definie dans un autre fichier
"MAIN"  {return MAIN;}
"SI" {return SI;}
"ALORS" {return ALORS;}
"SINON" {return SINON;}
"FSI" {return FSI;}
"VRAI"  {return VRAI;}
"FAUX"  {return FAUX;}
"ET"  {return ET;}
"OU"  {return OU;}
"NON"  {return NON;}
"//".* { /* Commentaire de ligne */}
"/*"([^*]|\*[^*/])*"*/" { /* Commentaire sur plusieurs lignes */}
"==" {return EGAL;}
"!=" {return DIFF;}
"<=" {return INFEG;}
">=" {return SUPEG;}
"<" {return INF;}
">" {return SUP;}

[+*%/=();,~&[\]-]     { return yytext[0];}
{IDENT}         { strcpy(yylval.id,yytext);return ID;}
{NOMBRE}        { yylval.nb = atoi(yytext); return NB; }
[\n \t]           { /* ignore les blancs */ }
.               {
                  fprintf(stderr, "%s:%d: erreur lexicale: caractere invalide '%c'\n",
                          srcname, yylineno, yytext[0]);
                  exit(1);
                }//srcname rempli dans le main du parser, yylineo est le num ligne courant, yytext le caractere invalide

%%
 
