#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "io_unix.h"
#include "messages.h"
#include "commun.h"

static int hand[NB_CARTES_MAIN];
static int hand_n = 0;
static int my_id = -1; 

/* ===================== Aide visuelle côté client ===================== */
static int tete_boeuf_local(int c){
    int t = 1;
    if (c % 10 == 0) t = 3;
    if (c % 5  == 0) t = 2;
    if (c % 11 == 0) t = 5;
    if (c == 55)     t = 7;
    return t;
}
static int penalite_ligne_strict(const int* row, int n){
    int s = 0;
    for (int i = 0; i < n; i++) s += tete_boeuf_local(row[i]);
    return s;
}

static void show_hand(const char* prefix){
    printf("%s", prefix ? prefix : "");
    printf("Main restante (%d): ", hand_n);
    for (int i=0;i<hand_n;i++) printf("%d%s", hand[i], (i+1<hand_n)?" ":"\n");
}

/* Parse robuste d'une chaîne board du type: |<l0>|<l1>|<l2>|<l3>|
   Chaque <lX> contient 0..5 entiers séparés par espaces. */
static void parse_board_string(const char* board, int out_rows[4][5], int out_counts[4]){
    for (int l=0; l<4; ++l){ out_counts[l] = 0; for(int c=0;c<5;c++) out_rows[l][c]=0; }
    if (!board) return;

    char buf[700];
    snprintf(buf, sizeof buf, "%s", board);

    char* p = buf;
    if (*p == '|') p++;  /* sauter le tout premier '|' éventuel */

    for (int l=0; l<4; l++){
        char* next = strchr(p, '|');        /* fin de la section de ligne */
        if (!next) next = p + strlen(p);   

        /* Copier le segment p..next-1  */
        int len = (int)(next - p);
        if (len > 0) {
            char seg[256];
            if (len >= (int)sizeof(seg)) len = (int)sizeof(seg)-1;
            memcpy(seg, p, len);
            seg[len] = '\0';

            /* Lire des entiers (max 5) séparés par espaces */
            char *tok = seg, *endptr = NULL;
            int count = 0;
            while (*tok && count < 5){
                while (*tok==' ' || *tok=='\t') tok++;
                if (!*tok) break;
                int val = (int)strtol(tok, &endptr, 10);
                if (endptr != tok){
                    out_rows[l][count++] = val;
                    tok = endptr;
                } else {
                    break;
                }
            }
            out_counts[l] = count;
        }

        if (*next == '|') p = next + 1;
        else break;
    }
}

static void print_board_table_with_penalty(const char* board){
    int rows[4][5]; int nb[4];
    parse_board_string(board, rows, nb);

    printf("\n=== PLATEAU ===\n");
    printf("      C1    C2    C3    C4    C5    |  Pénalité (têtes)\n");
    printf("    +-----+-----+-----+-----+-----+  -------------------\n");
    for (int l=0; l<4; l++){
        printf("L%-1d |", l+1);
        for (int c=0; c<5; c++){
            if (c < nb[l]) printf(" %3d |", rows[l][c]);
            else           printf("     |");
        }
        int pen = penalite_ligne_strict(rows[l], nb[l]);
        printf("  %3d\n", pen);
        printf("    +-----+-----+-----+-----+-----+\n");
    }
    printf("Rappel: une carte se pose après la PLUS GRANDE carte strictement inférieure de sa ligne.\n");
    printf("       À 5 cartes, la 6e fait 'prendre' la ligne (tu gagnes ses têtes).\n\n");
}
/* ===================================================================== */

static void parse_hand_msg(const char* line){
    char cards[512]="";
    if (kv_get(line,"cards",cards,sizeof cards) > 0){
        hand_n = 0;
        char* p = cards;
        while (*p && hand_n < NB_CARTES_MAIN){
            int v = atoi(p);
            hand[hand_n++] = v;
            char* c = strchr(p, ',');
            if (!c) break;
            p = c + 1;
        }
        show_hand("Votre main initiale: ");
    }
}

/* True si "taken" contient "J<my_id>:+N" et renvoie N via *out_pts */
static int i_took_from_taken_field(const char* taken, int* out_pts){
    if (!taken || my_id < 0) return 0;
    char needle[16];
    snprintf(needle, sizeof needle, "J%d:+", my_id);
    const char* p = strstr(taken, needle);
    if (!p) return 0;
    p += strlen(needle);
    int val = atoi(p);
    if (out_pts) *out_pts = val;
    return 1;
}

int main(int argc,char** argv){
    if (argc < 3){
        fprintf(stderr,"Usage: %s <socket_path> <name>\n", argv[0]);
        return 1;
    }

    int fd = connecter_client_unix(argv[1]);
    if (fd < 0){ perror("connect"); return 1; }

    /* JOIN */
    {
        char join[256];
        build_line(join, sizeof join, MSG_JOIN, "player", argv[2], "team", "H", NULL, NULL);
        (void)write(fd, join, strlen(join));
    }

    char line[1024];
    while (1){
        int n = lire_ligne(fd, line, sizeof line);
        if (n <= 0) break;

        if (!strncmp(line, MSG_ACK, strlen(MSG_ACK))){
            char msg[64] = "", idbuf[16]="";
            kv_get(line, "msg", msg, sizeof msg);
            kv_get(line, "id",  idbuf, sizeof idbuf);
            if (idbuf[0]) my_id = atoi(idbuf);

            if (!strcmp(msg, "welcome")){
                printf("Connecté: %s", line);
            } else if (!strcmp(msg, "move_ok")){
                printf("(Serveur) Coup reçu ✓  ");
                show_hand("");  /* réaffiche la main après avoir retiré la carte jouée */
            }
        }
        else if (!strncmp(line, MSG_HAND, strlen(MSG_HAND))){
            parse_hand_msg(line);
        }
        else if (!strncmp(line, MSG_STATE, strlen(MSG_STATE))){
            char b[600] = "";
            kv_get(line, "board", b, sizeof b);
            printf("[DEBUG] STATE brut: %s\n", b);
            print_board_table_with_penalty(b);
            show_hand("");  /* rappel de la main à chaque état */
        }
        else if (!strncmp(line, MSG_YOUR, strlen(MSG_YOUR))){
            printf("Votre tour — entrez une carte: ");
            fflush(stdout);

            char in[64];
            if (!fgets(in, sizeof in, stdin)) break;

            int c = atoi(in);
            int ok = 0, idx = -1;
            for (int i=0;i<hand_n;i++){
                if (hand[i] == c){ ok = 1; idx = i; break; }
            }
            if (!ok){
                printf("Carte absente de votre main.\n");
                show_hand("Rappel ");
                continue;
            }
            for (int i=idx;i+1<hand_n;i++) hand[i]=hand[i+1];
            hand_n--;

            char mv[64], cb[16];
            snprintf(cb, sizeof cb, "%d", c);
            build_line(mv, sizeof mv, MSG_MOVE, "card", cb, NULL, NULL, NULL, NULL);
            (void)write(fd, mv, strlen(mv));

            /* Feedback immédiat côté client */
            printf("→ Carte jouée localement: %d  |  ", c);
            show_hand("");
        }
        else if (!strncmp(line, MSG_RESULT, strlen(MSG_RESULT))){
            char plays[300] = "", taken[300] = "";
            kv_get(line, "plays",  plays,  sizeof plays);
            kv_get(line, "taken",  taken,  sizeof taken);
            printf("Cartes jouées: %s\n", plays);
            if (taken[0] && strcmp(taken,"none")==0){
                printf("Prises: none\n");
            } else {
                printf("Prises: %s\n", taken);
            }
            int pts=0;
            if (i_took_from_taken_field(taken, &pts)){
                printf("⚠️  Tu as PRIS une ligne : +%d têtes.\n", pts);
            }
            show_hand("");  /* rappel de la main après le résultat du tour */
        }
        else if (!strncmp(line, MSG_SCORES, strlen(MSG_SCORES))){
            char s[256] = "";
            kv_get(line, "val", s, sizeof s);
            printf("Scores: %s\n", s);
        }
        else if (!strncmp(line, MSG_END, strlen(MSG_END))){
            printf("Partie terminée.\n");
            break;
        }
    }

    close(fd);
    return 0;
}
