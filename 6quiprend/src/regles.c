#include "regles.h"

int tete_boeuf(int c){
    int t=1;
    if (c%10==0) t=3;
    if (c%5==0)  t=2;
    if (c%11==0) t=5;
    if (c==55)   t=7;
    return t;
}
int penalite_ligne(const Ligne* l){
    int s=0;
    for(int i=0;i<l->nb;i++) s+=tete_boeuf(l->cartes[i]);
    return s;
}
int ligne_pour_carte(int carte,const Plateau* p){
    int best=-1,bestd=99999;
    for(int l=0;l<NB_LIGNES;l++){
        int last = p->lignes[l].cartes[p->lignes[l].nb-1];
        if (last < carte){
            int d = carte - last;
            if (d < bestd){ bestd=d; best=l; }
        }
    }
    return best; /* -1 => prise obligatoire */
}
int ligne_a_prendre_min_penalite(const Plateau* p){
    int best=0,bp=penalite_ligne(&p->lignes[0]);
    for(int l=1;l<NB_LIGNES;l++){
        int pen = penalite_ligne(&p->lignes[l]);
        if (pen < bp){ bp=pen; best=l; }
    }
    return best;
}
int appliquer_pose(Plateau* p,int carte,int* sc){
    int l = ligne_pour_carte(carte,p);
    if (l>=0){
        if (p->lignes[l].nb == TAILLE_LIGNE){
            if (sc) *sc += penalite_ligne(&p->lignes[l]);
            p->lignes[l].nb = 0;
            p->lignes[l].cartes[p->lignes[l].nb++] = carte;
        } else {
            p->lignes[l].cartes[p->lignes[l].nb++] = carte;
        }
        return l;
    } else {
        int take = ligne_a_prendre_min_penalite(p);
        if (sc) *sc += penalite_ligne(&p->lignes[take]);
        p->lignes[take].nb = 0;
        p->lignes[take].cartes[p->lignes[take].nb++] = carte;
        return take;
    }
}
