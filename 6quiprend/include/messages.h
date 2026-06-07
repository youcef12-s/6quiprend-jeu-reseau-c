#ifndef MESSAGES_H
#define MESSAGES_H
#include <stddef.h>

#define MSG_JOIN   "JOIN"
#define MSG_ACK    "ACK"
#define MSG_STATE  "STATE"
#define MSG_HAND   "HAND"
#define MSG_YOUR   "YOUR_TURN"
#define MSG_MOVE   "MOVE"
#define MSG_SCORES "SCORES"
#define MSG_RESULT "RESULT"
#define MSG_END    "END"
#define MSG_ERR    "ERR"
#define MSG_PING   "PING"
#define MSG_PONG   "PONG"

int build_line(char* buf, size_t n, const char* type,
               const char* k1, const char* v1,
               const char* k2, const char* v2,
               const char* k3, const char* v3);
int kv_get(const char* line, const char* key, char* out, size_t out_n);
#endif
