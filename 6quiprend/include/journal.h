#ifndef JOURNAL_H
#define JOURNAL_H
#include <stdio.h>
FILE* journal_ouvrir(const char* chemin);
int journal_ecrire(FILE* f,long ts,const char* event,const char* player,const char* team,const char* detail);
void journal_fermer(FILE* f);
#endif
