#include "theme_format.h"
#include "util.h"
#include <string.h>
#include <stdio.h>
const char *ar_theme_color_keys[AR_THEME_COLORS]={"background","text","shine","accent","shadow","accent_text","highlight","bar_background","bar_text","bar_trim","surface","dim_text","avatar_1","avatar_2","avatar_3","avatar_4"};
int ar_theme_id_valid(const char *id)
{int i;if(!id||!*id||strlen(id)>31)return 0;for(i=0;id[i];i++)if(!((id[i]>='a'&&id[i]<='z')||(id[i]>='0'&&id[i]<='9')||id[i]=='_'||id[i]=='-'))return 0;return 1;}
static int theme_error(char *out,size_t size,const char *message)
{if(out&&size)ar_strlcpy(out,message,size);return -1;}
static int theme_label(const char *text,size_t max)
{const unsigned char *p=(const unsigned char *)text;if(!*p||strlen(text)>=max)return 0;for(;*p;p++)if(*p<32||*p>126)return 0;return 1;}
int ar_theme_parse(ArThemeFile *out,const char *data,size_t length,char *error,size_t error_size)
{
    char copy[AR_THEME_FILE_MAX+1],*line;ArThemeFile draft;unsigned long seen=0;int first=1;
    if(!out||!data||!length||length>AR_THEME_FILE_MAX||memchr(data,0,length))return theme_error(error,error_size,"Theme file is empty, oversized or contains NUL bytes");
    memcpy(copy,data,length);copy[length]=0;memset(&draft,0,sizeof(draft));line=copy;
    while(line){char *next=strchr(line,'\n'),*key,*value;int index=-1,i;if(next)*next++=0;key=ar_trim(line);line=next;if(!*key||*key==';')continue;
        if(first){if(strcmp(key,"AmiRocket-Theme 1"))return theme_error(error,error_size,"Unsupported theme format; expected AmiRocket-Theme 1");first=0;continue;}
        value=strchr(key,'=');if(!value)return theme_error(error,error_size,"Expected key=value");*value++=0;key=ar_trim(key);value=ar_trim(value);
        if(!strcmp(key,"id"))index=16;else if(!strcmp(key,"name"))index=17;else if(!strcmp(key,"mode"))index=18;
        else for(i=0;i<AR_THEME_COLORS;i++)if(!strcmp(key,ar_theme_color_keys[i])){index=i;break;}
        if(index<0)return theme_error(error,error_size,"Unknown theme key");
        if(seen&(1UL<<index))return theme_error(error,error_size,"Duplicate theme key");
        seen|=1UL<<index;
        if(index==16){if(!ar_theme_id_valid(value))return theme_error(error,error_size,"Theme id must be 1-31 lowercase letters, digits, hyphens or underscores");ar_strlcpy(draft.id,value,sizeof(draft.id));}
        else if(index==17){if(!theme_label(value,sizeof(draft.name)))return theme_error(error,error_size,"Theme name must be 1-63 printable ASCII characters");ar_strlcpy(draft.name,value,sizeof(draft.name));}
        else if(index==18){if(strcmp(value,"system")&&strcmp(value,"palette"))return theme_error(error,error_size,"Mode must be system or palette");draft.system=!strcmp(value,"system");}
        else{unsigned long color=0;if(*value=='#')value++;if(strlen(value)!=6)return theme_error(error,error_size,"Colours must have six hexadecimal digits");for(i=0;i<6;i++){int digit=value[i];if(digit>='0'&&digit<='9')digit-='0';else if(digit>='a'&&digit<='f')digit=digit-'a'+10;else if(digit>='A'&&digit<='F')digit=digit-'A'+10;else return theme_error(error,error_size,"Invalid hexadecimal colour");color=(color<<4)|digit;}draft.rgb[index]=color;}
    }
    if(first||seen!=((1UL<<19)-1))return theme_error(error,error_size,"Theme must contain id, name, mode and all 16 colours");
    *out=draft;if(error&&error_size)*error=0;return 0;
}
int ar_theme_write(const ArThemeFile *theme,Buf *out)
{
    int i;if(!theme||!ar_theme_id_valid(theme->id)||!theme_label(theme->name,sizeof(theme->name)))return -1;
    buf_clear(out);buf_printf(out,"AmiRocket-Theme 1\nid=%s\nname=%s\nmode=%s\n",theme->id,theme->name,theme->system?"system":"palette");
    for(i=0;i<AR_THEME_COLORS;i++){if(theme->rgb[i]>0xffffffUL)return -1;buf_printf(out,"%s=#%06lX\n",ar_theme_color_keys[i],theme->rgb[i]);}return out->oom?-1:0;
}
