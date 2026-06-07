#ifndef COMMUN_H
#define COMMUN_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

enum {
    NB_LIGNES        = 4,
    TAILLE_LIGNE     = 5,
    NB_CARTES_TOTAL  = 104,
    NB_CARTES_MAIN   = 10,
    NB_JOUEURS_MAX   = 12
};

typedef struct { int cartes[TAILLE_LIGNE]; int nb; } Ligne;
typedef struct { Ligne lignes[NB_LIGNES]; } Plateau;
typedef struct { int cartes[NB_CARTES_MAIN]; int nb; } MainJoueur;

typedef struct {
    int nb_joueurs;
    int scores[NB_JOUEURS_MAX];
    Plateau plateau;
    int paquet[NB_CARTES_TOTAL];
    int index_paquet;
} EtatJeu;

#endif
