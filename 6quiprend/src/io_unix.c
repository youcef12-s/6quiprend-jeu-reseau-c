#include "io_unix.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>

static int set_cloexec(int fd){
    int f=fcntl(fd,F_GETFD,0);
    if (f==-1) return -1;
    return fcntl(fd, F_SETFD, f|FD_CLOEXEC);
}
int creer_socket_serveur_unix(const char* path){
    int fd = socket(AF_UNIX,SOCK_STREAM,0);
    if (fd<0) return -1;
    struct sockaddr_un a; memset(&a,0,sizeof a);
    a.sun_family = AF_UNIX;
    unlink(path);
    strncpy(a.sun_path, path, sizeof a.sun_path-1);
    if (bind(fd,(struct sockaddr*)&a,sizeof a)<0){ close(fd); return -1; }
    if (listen(fd,32)<0){ close(fd); return -1; }
    set_cloexec(fd);
    return fd;
}
int accepter_client(int s){
    int c = accept(s,NULL,NULL);
    if (c<0) return -1;
    set_cloexec(c);
    return c;
}
int connecter_client_unix(const char* path){
    int fd = socket(AF_UNIX,SOCK_STREAM,0);
    if (fd<0) return -1;
    struct sockaddr_un a; memset(&a,0,sizeof a);
    a.sun_family = AF_UNIX;
    strncpy(a.sun_path, path, sizeof a.sun_path-1);
    if (connect(fd,(struct sockaddr*)&a,sizeof a)<0){ close(fd); return -1; }
    set_cloexec(fd);
    return fd;
}
int ecrire_tout(int fd,const void* buf,size_t n){
    const char* p=(const char*)buf; size_t l=n;
    while (l>0){
        ssize_t w = write(fd,p,l);
        if (w<0){ if (errno==EINTR) continue; return -1; }
        p+=w; l-=w;
    }
    return 0;
}
int lire_ligne(int fd,char* buf,size_t n){
    size_t pos=0;
    while (1){
        char c; ssize_t r=read(fd,&c,1);
        if (r==0) return 0;
        if (r<0){ if (errno==EINTR) continue; return -1; }
        if (pos+1>=n) return -2;
        buf[pos++]=c;
        if (c=='\n'){ buf[pos]='\0'; return (int)pos; }
    }
}
