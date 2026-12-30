%{
/* ============================================================
   dronescript_v2.l : MODIFIED lexical analyzer (Task 12)
   Adds  : SERIAL, ZONE, TIMESTAMP, malformed-token rules,
           line:column error messages
   Build : flex dronescript_v2.l && gcc -O2 lex.yy.c -o dscan2
   Run   : ./dscan file.ds        (print every token)
           ./dscan -s file.ds     (also print symbol table)
           ./dscan -q file.ds     (statistics only, for timing)
   ============================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Token codes (0 is reserved for end of file) */
enum { MISSION = 258, IF, AND, OR, THEN, GOTO, ALT, LOG, LAND, RETURN,
       IDENTIFIER, INTEGER, DECIMAL, TIME, STRING, RELOP, SEMI,
       SERIAL, ZONE, TIMESTAMP };

static const char *tname[] = { "MISSION","IF","AND","OR","THEN","GOTO","ALT",
  "LOG","LAND","RETURN","IDENTIFIER","INTEGER","DECIMAL","TIME","STRING",
  "RELOP","SEMI","SERIAL","ZONE","TIMESTAMP" };

enum { LT, LE, GT, GE, EQ, NE };
static const char *opname[] = { "LT","LE","GT","GE","EQ","NE" };

/* Attribute value handed to the parser */
union { int ival; double dval; int sym; char *sval; } yylval;

static long n_tokens = 0, n_errors = 0;
static int  quiet = 0;
static int  col = 1, tok_col = 1;     /* current and token column */

/* runs before every rule: remember where the lexeme started */
#define YY_USER_ACTION do { tok_col = col;                        \
    for (int k_ = 0; k_ < yyleng; k_++)                           \
        col = (yytext[k_] == '\n') ? 1 : col + 1; } while (0);

#include "symtab.h"

static void lex_error(const char *msg, const char *lexeme, int line)
{
    n_errors++;
    if (!quiet) printf("line %d:%d  ** LEXICAL ERROR ** %s: %s\n",
                       line, tok_col, msg, lexeme);
}
%}

%option noyywrap yylineno noinput nounput
%x S_ALT S_LAT S_LON

DIGIT     [0-9]
LETTER    [A-Za-z]
ID        {LETTER}({LETTER}|{DIGIT}|_)*
INTEGER   {DIGIT}+
DECIMAL   -?{DIGIT}+"."{DIGIT}+
HOUR      ([01][0-9]|2[0-3])
MINUTE    [0-5][0-9]
TIME      {HOUR}":"{MINUTE}
ALTITUDE  (120|1[01][0-9]|[1-9]?[0-9])
LAT       -?(90"."0+|[1-8]?[0-9]"."[0-9]+)
LON       -?(180"."0+|(1[0-7][0-9]|[1-9]?[0-9])"."[0-9]+)
STRING    \"[^"\n]*\"
BADSTRING \"[^"\n]*
COMMENT   ("#"|"//")[^\n]*
WS        [ \t\r\n]+

HEX       [0-9A-Fa-f]
SERIAL    {HEX}{16}
BADSERIAL {HEX}{12,}
ZONE      [A-Z]{3}"-"[A-Z]{2}"-"[0-9]{4}
MONTH     (0[1-9]|1[0-2])
DAY       (0[1-9]|[12][0-9]|3[01])
DATE      [0-9]{4}"-"{MONTH}"-"{DAY}
OFFSET    (Z|[+-]{HOUR}":"{MINUTE})
TSTAMP    {DATE}T{HOUR}":"{MINUTE}":"{MINUTE}("."[0-9]+)?{OFFSET}
BADZONE   [A-Z]{3}"-"[A-Za-z0-9_-]*
BADSTAMP  [0-9]{4}"-"[0-9]{1,2}"-"[0-9]{1,2}([Tt][0-9:.+Zz-]*)?
BADNUM    {DIGIT}+({LETTER}|_)({LETTER}|{DIGIT}|_)*
JUNK      [^A-Za-z0-9_ \t\r\n"#<>=!;/.-]+

%%

<*>{WS}            { /* skip white space; yylineno counts lines */ }
<*>{COMMENT}       { /* skip comments */ }

"MISSION"          { return MISSION; }
"IF"               { return IF; }
"AND"              { return AND; }
"OR"               { return OR; }
"THEN"             { return THEN; }
"GOTO"             { BEGIN S_LAT; return GOTO; }
"ALT"              { BEGIN S_ALT; return ALT; }
"LOG"              { return LOG; }
"LAND"             { return LAND; }
"RETURN"           { return RETURN; }

{TSTAMP}           { yylval.sval = yytext; return TIMESTAMP; }
{BADSTAMP}         { lex_error("malformed timestamp", yytext, yylineno); }
{ZONE}             { yylval.sval = yytext; return ZONE; }
{BADZONE}          { lex_error("malformed zone code", yytext, yylineno); }
{SERIAL}           { yylval.sval = yytext; return SERIAL; }   /* before ID */
{BADSERIAL}        { lex_error("malformed serial number", yytext, yylineno); }
{BADNUM}           { lex_error("malformed number or serial", yytext, yylineno); }

{ID}               { yylval.sym = install_id(yytext, yyleng, yylineno);
                     return IDENTIFIER; }

{TIME}             { yylval.ival = atoi(yytext) * 60 + atoi(yytext + 3);
                     return TIME; }
{DIGIT}+":"{DIGIT}+ { lex_error("invalid time", yytext, yylineno); }

{DECIMAL}          { yylval.dval = atof(yytext); return DECIMAL; }
{INTEGER}          { yylval.ival = atoi(yytext); return INTEGER; }

<S_ALT>{ALTITUDE}  { BEGIN INITIAL; yylval.ival = atoi(yytext); return INTEGER; }
<S_ALT>{INTEGER}   { BEGIN INITIAL;
                     lex_error("altitude outside 0-120 m", yytext, yylineno); }
<S_ALT>{DECIMAL}   { BEGIN INITIAL;
                     lex_error("altitude must be a whole number", yytext, yylineno); }

<S_LAT>{LAT}       { BEGIN S_LON; yylval.dval = atof(yytext); return DECIMAL; }
<S_LAT>{DECIMAL}   { BEGIN S_LON;
                     lex_error("latitude outside -90..90", yytext, yylineno); }
<S_LON>{LON}       { BEGIN INITIAL; yylval.dval = atof(yytext); return DECIMAL; }
<S_LON>{DECIMAL}   { BEGIN INITIAL;
                     lex_error("longitude outside -180..180", yytext, yylineno); }
<S_ALT,S_LAT,S_LON>. { col--; yyless(0); BEGIN INITIAL; /* not a number: rescan */ }

{STRING}           { yylval.sval = yytext; return STRING; }
{BADSTRING}        { /* recovery: close the string at end of line, but give
                        a trailing ';' back so the parser can resynchronise */
                     int n = yyleng;
                     while (n > 1 && (yytext[n-1]==' ' || yytext[n-1]=='\r')) n--;
                     if (n > 1 && yytext[n-1] == ';') {
                         col -= yyleng - (n - 1); yyless(n - 1); }
                     lex_error("unterminated string", yytext, yylineno); }

"<="               { yylval.ival = LE; return RELOP; }
">="               { yylval.ival = GE; return RELOP; }
"=="               { yylval.ival = EQ; return RELOP; }
"!="               { yylval.ival = NE; return RELOP; }
"<"                { yylval.ival = LT; return RELOP; }
">"                { yylval.ival = GT; return RELOP; }
";"                { return SEMI; }

{JUNK}             { lex_error("illegal characters", yytext, yylineno); }
.                  { lex_error("illegal character", yytext, yylineno); }

%%

static void print_token(int t)
{
    printf("line %-3d  %-11s %-22s", yylineno, tname[t - MISSION], yytext);
    switch (t) {
      case IDENTIFIER: printf("symtab #%d", yylval.sym); break;
      case INTEGER:    printf("value %d", yylval.ival); break;
      case DECIMAL:    printf("value %.4f", yylval.dval); break;
      case TIME:       printf("%d minutes", yylval.ival); break;
      case RELOP:      printf("%s", opname[yylval.ival]); break;
      default:         printf("-");
    }
    putchar('\n');
}

int main(int argc, char **argv)
{
    int i = 1, show = 0, t;
    for (; i < argc && argv[i][0] == '-'; i++) {
        if (!strcmp(argv[i], "-q")) quiet = 1;
        if (!strcmp(argv[i], "-s")) show = 1;
    }
    if (i < argc && !(yyin = fopen(argv[i], "r"))) { perror(argv[i]); return 1; }

    struct timespec a, b;
    clock_gettime(CLOCK_MONOTONIC, &a);
    while ((t = yylex()) != 0) { n_tokens++; if (!quiet) print_token(t); }
    clock_gettime(CLOCK_MONOTONIC, &b);
    double ms = (b.tv_sec - a.tv_sec) * 1e3 + (b.tv_nsec - a.tv_nsec) / 1e6;

    if (show) {
        printf("\n--- SYMBOL TABLE ---\n%-6s %-16s %-11s %s\n",
               "index", "name", "first line", "uses");
        for (int k = 0; k < n_syms && k < 40; k++)
            printf("%-6d %-16s %-11d %d\n", order[k]->index, order[k]->name,
                   order[k]->line, order[k]->uses);
    }
    printf("\nlines=%d tokens=%ld errors=%ld identifiers=%d time_ms=%.3f\n",
           yylineno - 1, n_tokens, n_errors, n_syms, ms);
    return 0;
}
