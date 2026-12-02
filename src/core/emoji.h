/*
 * AmiRocket - emoji table shared by text conversion, markup and the
 * Amiga's pixel-art emoji images (same index everywhere).
 *
 * In ISO-8859-1 display text an emoji is encoded as three bytes,
 * EMOJI_MARK followed by two high-bit bytes (14-bit index).
 */
#ifndef AR_EMOJI_H
#define AR_EMOJI_H

#include <stddef.h>
#include "buf.h"
#include "custom_emoji.h"

#define EMOJI_MARK 0x01
#define EMOJI_BASE 0x80   /* index byte never looks like space or newline */

typedef struct {
    unsigned long cp;        /* Unicode code point */
    const char   *code;      /* shortcode without colons */
    const char   *fallback;  /* ASCII emoticon or readable shortcode */
    const char   *utf8;      /* Complete canonical Unicode sequence */
} EmojiInfo;

typedef struct {
    const char *alias;
    int         idx;
} EmojiAlias;

extern const EmojiInfo  emoji_table[];
extern const int        emoji_count;
extern const unsigned char emoji_groups[];
/* group 0=all, 1..9=Unicode categories, 10=workspace custom. */
int emoji_search(const char *query,int group,int offset,int *out,int max,int *total);
const char *emoji_insert_code(int index);
extern const EmojiAlias emoji_aliases[];
extern const unsigned int emoji_alias_count;
typedef struct { unsigned short first, count; short value; } EmojiTrieNode;
typedef struct { unsigned char byte; unsigned short child; } EmojiTrieEdge;
extern const EmojiTrieNode emoji_nodes[];
extern const EmojiTrieEdge emoji_edges[];
#define EMOJI_MARK_SIZE 3
int emoji_match_utf8(const char *text, size_t *used);
void emoji_put_mark(Buf *out, int index);
int emoji_mark_index(const char *text, size_t length);

void emoji_use_custom(const CustomEmojiList *list);
const CustomEmoji *emoji_custom_at(int index);
int emoji_resolve_code(const char *code,size_t length);
const char *emoji_code(int index);
const char *emoji_completion_code(int index,const char *prefix);
const char *emoji_fallback(int index);

int emoji_by_cp(unsigned long cp);                  /* index or -1 */
int emoji_by_code(const char *code, size_t len);    /* shortcode or alias, -1 */
/* Indices whose shortcode (or alias) starts with prefix; returns count. */
int emoji_complete(const char *prefix, int *out, int max);

#endif
