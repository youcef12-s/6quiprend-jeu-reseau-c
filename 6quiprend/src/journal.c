#include "journal.h"
#include <string.h>

static int empty(FILE* f){
    long c=ftell(f); fseek(f,0,SEEK_END);
    long s=ftell(f); fseek(f,c,SEEK_SET);
    return s==0;
}
FILE* journal_ouvrir(const char* p){
    FILE* f=fopen(p,"a+");
    if (!f) return NULL;
    if (empty(f)){
        fprintf(f,"ts_ms,event,player,team,detail\n");
        fflush(f);
    }
    return f;
}
int journal_ecrire(FILE* f,long ts,const char* e,const char* pl,const char* t,const char* d){
    if (!f) return -1;
    if(!e)  e  ="";
    if(!pl) pl ="";
    if(!t)  t  ="";
    if(!d)  d  ="";
    int n=fprintf(f,"%ld,%s,%s,%s,%s\n",ts,e,pl,t,d);
    fflush(f);
    return (n<0)?-1:0;
}
void journal_fermer(FILE* f){ if (f) fclose(f); }
