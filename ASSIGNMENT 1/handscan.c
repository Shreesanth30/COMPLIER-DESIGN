/* handscan.c : hand-written scanner for the Task 12 token set,
   used only as a comparison with the LEX version.
   Build: gcc -O2 handscan.c -o hscan      Run: ./hscan [-q] file */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "symtab.h"

static const char *kw[] = {"MISSION","IF","AND","OR","THEN","GOTO","ALT","LOG","LAND","RETURN"};
static int quiet, line = 1, state;       /* state: 0 normal,1 ALT,2 LAT,3 LON */
static const char *bol;
static long ntok, nerr;

static void tok(const char *name, const char *s, int n) {
    ntok++; state = 0;
    if (!quiet) printf("%d %s %.*s\n", line, name, n, s);
}
static void err(const char *msg, const char *s, int n) {
    nerr++; state = 0;
    if (!quiet) printf("%d:%d ERROR %s: %.*s\n", line, (int)(s - bol) + 1, msg, n, s);
}
#define D(c) ((c) >= '0' && (c) <= '9')
#define A(c) (((c)|32) >= 'a' && ((c)|32) <= 'z')
#define W(c) (A(c) || D(c) || (c) == '_')
static int digits(const char *p) { int n = 0; while (D(p[n])) n++; return n; }
static int two(const char *p, int lo, int hi) {
    if (!D(p[0]) || !D(p[1])) return 0;
    int v = (p[0]-'0')*10 + p[1]-'0'; return v >= lo && v <= hi;
}
static int hhmm(const char *p) { return two(p,0,23) && p[2]==':' && two(p+3,0,59); }

/* length of a valid ISO-8601 timestamp at p, else 0 */
static int tstamp(const char *p) {
    if (digits(p)!=4 || p[4]!='-' || !two(p+5,1,12) || p[7]!='-' || !two(p+8,1,31)
        || p[10]!='T' || !hhmm(p+11) || p[16]!=':' || !two(p+17,0,59)) return 0;
    int n = 19;
    if (p[n]=='.' && D(p[n+1])) n += 1 + digits(p+n+1);
    if (p[n]=='Z') return n+1;
    if ((p[n]=='+'||p[n]=='-') && hhmm(p+n+1)) return n+6;
    return 0;
}
/* length of a malformed timestamp, else 0 */
static int badstamp(const char *p) {
    int a, b;
    if (digits(p)!=4 || p[4]!='-') return 0;
    a = digits(p+5); if (a<1 || a>2 || p[5+a]!='-') return 0;
    b = digits(p+6+a); if (b<1) return 0;
    if (b>2) return 6+a+2;
    int n = 6+a+b;
    if (p[n]=='T'||p[n]=='t') { n++; while (p[n] && strchr("0123456789:.+Zz-", p[n])) n++; }
    return n;
}
static int range_ok(const char *p, int n, int max) {      /* latitude / longitude */
    if (*p=='-') { p++; n--; }
    int w = digits(p), v = atoi(p);
    if (w > 3 || (w > 1 && p[0]=='0')) return 0;
    if (v < max) return 1;
    if (v > max) return 0;
    for (int i = w+1; i < n; i++) if (p[i] != '0') return 0;
    return 1;
}
static void number(const char *s, int n, int decimal) {
    if (state == 1) {
        if (decimal) { err("altitude must be a whole number", s, n); return; }
        int ok = n<=3 && atoi(s)<=120 && !(n>1 && s[0]=='0' && !(n==3 && s[1]=='1'));
        if (ok) tok("INTEGER", s, n); else err("altitude outside 0-120 m", s, n);
    } else if (state == 2 && decimal) {
        if (range_ok(s,n,90)) { tok("DECIMAL",s,n); } else err("latitude outside -90..90",s,n);
        state = 3;
    } else if (state == 3 && decimal) {
        if (range_ok(s,n,180)) tok("DECIMAL",s,n); else err("longitude outside -180..180",s,n);
    } else tok(decimal ? "DECIMAL" : "INTEGER", s, n);
}

static void scan(char *p) {
    bol = p;
    while (*p) {
        char c = *p; int n = 1;
        if (c=='\n') { line++; p++; bol = p; continue; }
        if (c==' '||c=='\t'||c=='\r') { p++; continue; }
        if (c=='#' || (c=='/'&&p[1]=='/')) { while (*p && *p!='\n') p++; continue; }
        if (W(c)) {
            while (W(p[n])) n++;
            /* zone codes */
            if (n==3 && p[3]=='-' && isupper((unsigned char)p[0]) && isupper((unsigned char)p[1])
                     && isupper((unsigned char)p[2])) {
                int m = 4; while (W(p[m]) || p[m]=='-') m++;
                if (m==11 && isupper((unsigned char)p[4]) && isupper((unsigned char)p[5])
                    && p[6]=='-' && digits(p+7)==4) tok("ZONE",p,m);
                else if (m>11 && isupper((unsigned char)p[4]) && isupper((unsigned char)p[5])
                    && p[6]=='-' && D(p[7]) && D(p[8]) && D(p[9]) && D(p[10])) { m=11; tok("ZONE",p,m); }
                else err("malformed zone code",p,m);
                p += m; continue;
            }
            int hex = 0; while (isxdigit((unsigned char)p[hex])) hex++;
            if (hex==16 && n==16) { tok("SERIAL",p,16); p+=16; continue; }
            if (hex==n && n>=12) { err("malformed serial number",p,n); p+=n; continue; }
            if (D(c)) {
                int d = digits(p), m;
                if ((m = tstamp(p))) { int b = badstamp(p);
                    if (b <= m) { tok("TIMESTAMP",p,m); p+=m; continue; } }
                if ((m = badstamp(p))) { err("malformed timestamp",p,m); p+=m; continue; }
                if (p[d]==':' && D(p[d+1])) { m = d+1+digits(p+d+1);
                    if (m==5 && hhmm(p)) tok("TIME",p,m); else err("invalid time",p,m);
                    p+=m; continue; }
                if (d==n && p[d]=='.' && D(p[d+1])) { m = d+1+digits(p+d+1);
                    number(p,m,1); p+=m; continue; }
                if (d==n) { number(p,n,0); p+=n; continue; }
                err("malformed number or serial",p,n); p+=n; continue;
            }
            if (c=='_') { err("illegal character",p,1); p++; continue; }
            int k;
            for (k = 0; k < 10; k++)
                if ((int)strlen(kw[k])==n && !memcmp(p,kw[k],n)) break;
            if (k<10) { tok(kw[k],p,n); if (k==5) state=2; if (k==6) state=1; }
            else { install_id(p,n,line); tok("IDENTIFIER",p,n); }
            p += n; continue;
        }
        if (c=='-' && D(p[1])) { int d = digits(p+1);
            if (p[1+d]=='.' && D(p[2+d])) { n = 2+d+digits(p+2+d); number(p,n,1); p+=n; continue; } }
        if (c=='"') {
            while (p[n] && p[n]!='"' && p[n]!='\n') n++;
            if (p[n]=='"') { tok("STRING",p,n+1); p+=n+1; continue; }
            int m = n; while (m>1 && (p[m-1]==' '||p[m-1]=='\r')) m--;
            if (m>1 && p[m-1]==';') n = m-1;
            err("unterminated string",p,n); p+=n; continue;
        }
        if (strchr("<>=!",c) && p[1]=='=') { tok("RELOP",p,2); p+=2; continue; }
        if (c=='<'||c=='>') { tok("RELOP",p,1); p++; continue; }
        if (c==';') { tok("SEMI",p,1); p++; continue; }
        if (!strchr("=!/.-",c)) {
            while (p[n] && !W(p[n]) && !strchr(" \t\r\n\"#<>=!;/.-",p[n])) n++;
            err("illegal characters",p,n);
        } else err("illegal character",p,1);
        p += n;
    }
}
int main(int argc, char **argv) {
    int i = 1;
    if (i<argc && !strcmp(argv[i],"-q")) { quiet = 1; i++; }
    if (i >= argc) { fprintf(stderr,"usage: hscan [-q] file\n"); return 1; }
    struct timespec a, b;
    clock_gettime(CLOCK_MONOTONIC,&a);
    FILE *f = fopen(argv[i],"rb"); if (!f) { perror(argv[i]); return 1; }
    fseek(f,0,SEEK_END); long len = ftell(f); rewind(f);
    char *buf = calloc(len+32,1);               /* zero padding = sentinel */
    if (fread(buf,1,len,f) != (size_t)len) return 1;
    scan(buf);
    clock_gettime(CLOCK_MONOTONIC,&b);
    printf("\nlines=%d tokens=%ld errors=%ld time_ms=%.3f\n", line-1, ntok, nerr,
           (b.tv_sec-a.tv_sec)*1e3+(b.tv_nsec-a.tv_nsec)/1e6);
    return 0;
}
