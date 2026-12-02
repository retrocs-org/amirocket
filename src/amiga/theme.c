#include "theme.h"
#include "../core/util.h"

#include <intuition/screens.h>
#include <string.h>

/*
 * Extras: EXTRA1 = surface (selected room, pills), EXTRA2 = dim text
 * (times, topic), EXTRA3..6 = avatar colours.
 * Slot order: BG, TEXT, SHINE, FILL, SHADOW, FILLTEXT, HIGHLIGHT,
 *             BARBLOCK, BARDETAIL, BARTRIM, extras (6)
 * Catppuccin, Nord, Dracula, Gruvbox and Solarized values are the
 * projects' published palettes.
 */
#include "builtin_themes.inc"
#include <dos/dos.h>
#include <proto/dos.h>
#include <stdio.h>
#include <stdlib.h>
#define N_THEMES ((int)(sizeof(g_themes)/sizeof(g_themes[0])))
static struct {Theme theme;char id[32],name[64];} installed[AR_THEME_CATALOG_MAX];
static int installed_count;
static void theme_defaults(void)
{
    int i;installed_count=N_THEMES;memset(installed,0,sizeof(installed));
    for(i=0;i<N_THEMES;i++){ar_strlcpy(installed[i].id,g_themes[i].id,sizeof(installed[i].id));ar_strlcpy(installed[i].name,g_themes[i].name,sizeof(installed[i].name));installed[i].theme=g_themes[i];installed[i].theme.id=installed[i].id;installed[i].theme.name=installed[i].name;}
}
int theme_count(void){if(!installed_count)theme_defaults();return installed_count;}
const Theme *theme_get(int index){theme_count();return &installed[index>=0&&index<installed_count?index:0].theme;}
int theme_find(const char *id)
{int i;theme_count();for(i=0;id&&i<installed_count;i++)if(!ar_strcasecmp(installed[i].id,id))return i;return 0;}
int theme_builtin_id(const char *id)
{int i;for(i=0;i<N_THEMES;i++)if(!strcmp(g_themes[i].id,id))return 1;return 0;}
int theme_read_file(const char *path,ArThemeFile *out,char *error,size_t size)
{
    char data[AR_THEME_FILE_MAX+1];BPTR file=Open(path,MODE_OLDFILE);LONG n;
    if(!file){ar_strlcpy(error,"Could not open theme file",size);return -1;}n=Read(file,data,sizeof(data));Close(file);
    if(n<=0||n>AR_THEME_FILE_MAX){ar_strlcpy(error,"Theme file is empty, oversized or unreadable",size);return -1;}
    return ar_theme_parse(out,data,n,error,size);
}
void theme_catalog_load(const char *data_dir)
{
    BPTR lock;struct FileInfoBlock *fib;char folder[512],path[512],error[160];ArThemeFile file;
    theme_defaults();ar_strlcpy(folder,data_dir&&*data_dir?data_dir:"PROGDIR:",sizeof(folder));if(!AddPart(folder,"Themes",sizeof(folder)))return;
    lock=Lock(folder,ACCESS_READ);if(!lock)return;fib=AllocDosObject(DOS_FIB,NULL);
    if(fib&&Examine(lock,fib))while(ExNext(lock,fib)){
        int i;const char *ext=strrchr(fib->fib_FileName,'.');
        if(fib->fib_DirEntryType>=0||!ext||ar_strcasecmp(ext,".artheme"))continue;
        ar_strlcpy(path,folder,sizeof(path));if(!AddPart(path,fib->fib_FileName,sizeof(path))||theme_read_file(path,&file,error,sizeof(error)))continue;
        for(i=0;i<installed_count;i++)if(!strcmp(installed[i].id,file.id))break;
        if(i==installed_count){if(installed_count==AR_THEME_CATALOG_MAX)continue;installed_count++;}
        ar_strlcpy(installed[i].id,file.id,sizeof(installed[i].id));ar_strlcpy(installed[i].name,file.name,sizeof(installed[i].name));installed[i].theme.id=installed[i].id;installed[i].theme.name=installed[i].name;installed[i].theme.workbench=!strcmp(file.id,"workbench")?1:file.system;memcpy(installed[i].theme.rgb,file.rgb,sizeof(installed[i].theme.rgb));
    }
    if(fib)FreeDosObject(DOS_FIB,fib);
    UnLock(lock);
}
void theme_to_file(int index,ArThemeFile *out)
{
    const Theme *theme=theme_get(index);memset(out,0,sizeof(*out));ar_strlcpy(out->id,theme->id,sizeof(out->id));ar_strlcpy(out->name,theme->name,sizeof(out->name));out->system=theme->workbench;memcpy(out->rgb,theme->rgb,sizeof(out->rgb));
}
int theme_save_file(const char *path,const ArThemeFile *theme,char *error,size_t size)
{
    Buf text;BPTR file,lock;char temporary[560],backup[560];int had_old=0,ok;
    buf_init(&text);if(ar_theme_write(theme,&text)<0){buf_free(&text);ar_strlcpy(error,"Invalid theme fields",size);return -1;}
    if(strlen(path)>510){buf_free(&text);ar_strlcpy(error,"Theme destination path is too long",size);return -1;}
    snprintf(temporary,sizeof(temporary),"%s.new",path);snprintf(backup,sizeof(backup),"%s.old",path);
    lock=Lock(temporary,ACCESS_READ);if(lock){UnLock(lock);buf_free(&text);ar_strlcpy(error,"A pending theme save already exists",size);return -1;}
    file=Open(temporary,MODE_NEWFILE);ok=file&&Write(file,text.data,text.len)==(LONG)text.len;if(file&&!Close(file))ok=0;buf_free(&text);
    if(!ok){DeleteFile(temporary);ar_strlcpy(error,"Could not write theme",size);return -1;}
    lock=Lock(path,ACCESS_READ);if(lock){UnLock(lock);lock=Lock(backup,ACCESS_READ);if(lock){UnLock(lock);DeleteFile(temporary);ar_strlcpy(error,"A theme backup already exists",size);return -1;}had_old=1;if(!Rename(path,backup)){DeleteFile(temporary);ar_strlcpy(error,"Could not preserve previous theme",size);return -1;}}
    if(!Rename(temporary,path)){if(had_old)Rename(backup,path);DeleteFile(temporary);ar_strlcpy(error,"Could not finish saving theme",size);return -1;}
    if(had_old)DeleteFile(backup);
    if(error&&size)*error=0;
    return 0;
}
int theme_install_file(const ArThemeFile *file,const char *data_dir,char *error,size_t size)
{
    char folder[512],path[512],name[48];BPTR lock;
    if(theme_count()==AR_THEME_CATALOG_MAX&&!theme_find(file->id)){ar_strlcpy(error,"Theme catalogue is full",size);return -1;}
    if(theme_builtin_id(file->id)){ar_strlcpy(error,"Choose a new id; bundled theme ids are reserved",size);return -1;}
    ar_strlcpy(folder,data_dir&&*data_dir?data_dir:"PROGDIR:",sizeof(folder));lock=CreateDir(folder);if(lock)UnLock(lock);
    if(!AddPart(folder,"Themes",sizeof(folder))){ar_strlcpy(error,"Theme drawer path is too long",size);return -1;}
    lock=CreateDir(folder);if(lock)UnLock(lock);snprintf(name,sizeof(name),"%s.artheme",file->id);ar_strlcpy(path,folder,sizeof(path));if(!AddPart(path,name,sizeof(path))){ar_strlcpy(error,"Theme path is too long",size);return -1;}
    return theme_save_file(path,file,error,size);
}

const UWORD *theme_pens(void)
{
    static UWORD pens[NUMDRIPENS + 1];
    pens[DETAILPEN] = TC_BG;
    pens[BLOCKPEN] = TC_TEXT;
    pens[TEXTPEN] = TC_TEXT;
    pens[SHINEPEN] = TC_SHINE;
    pens[SHADOWPEN] = TC_SHADOW;
    pens[FILLPEN] = TC_FILL;
    pens[FILLTEXTPEN] = TC_FILLTEXT;
    pens[BACKGROUNDPEN] = TC_BG;
    pens[HIGHLIGHTTEXTPEN] = TC_HIGHLIGHT;
    pens[BARDETAILPEN] = TC_BARDETAIL;
    pens[BARBLOCKPEN] = TC_BARBLOCK;
    pens[BARTRIMPEN] = TC_BARTRIM;
    pens[BARCONTOURPEN] = TC_BARBLOCK;
    pens[NUMDRIPENS] = (UWORD)~0;
    return pens;
}

void theme_colors32(const Theme *t, ULONG *table)
{
    int i;

    table[0] = ((ULONG)TC_COUNT << 16) | 0;   /* count, first pen */
    for (i = 0; i < TC_COUNT; i++) {
        ULONG c = t->rgb[i];
        table[1 + i * 3 + 0] = ((c >> 16) & 0xFF) * 0x01010101UL;
        table[1 + i * 3 + 1] = ((c >> 8) & 0xFF) * 0x01010101UL;
        table[1 + i * 3 + 2] = (c & 0xFF) * 0x01010101UL;
    }
    table[1 + TC_COUNT * 3] = 0;
}
