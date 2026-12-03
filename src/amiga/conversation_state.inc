/* Bounded account-separated reading state and optional private text snapshots. */
typedef struct {char key[512],anchor[96],thread[96];int line,follow,thread_offset; } ReadingState;
static ReadingState reading_states[64];static int reading_next;
static char history_path[512];
static int conversation_key(int slot,const char *rid,char *out,int size)
{
    const ServerPrefs *p=&G.prefs.servers[slot];const char *uid=slot==G.active_server?G.presence_user_id:G.servers[slot].presence_user_id;
    if(!*uid)uid=G.multi?p->user_id:G.prefs.user_id;
    if(!rid || !*rid || !*uid)return 0;
    return snprintf(out,size,"%s\n%s\n%s",G.multi?p->url:G.prefs.server,uid,rid)<size;
}
static ReadingState *reading_state(int create)
{
    char key[512];int i;if(!conversation_key(G.active_server,G.cur_rid,key,sizeof(key)))return NULL;
    for(i=0;i<64;i++)if(!strcmp(reading_states[i].key,key))return &reading_states[i];
    if(!create)return NULL;
    i=reading_next++%64;memset(&reading_states[i],0,sizeof(reading_states[i]));ar_strlcpy(reading_states[i].key,key,sizeof(reading_states[i].key));return &reading_states[i];
}
static void reading_remember(void)
{
    ReadingState *r;int row=G.chat.top,first,m;
    if(G.server_view || G.loading_rid[0] || !(r=reading_state(1)))return;
    r->follow=G.chat.follow;r->anchor[0]=0;
    if(row<0 || row>=G.chat.n)return;
    m=G.chat.v[row].msg_index;if(m<0 || m>=G.msgs.count)return;
    first=row;while(first>0 && G.chat.v[first-1].msg_index==m)first--;
    ar_strlcpy(r->anchor,G.msgs.items[m].id,sizeof(r->anchor));r->line=row-first;
}
static int reading_restore(void)
{
    ReadingState *r=reading_state(0);int i;if(!r || r->follow || !r->anchor[0])return 0;
    for(i=0;i<G.msgs.count;i++)if(!strcmp(G.msgs.items[i].id,r->anchor)){ar_strlcpy(G.anchor_id,r->anchor,sizeof(G.anchor_id));G.anchor_line=r->line;G.anchor_semantic=0;return 1;}
    return 0;
}
static int history_enabled(void){return !strcmp(prefs_extra(&G.prefs,"workspace.history","0"),"1");}
static int history_location(void){return prefs_resource_path(&G.prefs,"PROGDIR:AmiRocket.drafts-history",history_path,sizeof(history_path))==0;}
static int history_expiry_days(void)
{
    const char *days=prefs_extra(&G.prefs,"workspace.history_days","30");
    return !strcmp(days,"0")?0:!strcmp(days,"7")?7:!strcmp(days,"90")?90:30;
}
/* Caller holds prefs_lock; replace one complete private store transactionally. */
static int history_write_locked(const ArDrafts *store)
{
    Buf encoded;char temp[540],backup[540];BPTR file=0,lock;int old=0,rc=-1;buf_init(&encoded);
    if(drafts_encode(store,&encoded)<0)goto done;
    snprintf(temp,sizeof(temp),"%s.new",history_path);snprintf(backup,sizeof(backup),"%s.bak",history_path);
    file=Open(temp,MODE_NEWFILE);if(!file)goto done;
    {LONG written=Write(file,encoded.data,encoded.len),closed=Close(file);file=0;if(written!=(LONG)encoded.len || !closed){DeleteFile(temp);goto done;}}
    lock=Lock(history_path,ACCESS_READ);if(lock){UnLock(lock);old=1;DeleteFile(backup);if(!Rename(history_path,backup)){DeleteFile(temp);goto done;}}
    if(!Rename(temp,history_path)){if(old)Rename(backup,history_path);DeleteFile(temp);goto done;}
    if(!DeleteFile(backup) && IoErr()!=ERROR_OBJECT_NOT_FOUND)goto done;
    rc=0;
done:if(file)Close(file);buf_free(&encoded);return rc;
}
static ArDrafts *history_store(void)
{
    ArDrafts *store=ar_calloc(1,sizeof(*store));const char *saved=draft_path;int rc;
    if(!store || !history_location()){ar_free(store);return NULL;}
    draft_path=history_path;if(prefs_lock()<0){draft_path=saved;ar_free(store);return NULL;}rc=draft_read(store);
    if(rc>=0){int i,changed=0;for(i=0;i<AR_DRAFT_COUNT;i++)if(store->entries[i].key && history_expired(store->entries[i].text,strlen(store->entries[i].text),amiga_local_ms(),history_expiry_days())){char key[512];ar_strlcpy(key,store->entries[i].key,sizeof(key));drafts_set(store,key,"",0);changed=1;}
        if(changed && history_write_locked(store)<0)set_status("Expired history hidden; cleanup could not be saved. Check disk permissions.");}
    prefs_unlock();draft_path=saved;
    if(rc<0){drafts_free(store);ar_free(store);return NULL;}return store;
}
static void history_snapshot(void)
{
    Buf data;ArDrafts *store;char key[512];const char *saved;
    if(!history_enabled() || G.offline_view || G.server_view || G.loading_rid[0] || !G.msgs.count || !conversation_key(G.active_server,G.cur_rid,key,sizeof(key)))return;
    store=history_store();if(!store)return;buf_init(&data);
    {const RcRoom *room=find_room(G.cur_rid);if(history_encode_at(&G.msgs,room && room->name?room->name:G.cur_rid,amiga_local_ms(),&data)<0){buf_free(&data);drafts_free(store);ar_free(store);return;}}
    {const ArDraft *old=drafts_get(store,key);if(!old || strcmp(old->text,buf_str(&data))){
        saved=draft_path;draft_path=history_path;
        if(drafts_set(store,key,buf_str(&data),0)<0 && store->entries[0].key)draft_write_key(store->entries[0].key,"",0);
        if(!data.oom)draft_write_key(key,buf_str(&data),0);
        draft_path=saved;
    }}buf_free(&data);drafts_free(store);ar_free(store);
}
static int history_load(void)
{
    ArDrafts *store;const ArDraft *entry;char key[512];RcMsgList result;
    if(!history_enabled() || G.msgs.count || !conversation_key(G.active_server,G.cur_rid,key,sizeof(key)))return 0;
    store=history_store();if(!store)return 0;entry=drafts_get(store,key);rc_msglist_init(&result);
    if(entry)history_decode(entry->text,strlen(entry->text),G.cur_rid,&result);
    drafts_free(store);ar_free(store);
    if(!result.count){rc_msglist_free(&result);return 0;}rc_msglist_free(&G.msgs);G.msgs=result;G.offline_view=1;send_state_refresh();msgs_rebuild(1);set_status("Saved text history - read only, may be outdated; reconnect to refresh");return 1;
}
static int history_open_snapshot(const char *rid)
{
    if(!rid || !*rid || !draft_bind(rid))return 0;
    reading_remember();history_snapshot();rc_msglist_free(&G.msgs);G.loading_rid[0]=0;G.server_view=0;G.offline_view=0;G.copy_chat=0;
    ar_strlcpy(G.cur_rid,rid,sizeof(G.cur_rid));
    if(!history_load()){G.offline_view=1;msgs_rebuild(1);set_status("Saved snapshot unavailable or expired; this view remains read only");}
    update_title();mark_dirty(DIRTY_HEADER|DIRTY_CHAT);send_state_refresh();return 1;
}
static void history_clear(void)
{
    char backup[540];int ok=1,i;const char *suffix[]={"",".bak",".new"};
    if(!history_location() || prefs_lock()<0){set_status("Could not lock saved history");return;}
    for(i=0;i<3;i++){snprintf(backup,sizeof(backup),"%s%s",history_path,suffix[i]);if(!DeleteFile(backup) && IoErr()!=ERROR_OBJECT_NOT_FOUND)ok=0;}
    prefs_unlock();
    if(G.offline_view){rc_msglist_free(&G.msgs);G.offline_view=0;send_state_refresh();msgs_rebuild(1);}
    set_status(ok?"Saved text history removed":"Some saved-history files could not be removed; check disk permissions");
}
static int history_delete_key(const char *key)
{
    ArDrafts *store;const char *saved=draft_path;int rc=-1;
    if(!history_location() || prefs_lock()<0)return -1;
    store=ar_calloc(1,sizeof(*store));draft_path=history_path;
    if(store && draft_read(store)>=0 && drafts_set(store,key,"",0)==0)rc=history_write_locked(store);
    draft_path=saved;if(store){drafts_free(store);ar_free(store);}prefs_unlock();return rc;
}
static long history_disk_usage(void)
{
    char path[540];int i;long bytes=0;
    for(i=0;i<3;i++){BPTR lock;struct FileInfoBlock *info;snprintf(path,sizeof(path),"%s%s",history_path,i==0?"":i==1?".bak":".new");lock=Lock(path,ACCESS_READ);if(!lock)continue;info=AllocDosObject(DOS_FIB,NULL);if(info){if(Examine(lock,info) && info->fib_DirEntryType<0)bytes+=info->fib_Size;FreeDosObject(DOS_FIB,info);}UnLock(lock);}
    return bytes;
}
static void room_option_key(int slot,const char *rid,const char *option,char key[80])
{
    char account[512];ULONG h=2166136261UL;const unsigned char *s;
    if(!conversation_key(slot,rid,account,sizeof(account)))account[0]=0;
    for(s=(unsigned char *)account;*s;s++)h=(h^*s)*16777619UL;
    snprintf(key,80,"workspace.room.%08lx.%s",(unsigned long)h,option);
}
static int notification_paused(void)
{return atoll(prefs_extra(&G.prefs,"workspace.notifications_until","0"))>amiga_local_ms();}
static int room_alert_blocked(int slot,const char *rid)
{
    char key[80];room_option_key(slot,rid,"mute",key);if(!strcmp(prefs_extra(&G.prefs,key,"0"),"1"))return 1;
    room_option_key(slot,rid,"snooze",key);return atoll(prefs_extra(&G.prefs,key,"0"))>amiga_local_ms();
}
static void copy_code_blocks(void)
{
    int i;Buf out,latin;buf_init(&out);buf_init(&latin);
    for(i=0;i<G.msgs.count;i++)if(!strcmp(G.msgs.items[i].id,G.copy_id)){
        const char *s=G.msgs.items[i].text?G.msgs.items[i].text:"",*line=s;int fenced=0;
        while(*line){const char *end=strchr(line,'\n');size_t n=end?(size_t)(end-line):strlen(line);
            if(n>=3 && !strncmp(line,"```",3)){if(fenced && out.len)buf_putc(&out,'\n');fenced=!fenced;}
            else if(fenced){buf_append(&out,line,n);if(end)buf_putc(&out,'\n');}
            if(!end)break;
            line=end+1;
        }break;
    }
    utf8_to_latin1(&latin,buf_str(&out),0);
    if(out.len && !latin.oom && clipboard_write(buf_str(&latin)))set_status("Code copied with original tabs and spaces");else set_status("Select a message containing fenced code first");
    buf_free(&out);buf_free(&latin);
}
