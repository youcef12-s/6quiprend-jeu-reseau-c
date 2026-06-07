#include "util.h"
#include <time.h>
#include <stdlib.h>

long now_ms(void){
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (long)(ts.tv_sec*1000L + ts.tv_nsec/1000000L);
}
void melanger(int* t,int n){
    if(!t||n<=1) return;
    for(int i=n-1;i>0;--i){
        int j = rand() % (i+1);
        int tmp=t[i]; t[i]=t[j]; t[j]=tmp;
    }
}
int main_index_min(const int* t,int n){
    if(!t||n<=0) return -1;
    int idx=0; for(int i=1;i<n;i++) if(t[i]<t[idx]) idx=i;
    return idx;
}
int main_remove_at(int* t,int* n,int idx){
    if(!t||!n||idx<0||idx>=*n) return -1;
    int v=t[idx];
    for(int i=idx;i+1<*n;i++) t[i]=t[i+1];
    (*n)--;
    return v;
}
