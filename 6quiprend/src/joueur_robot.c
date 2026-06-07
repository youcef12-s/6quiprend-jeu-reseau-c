#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "io_unix.h"
#include "messages.h"
#include "commun.h"

static int hand[NB_CARTES_MAIN]; int hand_n=0;

static void parse_hand(const char* line){
    char cards[512]="";
    if (kv_get(line,"cards",cards,sizeof cards)>0){
        hand_n=0; char* p=cards;
        while (*p && hand_n<NB_CARTES_MAIN){
            int v=atoi(p); hand[hand_n++]=v;
            char* c=strchr(p,','); if(!c) break; p=c+1;
        }
    }
}
static int idx_min(){ if(hand_n<=0) return -1; int i0=0; for(int i=1;i<hand_n;i++) if(hand[i]<hand[i0]) i0=i; return i0; }

int main(int argc,char** argv){
    if (argc<3){ fprintf(stderr,"Usage: %s <socket_path> <name>\n", argv[0]); return 1; }
    int fd = connecter_client_unix(argv[1]); if(fd<0){perror("connect"); return 1;}
    char line[1024];
    { char join[256]; build_line(join,sizeof join, MSG_JOIN,"player",argv[2],"team","BOT",NULL,NULL); (void)write(fd,join,strlen(join)); }
    while (1){
        int n=lire_ligne(fd,line,sizeof line); if(n<=0) break;
        if (!strncmp(line,MSG_HAND,strlen(MSG_HAND))) { parse_hand(line); }
        else if (!strncmp(line,MSG_YOUR,strlen(MSG_YOUR))) {
            int im = idx_min();
            if (im>=0){
                int c = hand[im];
                for (int i=im;i+1<hand_n;i++) hand[i]=hand[i+1];
                hand_n--;
                char mv[64], cb[16]; snprintf(cb,sizeof cb,"%d",c);
                build_line(mv,sizeof mv, MSG_MOVE,"card",cb,NULL,NULL,NULL,NULL);
                (void)write(fd,mv,strlen(mv));
            }
        } else if (!strncmp(line,MSG_END,strlen(MSG_END))) break;
    }
    close(fd); return 0;
}
