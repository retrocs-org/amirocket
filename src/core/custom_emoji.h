/* Bounded workspace-specific emoji catalogue. No image bytes or credentials. */
#ifndef AR_CUSTOM_EMOJI_H
#define AR_CUSTOM_EMOJI_H
#include "buf.h"
#define CUSTOM_EMOJI_MAX 8192
#define CUSTOM_EMOJI_BASE 8192
#define CUSTOM_EMOJI_JSON_MAX (1024UL*1024)
typedef struct { char name[64],extension[8],stamp[40],aliases[256]; } CustomEmoji;
typedef struct { CustomEmoji *items; int count; } CustomEmojiList;
void custom_emoji_free(CustomEmojiList *list);
int custom_emoji_parse(CustomEmojiList *list,const char *json,size_t length);
int custom_emoji_find(const CustomEmojiList *list,const char *code,size_t length);
int custom_emoji_path(const CustomEmoji *emoji,Buf *path);
#endif
