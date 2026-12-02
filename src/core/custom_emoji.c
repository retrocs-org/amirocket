#include "custom_emoji.h"
#include "json.h"
#include "mem.h"
#include "util.h"
#include <string.h>
#include <stdio.h>
static int safe_name(const char *s)
{
    const unsigned char *p=(const unsigned char *)s;
    if(!*p)return 0;
    for(;*p;p++)if(!((*p>='a'&&*p<='z')||(*p>='A'&&*p<='Z')||(*p>='0'&&*p<='9')||*p=='_'||*p=='-'||*p=='+'))return 0;
    return 1;
}
void custom_emoji_free(CustomEmojiList *list){ar_free(list->items);list->items=NULL;list->count=0;}
int custom_emoji_parse(CustomEmojiList *list,const char *text,size_t length)
{
    JDoc d;CustomEmojiList next={0};int array,n,i;
    if(!text||length>CUSTOM_EMOJI_JSON_MAX||json_parse(&d,text,length)<0)return -1;
    array=json_get(&d,0,"emojis");if(json_type(&d,array)==JT_OBJECT)array=json_get(&d,array,"update");
    if(json_type(&d,array)!=JT_ARRAY){json_free(&d);return -1;}
    n=json_size(&d,array);if(n>CUSTOM_EMOJI_MAX){json_free(&d);return -1;}
    if(n){next.items=ar_calloc(n,sizeof(*next.items));if(!next.items){json_free(&d);return -1;}}
    for(i=0;i<n;i++){
        int item=json_at(&d,array,i),aliases,j,k,length;CustomEmoji e={{0}};char alias[64];
        length=json_str(&d,json_get(&d,item,"name"),e.name,sizeof(e.name));
        if(length<=0||length>=(int)sizeof(e.name)||(size_t)length!=strlen(e.name)||!safe_name(e.name))continue;
        length=json_str(&d,json_get(&d,item,"extension"),e.extension,sizeof(e.extension));
        if(length<=0||length>=(int)sizeof(e.extension)||(size_t)length!=strlen(e.extension))continue;
        if(strcmp(e.extension,"png")&&strcmp(e.extension,"gif")&&strcmp(e.extension,"jpg")&&strcmp(e.extension,"jpeg")&&strcmp(e.extension,"webp"))continue;
        json_str(&d,json_get(&d,item,"_updatedAt"),e.stamp,sizeof(e.stamp));
        if(!e.stamp[0]&&json_type(&d,json_get(&d,item,"_updatedAt"))==JT_OBJECT)snprintf(e.stamp,sizeof(e.stamp),"%lld",json_ll(&d,json_path(&d,item,"_updatedAt.$date"),0));
        for(k=0;k<next.count;k++)if(!strcmp(next.items[k].name,e.name))break;
        if(k<next.count)continue;
        aliases=json_get(&d,item,"aliases");
        for(j=0;j<json_size(&d,aliases)&&j<8;j++){
            length=json_str(&d,json_at(&d,aliases,j),alias,sizeof(alias));
            if(length>0&&length<(int)sizeof(alias)&&(size_t)length==strlen(alias)&&safe_name(alias)&&strlen(e.aliases)+strlen(alias)+2<sizeof(e.aliases)){
                if(e.aliases[0])strcat(e.aliases,"\n");
                strcat(e.aliases,alias);
            }
        }
        next.items[next.count++]=e;
    }
    json_free(&d);custom_emoji_free(list);*list=next;return 0;
}
int custom_emoji_find(const CustomEmojiList *list,const char *code,size_t length)
{
    int i;if(!list||!code||!length||length>=64)return -1;
    for(i=0;i<list->count;i++){
        const CustomEmoji *e=&list->items[i];const char *p=e->aliases;
        if(strlen(e->name)==length&&!memcmp(e->name,code,length))return i;
        while(*p){const char *end=strchr(p,'\n');size_t n=end?(size_t)(end-p):strlen(p);
            if(n==length&&!memcmp(p,code,n))return i;
            if(!end)break;
            p=end+1;}
    }
    return -1;
}
int custom_emoji_path(const CustomEmoji *e,Buf *path)
{
    if(!e||!safe_name(e->name)||!safe_name(e->extension))return -1;
    buf_clear(path);buf_puts(path,"/emoji-custom/");buf_puts(path,e->name);buf_putc(path,'.');buf_puts(path,e->extension);return path->oom?-1:0;
}
