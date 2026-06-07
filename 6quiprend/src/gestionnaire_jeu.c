#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/select.h>
#include <signal.h>

#include "commun.h"
#include "util.h"
#include "regles.h"
#include "io_unix.h"
#include "messages.h"
#include "journal.h"

#define BUF 1024

typedef struct {
    int fd, id, alive;
    char name[64], team[32];
    MainJoueur mainj;
} Client;

static volatile sig_atomic_t g_stop=0;
static void on_sigint(int s){ (void)s; g_stop=1; }

static void init_paquet(EtatJeu* etat){
    for(int i=0;i<NB_CARTES_TOTAL;i++) etat->paquet[i]=i+1;
    etat->index_paquet=0;
    melanger(etat->paquet, NB_CARTES_TOTAL);
}
static void plateau_str(const Plateau* p,char* out,size_t n){
    int pos=0; pos+=snprintf(out+pos,n-pos,"|");
    for(int l=0;l<NB_LIGNES;l++){
        for(int i=0;i<p->lignes[l].nb;i++){
            pos+=snprintf(out+pos,n-pos,"%d",p->lignes[l].cartes[i]);
            if(i+1<p->lignes[l].nb) pos+=snprintf(out+pos,n-pos," ");
        }
        pos+=snprintf(out+pos,n-pos,"|");
    }
}

int main(int argc,char** argv){
    if (argc<3){ fprintf(stderr,"Usage: %s <socket_path> <nb_joueurs>\n",argv[0]); return 1; }
    const char* sock=argv[1]; int NBJ=atoi(argv[2]);
    if (NBJ<1 || NBJ>NB_JOUEURS_MAX){ fprintf(stderr,"nb_joueurs invalide\n"); return 1; }

    signal(SIGINT,on_sigint); signal(SIGTERM,on_sigint);
    FILE* logf = journal_ouvrir("journal.csv"); if(!logf){perror("journal"); return 1;}
    int srv = creer_socket_serveur_unix(sock); if(srv<0){perror("socket"); return 1;}
    printf("[Gestionnaire] écoute %s — attente %d joueurs\n", sock, NBJ);

    Client cl[NB_JOUEURS_MAX]; memset(cl,0,sizeof cl);
    for(int i=0;i<NB_JOUEURS_MAX;i++){ cl[i].fd=-1; cl[i].id=i; }

    int nb_connectes=0; char buf[BUF];

    /* Connexions */
    while (!g_stop && nb_connectes<NBJ){
        fd_set rd; FD_ZERO(&rd); FD_SET(srv,&rd);
        int r = select(srv+1,&rd,NULL,NULL,NULL);
        if (r<0){ if(g_stop)break; perror("select"); break; }
        if (FD_ISSET(srv,&rd)){
            int cfd = accepter_client(srv);
            if (cfd>=0){
                int s=-1; for(int i=0;i<NB_JOUEURS_MAX;i++) if(cl[i].fd<0){s=i;break;}
                if (s<0){ const char* m="ERR;msg=full\n"; ecrire_tout(cfd,m,strlen(m)); close(cfd); continue; }
                cl[s].fd=cfd; cl[s].alive=1; snprintf(cl[s].name,sizeof cl[s].name,"J%d",s);
            }
        }
        for (int i=0;i<NB_JOUEURS_MAX;i++) if (cl[i].fd>=0){
            fd_set rs; FD_ZERO(&rs); FD_SET(cl[i].fd,&rs);
            struct timeval tv={0,0};
            int r2 = select(cl[i].fd+1,&rs,NULL,NULL,&tv);
            if (r2>0 && FD_ISSET(cl[i].fd,&rs)){
                int n = lire_ligne(cl[i].fd, buf, sizeof buf);
                if (n<=0){ close(cl[i].fd); cl[i].fd=-1; cl[i].alive=0; continue; }
                if (strncmp(buf,MSG_JOIN,strlen(MSG_JOIN))==0){
                    char name[64]="", team[32]="";
                    kv_get(buf,"player",name,sizeof name);
                    kv_get(buf,"team",team,sizeof team);
                    if (name[0]) snprintf(cl[i].name,sizeof cl[i].name,"%s",name);
                    if (team[0]) snprintf(cl[i].team,sizeof cl[i].team,"%s",team);
                    char ack[128], idb[16]; snprintf(idb,sizeof idb,"%d",cl[i].id);
                    build_line(ack,sizeof ack, MSG_ACK,"msg","welcome","id",idb,NULL,NULL);
                    ecrire_tout(cl[i].fd, ack, strlen(ack));
                    journal_ecrire(logf, now_ms(),"JOIN", cl[i].name, cl[i].team, "");
                    nb_connectes++;
                    printf("JOIN %s (%s) [%d/%d]\n", cl[i].name, cl[i].team, nb_connectes, NBJ);
                }
            }
        }
    }
    if (nb_connectes<NBJ){ printf("Arrêt (joueurs manquants).\n"); goto end; }

    /* Init partie */
    EtatJeu etat; memset(&etat,0,sizeof etat); etat.nb_joueurs=NBJ;
    init_paquet(&etat); srand((unsigned)now_ms());

    /* Distribuer */
    for (int t=0;t<NB_CARTES_MAIN;t++)
        for (int j=0;j<NB_JOUEURS_MAX;j++) if (cl[j].alive){
            int c = etat.paquet[etat.index_paquet++];
            cl[j].mainj.cartes[cl[j].mainj.nb++] = c;
        }
    for (int l=0;l<NB_LIGNES;l++){
        etat.plateau.lignes[l].nb=0;
        int c = etat.paquet[etat.index_paquet++];
        etat.plateau.lignes[l].cartes[0]=c;
        etat.plateau.lignes[l].nb=1;
    }
    for (int j=0;j<NB_JOUEURS_MAX;j++) if (cl[j].alive){
        char cards[256]=""; int pos=0;
        for (int k=0;k<cl[j].mainj.nb;k++)
            pos+=snprintf(cards+pos,sizeof cards-pos,"%d%s",cl[j].mainj.cartes[k],(k+1<cl[j].mainj.nb)?",":"");
        char h[320]; build_line(h,sizeof h, MSG_HAND, "cards",cards, NULL,NULL, NULL,NULL);
        ecrire_tout(cl[j].fd,h,strlen(h));
    }

    /* 10 tours */
    for (int tour=0;tour<NB_CARTES_MAIN && !g_stop;tour++){
        char board[512]; plateau_str(&etat.plateau,board,sizeof board);
        char rb[16]; snprintf(rb,sizeof rb,"%d",tour+1);
        char st[640]; build_line(st,sizeof st, MSG_STATE, "round",rb, "board",board, NULL,NULL);
        for (int j=0;j<NB_JOUEURS_MAX;j++) if (cl[j].alive) ecrire_tout(cl[j].fd, st, strlen(st));

        char yt[64]; build_line(yt,sizeof yt, MSG_YOUR, "round",rb, NULL,NULL, NULL,NULL);
        for (int j=0;j<NB_JOUEURS_MAX;j++) if (cl[j].alive) ecrire_tout(cl[j].fd, yt, strlen(yt));

        int played_id[NB_JOUEURS_MAX], played_card[NB_JOUEURS_MAX], nplayed=0;
        long deadline = now_ms()+45000; /* 45s */
        while (nplayed<NBJ && now_ms()<deadline){
            fd_set rd; FD_ZERO(&rd); int maxfd=-1;
            for (int j=0;j<NB_JOUEURS_MAX;j++) if (cl[j].alive){ FD_SET(cl[j].fd,&rd); if(cl[j].fd>maxfd)maxfd=cl[j].fd; }
            struct timeval tv; long left=deadline-now_ms(); if(left<0)left=0; tv.tv_sec=left/1000; tv.tv_usec=(left%1000)*1000;
            int r=select(maxfd+1,&rd,NULL,NULL,&tv); if(r<=0) break;
            for (int j=0;j<NB_JOUEURS_MAX;j++) if (cl[j].alive && FD_ISSET(cl[j].fd,&rd)){
                int n=lire_ligne(cl[j].fd,buf,sizeof buf);
                if(n<=0){ close(cl[j].fd); cl[j].alive=0; continue; }
                if(strncmp(buf,MSG_MOVE,strlen(MSG_MOVE))==0){
                    char cb[16]=""; kv_get(buf,"card",cb,sizeof cb); int c=atoi(cb);
                    int idx=-1; for(int k=0;k<cl[j].mainj.nb;k++) if(cl[j].mainj.cartes[k]==c){idx=k;break;}
                    if(idx>=0){
                        for(int k=idx;k+1<cl[j].mainj.nb;k++){ cl[j].mainj.cartes[k]=cl[j].mainj.cartes[k+1]; }
                        cl[j].mainj.nb--;
                        played_id[nplayed]=j; played_card[nplayed]=c; nplayed++;
                        char ack[64]; build_line(ack,sizeof ack, MSG_ACK, "msg","move_ok", NULL,NULL, NULL,NULL);
                        ecrire_tout(cl[j].fd, ack, strlen(ack));
                        char det[64]; snprintf(det,sizeof det,"card=%d",c);
                        journal_ecrire(logf, now_ms(), "MOVE", cl[j].name, cl[j].team, det);
                    }
                }
            }
        }
        /* Auto-play retardataires */
        for (int j=0;j<NB_JOUEURS_MAX;j++) if (cl[j].alive){
            int found=0; for(int k=0;k<nplayed;k++) if(played_id[k]==j) {found=1; break;}
            if(!found && cl[j].mainj.nb>0){
                int idx=0; for(int k=1;k<cl[j].mainj.nb;k++) if(cl[j].mainj.cartes[k]<cl[j].mainj.cartes[idx]) idx=k;
                int c=cl[j].mainj.cartes[idx];
                for(int k=idx;k+1<cl[j].mainj.nb;k++){ cl[j].mainj.cartes[k]=cl[j].mainj.cartes[k+1]; }
                cl[j].mainj.nb--;
                played_id[nplayed]=j; played_card[nplayed]=c; nplayed++;
                char det[64]; snprintf(det,sizeof det,"auto_card=%d",c);
                journal_ecrire(logf, now_ms(),"AUTO", cl[j].name, cl[j].team, det);
            }
        }
        /* Tri par carte ascendante */
        for (int a=0;a<nplayed;a++) for (int b=a+1;b<nplayed;b++) if (played_card[b]<played_card[a]){
            int tc=played_card[a]; played_card[a]=played_card[b]; played_card[b]=tc;
            int ti=played_id[a];   played_id[a]=played_id[b];   played_id[b]=ti;
        }
        /* Résolution */
        for (int k=0;k<nplayed;k++){
            int j=played_id[k], c=played_card[k];
            int before = etat.scores[j];
            appliquer_pose(&etat.plateau, c, &etat.scores[j]);
            if (etat.scores[j]!=before){
                char det[64]; snprintf(det,sizeof det,"player=%s;score=%d", cl[j].name, etat.scores[j]);
                journal_ecrire(logf, now_ms(),"TAKE", cl[j].name, cl[j].team, det);
            }
        }
        /* RESULT */
        {
            char plays[256]=""; int pp=0;
            for (int k=0;k<nplayed;k++){
                int j=played_id[k], c=played_card[k];
                pp += snprintf(plays+pp, sizeof plays-pp, "%s%d:%d",(k? ",": ""), j, c);
            }
            Plateau ptmp = etat.plateau; int scores_tmp[NB_JOUEURS_MAX]; for (int z=0; z<NB_JOUEURS_MAX; ++z) scores_tmp[z]=0;
            char taken[256]=""; int tp=0;
            for (int k=0;k<nplayed;k++){
                int j=played_id[k], c=played_card[k];
                int before = scores_tmp[j];
                appliquer_pose(&ptmp, c, &scores_tmp[j]);
                if (scores_tmp[j] > before) {
                    int gained = scores_tmp[j] - before;
                    tp += snprintf(taken+tp, sizeof taken-tp, "%sJ%d:+%d",(tp? ",": ""), j, gained);
                }
            }
            char resline[640];
            build_line(resline, sizeof resline, MSG_RESULT,"plays", plays, "taken", (tp? taken : "none"),NULL, NULL);
            for (int j=0;j<NB_JOUEURS_MAX;j++) if (cl[j].alive) ecrire_tout(cl[j].fd, resline, strlen(resline));
        }
        /* SCORES */
        char sbody[256]=""; int sp=0;
        for (int j=0;j<NB_JOUEURS_MAX;j++) if (cl[j].alive)
            sp+=snprintf(sbody+sp,sizeof sbody-sp,"%s:%d ",cl[j].name, etat.scores[j]);
        char sline[320]; build_line(sline,sizeof sline, MSG_SCORES, "val", sbody, NULL,NULL, NULL,NULL);
        for (int j=0;j<NB_JOUEURS_MAX;j++) if (cl[j].alive) ecrire_tout(cl[j].fd, sline, strlen(sline));
    }
    { char end[64]; build_line(end,sizeof end, MSG_END, "reason","done", NULL,NULL, NULL,NULL);
      for (int j=0;j<NB_JOUEURS_MAX;j++) if (cl[j].alive) ecrire_tout(cl[j].fd, end, strlen(end)); }

end:
    for (int j=0;j<NB_JOUEURS_MAX;j++) if (cl[j].alive) close(cl[j].fd);
    close(srv); unlink(sock); journal_fermer(logf);
    return 0;
}
