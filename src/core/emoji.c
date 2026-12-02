#include "emoji.h"
#include "util.h"

#include <string.h>

static const CustomEmojiList *custom;
void emoji_use_custom(const CustomEmojiList *list){custom=list;}
const CustomEmoji *emoji_custom_at(int index)
{index-=CUSTOM_EMOJI_BASE;return custom&&index>=0&&index<custom->count?&custom->items[index]:NULL;}
int emoji_resolve_code(const char *code,size_t length)
{int i=custom_emoji_find(custom,code,length);return i>=0?CUSTOM_EMOJI_BASE+i:emoji_by_code(code,length);}
const char *emoji_code(int index)
{const CustomEmoji *e=emoji_custom_at(index);return e?e->name:index>=0&&index<emoji_count?emoji_table[index].code:"";}
const char *emoji_completion_code(int index,const char *prefix)
{
    const char *code=emoji_code(index);unsigned int i;size_t length=strlen(prefix);
    if(!ar_strncasecmp(code,prefix,length))return code;
    for(i=0;i<emoji_alias_count;i++)if(emoji_aliases[i].idx==index&&!ar_strncasecmp(emoji_aliases[i].alias,prefix,length))return emoji_aliases[i].alias;
    return code;
}
const char *emoji_fallback(int index)
{const CustomEmoji *e=emoji_custom_at(index);return e?e->name:index>=0&&index<emoji_count?emoji_table[index].fallback:"?";}
/* A standard name may be shadowed by a workspace custom emoji. */
const char *emoji_insert_code(int index)
{
    const char *code=emoji_code(index);unsigned int i;
    if(*code&&emoji_resolve_code(code,strlen(code))==index)return code;
    for(i=0;i<emoji_alias_count;i++)if(emoji_aliases[i].idx==index&&emoji_resolve_code(emoji_aliases[i].alias,strlen(emoji_aliases[i].alias))==index)return emoji_aliases[i].alias;
    return NULL;
}
static int emoji_contains(const char *name,const char *query)
{
    size_t n=strlen(query),i;if(!n)return 1;
    for(;*name;name++){
        for(i=0;i<n&&name[i];i++){unsigned char a=name[i],b=query[i];if(a>='A'&&a<='Z')a+=32;if(b>='A'&&b<='Z')b+=32;if(a=='-'||a==' ')a='_';if(b=='-'||b==' ')b='_';if(a!=b)break;}
        if(i==n)return 1;
    }
    return 0;
}
int emoji_search(const char *query,int group,int offset,int *out,int max,int *total)
{
    unsigned char match[1024]={0};char q[96];int i,n=0,found=0;unsigned int a;size_t length;
    if(total)*total=0;
    if(group<0||group>10||offset<0||max<0||(!out&&max))return 0;
    ar_strlcpy(q,query?query:"",sizeof(q));length=strlen(q);
    if(length&&q[length-1]==':')q[--length]=0;
    if(q[0]==':')memmove(q,q+1,strlen(q));
    for(i=0;q[i];i++)if(q[i]==' '||q[i]=='-')q[i]='_';
    for(i=0;i<emoji_count;i++)if(emoji_contains(emoji_table[i].code,q))match[i/8]|=1<<(i&7);
    for(a=0;a<emoji_alias_count;a++)if(emoji_contains(emoji_aliases[a].alias,q)){i=emoji_aliases[a].idx;match[i/8]|=1<<(i&7);}
    for(i=0;i<emoji_count;i++)if(group!=10&&(!group||emoji_groups[i]==group)&&(match[i/8]&(1<<(i&7)))&&emoji_insert_code(i)){
        if(found++>=offset&&n<max)out[n++]=i;
    }
    if(custom&&(group==0||group==10))for(i=0;i<custom->count;i++){
        const CustomEmoji *entry=&custom->items[i];int yes=emoji_contains(entry->name,q)||emoji_contains(entry->aliases,q);
        /* Custom names may contain hyphens; preserve literal query too. */
        if(!yes&&query&&*query)yes=emoji_contains(entry->name,query)||emoji_contains(entry->aliases,query);
        if(yes){if(found++>=offset&&n<max)out[n++]=CUSTOM_EMOJI_BASE+i;}
    }
    if(total)*total=found;
    return n;
}
int emoji_by_cp(unsigned long cp)
{
    int i;
    if(!cp)return -1;
    for (i = 0; i < emoji_count; i++)
        if (emoji_table[i].cp == cp)
            return i;
    return -1;
}

int emoji_by_code(const char *code, size_t len)
{
    { unsigned int lo=0,hi=emoji_alias_count;
      while(lo<hi) { unsigned int mid=lo+(hi-lo)/2;const char *a=emoji_aliases[mid].alias;
        int cmp=strncmp(code,a,len);if(!cmp)cmp=a[len]? -1:0;
        if(!cmp)return emoji_aliases[mid].idx;
        if(cmp<0)hi=mid;else lo=mid+1;
      }
    }
    return -1;
}

int emoji_complete(const char *prefix, int *out, int max)
{
    size_t pl = strlen(prefix);
    int i, j, n = 0;

    for (i = 0; i < emoji_count && n < max; i++)
        if (!ar_strncasecmp(emoji_table[i].code, prefix, pl))
            out[n++] = i;
    for (i = 0; emoji_aliases[i].alias && n < max; i++) {
        int dup = 0;
        if (ar_strncasecmp(emoji_aliases[i].alias, prefix, pl))
            continue;
        for (j = 0; j < n; j++)
            if (out[j] == emoji_aliases[i].idx)
                dup = 1;
        if (!dup)
            out[n++] = emoji_aliases[i].idx;
    }
    if(custom)for(i=0;i<custom->count&&n<max;i++) {
        const CustomEmoji *e=&custom->items[i];const char *a=e->aliases;int match=!ar_strncasecmp(e->name,prefix,pl);
        while(!match&&*a){const char *end=strchr(a,'\n');size_t len=end?(size_t)(end-a):strlen(a);if(pl<=len&&!ar_strncasecmp(a,prefix,pl))match=1;if(!end)break;a=end+1;}
        if(match)out[n++]=CUSTOM_EMOJI_BASE+i;
    }
    return n;
}

int emoji_match_utf8(const char *text,size_t *used)
{
    unsigned int node=0;size_t n=0;int found=-1;*used=0;
    while(text[n] && n<128) {
        const EmojiTrieNode *p=&emoji_nodes[node];
        unsigned int lo=p->first,hi=lo+p->count;unsigned char byte=(unsigned char)text[n];
        while(lo<hi){unsigned int mid=lo+(hi-lo)/2;if(emoji_edges[mid].byte<byte)lo=mid+1;else hi=mid;}
        if(lo>=p->first+p->count||emoji_edges[lo].byte!=byte)break;
        node=emoji_edges[lo].child;n++;
        if(emoji_nodes[node].value>=0){found=emoji_nodes[node].value;*used=n;}
    }
    return found;
}
void emoji_put_mark(Buf *out,int index)
{
    if(index<0||index>=16384||(index>=emoji_count&&!emoji_custom_at(index)))return;
    buf_putc(out,EMOJI_MARK);buf_putc(out,(char)(EMOJI_BASE+(index>>7)));
    buf_putc(out,(char)(EMOJI_BASE+(index&127)));
}
int emoji_mark_index(const char *text,size_t length)
{
    int idx;if(length<EMOJI_MARK_SIZE||(unsigned char)text[0]!=EMOJI_MARK||
       (unsigned char)text[1]<EMOJI_BASE||(unsigned char)text[2]<EMOJI_BASE)return -1;
    idx=(((unsigned char)text[1]-EMOJI_BASE)<<7)+((unsigned char)text[2]-EMOJI_BASE);
    return idx<emoji_count||emoji_custom_at(idx)?idx:-1;
}
