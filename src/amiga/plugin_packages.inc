/* Import data/metadata without LoadSeg. Enabling remains a separate choice. */
static int package_copy_file(const char *source,const char *destination,ULONG limit)
{
    BPTR input,output,lock;char bytes[4096],temporary[560],backup[560];LONG n;ULONG total=0;int ok=1,old=0;
    if(!ar_strcasecmp(source,destination))return 1;
    snprintf(temporary,sizeof(temporary),"%s.new",destination);snprintf(backup,sizeof(backup),"%s.old",destination);
    lock=Lock(temporary,ACCESS_READ);if(lock){UnLock(lock);return 0;}lock=Lock(backup,ACCESS_READ);if(lock){UnLock(lock);return 0;}
    input=Open(source,MODE_OLDFILE);if(!input)return 0;output=Open(temporary,MODE_NEWFILE);if(!output){Close(input);return 0;}
    while((n=Read(input,bytes,sizeof(bytes)))>0){total+=n;if(total>limit||Write(output,bytes,n)!=n){ok=0;break;}}
    if(n<0||!total)ok=0;
    Close(input);if(!Close(output))ok=0;if(!ok){DeleteFile(temporary);return 0;}
    lock=Lock(destination,ACCESS_READ);if(lock){UnLock(lock);old=1;if(!Rename(destination,backup)){DeleteFile(temporary);return 0;}}
    if(!Rename(temporary,destination)){if(old)Rename(backup,destination);DeleteFile(temporary);return 0;}
    if(old)DeleteFile(backup);
    return 1;
}
static int plugin_package_id(const char *path,char id[32])
{
    BPTR file;char metadata[560],data[1025],*line;LONG n;unsigned char header[4];const char *base=(const char *)FilePart(path),*extension=strrchr(base,'.');size_t length;int i;
    if(!extension||ar_strcasecmp(extension,".arp"))return 0;
    length=extension-base;if(!length||length>31)return 0;memcpy(id,base,length);id[length]=0;
    snprintf(metadata,sizeof(metadata),"%s.meta",path);file=Open(metadata,MODE_OLDFILE);if(!file)return 0;n=Read(file,data,sizeof(data));Close(file);if(n<=0||n>1024||memchr(data,0,n))return 0;data[n]=0;
    line=data;while(line&&*line){char *next=strchr(line,'\n');if(next)*next++=0;if(!strncmp(line,"id=",3)){char *value=ar_trim(line+3);if(strlen(value)>31)return 0;ar_strlcpy(id,value,32);}line=next;}
    for(i=0;id[i];i++)if(!((id[i]>='a'&&id[i]<='z')||(id[i]>='0'&&id[i]<='9')||id[i]=='_'))return 0;
    file=Open(path,MODE_OLDFILE);if(!file)return 0;n=Read(file,header,4);Close(file);
    return n==4&&header[0]==0&&header[1]==0&&header[2]==3&&header[3]==0xf3;
}
static ULONG package_serial;
static int plugin_package_install(const char *source,const char *data_dir,char id[32],char destination[512])
{
    char folder[512],unique[96],target[512],meta_source[560],meta_target[560];BPTR lock;int tries;
    if(!plugin_package_id(source,id))return 0;
    ar_strlcpy(folder,data_dir,512);if(!AddPart(folder,"Plugins",512))return 0;lock=CreateDir(folder);if(lock)UnLock(lock);
    for(tries=0;tries<16;tries++){snprintf(unique,sizeof(unique),"%s-import-%lx-%lu",id,(unsigned long)FindTask(NULL),(unsigned long)++package_serial);ar_strlcpy(target,folder,sizeof(target));if(!AddPart(target,unique,sizeof(target)))return 0;lock=CreateDir(target);if(lock){UnLock(lock);break;}}
    if(tries==16)return 0;
    ar_strlcpy(destination,target,512);snprintf(unique,sizeof(unique),"%s.arp",id);if(!AddPart(destination,unique,512)){DeleteFile(target);return 0;}
    snprintf(meta_source,sizeof(meta_source),"%s.meta",source);snprintf(meta_target,sizeof(meta_target),"%s.meta",destination);
    if(!package_copy_file(source,destination,2UL*1024*1024)||!package_copy_file(meta_source,meta_target,1024)){DeleteFile(meta_target);DeleteFile(destination);DeleteFile(target);return 0;}
    return 1;
}
static void prefs_plugin_import(PrefsPanel *panel)
{
    char source[512],destination[512],id[32],key[80];int i;
    if(!prefs_pick_file(panel->win,0,"Import extracted plugin .arp (with .meta beside it)",NULL,source))return;
    if(!plugin_package_install(source,prefs_shared_dir(panel->plugin_draft),id,destination)){request("Import plugin","Choose a valid Amiga .arp module with its .arp.meta file beside it. Check the shared Plugins drawer is writable.");return;}
    snprintf(key,sizeof(key),"plugin.%s.path",id);if(prefs_set(panel->plugin_draft,key,destination)<0){request("Import plugin","Plugin copied, but configuration is full. Free an extension option and import again.");return;}
    snprintf(key,sizeof(key),"plugin.%s.enabled",id);prefs_set(panel->plugin_draft,key,"0");
    SetGadgetAttrs((struct Gadget *)panel->plugin_list,panel->win,NULL,LISTBROWSER_Labels,~0UL,TAG_END);free_list(&panel->catalog->nodes);catalog_scan(panel->catalog,panel->plugin_draft);catalog_rows(panel->catalog,panel->plugin_draft);
    panel->selected=0;for(i=0;i<panel->catalog->count;i++)if(!strcmp(panel->catalog->entry[i].id,id)){panel->selected=i;break;}
    SetGadgetAttrs((struct Gadget *)panel->plugin_list,panel->win,NULL,LISTBROWSER_Labels,(ULONG)&panel->catalog->nodes,LISTBROWSER_Selected,panel->selected,TAG_END);
    prefs_plugin_select(panel,panel->selected);request("Plugin imported","Imported disabled. Inspect its details, then enable it and choose Use or Save when ready.");
}
static void prefs_plugin_export(PrefsPanel *panel)
{
    PluginEntry *entry;char destination[512],name[64],source_meta[560],target_meta[560];if(!panel->catalog->count)return;entry=&panel->catalog->entry[panel->selected];snprintf(name,sizeof(name),"%s.arp",entry->id);
    if(!prefs_pick_file(panel->win,1,"Export plugin module and its metadata",name,destination))return;
    snprintf(source_meta,sizeof(source_meta),"%s.meta",entry->path);snprintf(target_meta,sizeof(target_meta),"%s.meta",destination);
    if(!package_copy_file(entry->path,destination,2UL*1024*1024)||!package_copy_file(source_meta,target_meta,1024))request("Export plugin","Could not export both the module and metadata. Check the destination drawer.");
}
