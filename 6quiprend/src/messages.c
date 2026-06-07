#include "messages.h"
#include <stdio.h>
#include <string.h>

int build_line(char* buf,size_t n,const char* type,
               const char* k1,const char* v1,
               const char* k2,const char* v2,
               const char* k3,const char* v3){
    int r = snprintf(buf,n,"%s", type?type:"");
    if (r<0 || (size_t)r>=n) return -1;
    size_t u = (size_t)r;
    const struct { const char* k; const char* v; } kv[3]={{k1,v1},{k2,v2},{k3,v3}};
    for (int i=0;i<3;i++){
        if (kv[i].k && kv[i].v){
            r = snprintf(buf+u, n-u, ";%s=%s", kv[i].k, kv[i].v);
            if (r<0 || (size_t)r>=n-u) return -1;
            u += (size_t)r;
        }
    }
    if (u+2>n) return -1;
    buf[u++] = '\n'; buf[u]='\0';
    return (int)u;
}
int kv_get(const char* line,const char* key,char* out,size_t out_n){
    if (!line || !key || !out || out_n==0) return -1;
    char pat[128]; snprintf(pat,sizeof pat,";%s=",key);
    const char* first = strchr(line,';');
    const char* p = first ? strstr(first, pat) : NULL;
    if (!p) return -1;
    p += strlen(pat);
    size_t i=0;
    while (p[i] && p[i]!=';' && p[i]!='\n' && i+1<out_n){ out[i]=p[i]; i++; }
    out[i]='\0';
    return (int)i;
}
