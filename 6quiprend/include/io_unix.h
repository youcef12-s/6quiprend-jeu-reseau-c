#ifndef IO_UNIX_H
#define IO_UNIX_H
#include <stddef.h>
int creer_socket_serveur_unix(const char* path);
int accepter_client(int fd_serveur);
int connecter_client_unix(const char* path);
int ecrire_tout(int fd, const void* buf, size_t n);
int lire_ligne(int fd, char* buf, size_t n);
#endif
