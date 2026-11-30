#ifndef AR_HISTORY_H
#define AR_HISTORY_H
#include "rc_api.h"
#define AR_HISTORY_MESSAGES 12
#define AR_HISTORY_BYTES 8000
#define AR_HISTORY_TEXT 1500
/* Private, text-only snapshots; decoding never transfers attachments or actions. */
ar_ms history_saved_at(const char *data,size_t length);
int history_expired(const char *data,size_t length,ar_ms now,int days);
int history_encode_at(const RcMsgList *messages,const char *name,ar_ms now,Buf *out);
int history_encode(const RcMsgList *messages,const char *name,Buf *out);
int history_decode(const char *data,size_t length,const char *rid,RcMsgList *out);
#endif
