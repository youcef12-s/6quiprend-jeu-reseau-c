#ifndef REGLES_H
#define REGLES_H
#include "commun.h"

int tete_boeuf(int carte);
int penalite_ligne(const Ligne* l);
int ligne_pour_carte(int carte, const Plateau* p);
int ligne_a_prendre_min_penalite(const Plateau* p);
int appliquer_pose(Plateau* p, int carte, int* score_joueur);

#endif
