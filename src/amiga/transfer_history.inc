/* Private local metadata only: no attachment URLs, credentials or automatic retries. */
static const char *transfers_history_override;
static int transfers_history_path(char out[512])
{
    if(transfers_history_override){ar_strlcpy(out,transfers_history_override,512);return 1;}
    return G.running_client && prefs_resource_path(&G.prefs,"PROGDIR:AmiRocket.transfers",out,512)==0;
}
static int transfers_matches(const TransferJob *j);
static int transfer_history_transaction(const char *key,const char *text)
{
    char path[512],saved_history[512];const char *saved_draft=draft_path;ArDrafts *store;int rc=-1;
    if(!transfers_history_path(path))return 0;
    store=ar_calloc(1,sizeof(*store));if(!store)return -1;
    if(prefs_lock()<0){ar_free(store);return -1;}draft_path=path;
    if(draft_read(store)>=0){
        if(drafts_set(store,key,text,0)<0 && store->entries[0].key){char oldest[512];ar_strlcpy(oldest,store->entries[0].key,sizeof(oldest));drafts_set(store,oldest,"",0);}
        if(drafts_set(store,key,text,0)==0){ar_strlcpy(saved_history,history_path,sizeof(saved_history));ar_strlcpy(history_path,path,sizeof(history_path));rc=history_write_locked(store);ar_strlcpy(history_path,saved_history,sizeof(history_path));}}
    draft_path=saved_draft;prefs_unlock();drafts_free(store);ar_free(store);return rc;
}
static void transfer_history_save(TransferJob *j)
{
    char value[1700],path[512];ULONG hash=2166136261UL;const unsigned char *p;const char *server;
    if(j->kind!=NC_DOWNLOAD || j->preview || j->state<3 || !transfers_history_path(path) || !j->account[0])return;
    server=G.multi?G.prefs.servers[j->slot].url:G.prefs.server;
    if(strpbrk(server,"\r\n") || strpbrk(j->path,"\r\n") || strpbrk(j->account,"\r\n"))return;
    if(!j->history_key[0]){for(p=(const unsigned char *)server;*p;p++)hash=(hash^*p)*16777619UL;for(p=(const unsigned char *)j->account;*p;p++)hash=(hash^*p)*16777619UL;snprintf(j->history_key,sizeof(j->history_key),"transfer-%08lx-%lld-%lu",(unsigned long)hash,(long long)j->finished,(unsigned long)j->serial);}
    snprintf(value,sizeof(value),"1\n%s\n%s\n%d\n%d\n%lld\n%lld\n%s\n%s",server,j->account,j->state,j->image,(long long)j->finished,(long long)j->total,j->path,j->status);
    if(transfer_history_transaction(j->history_key,value)<0)set_status("Transfer finished; history could not be saved");
}
static void transfer_history_load(void)
{
    char path[512];const char *saved=draft_path;ArDrafts *store;int i;
    if(!transfers_history_path(path))return;
    store=ar_calloc(1,sizeof(*store));if(!store)return;if(prefs_lock()<0){ar_free(store);return;}
    draft_path=path;i=draft_read(store);draft_path=saved;prefs_unlock();if(i<0){drafts_free(store);ar_free(store);set_status("Transfer history unavailable; existing file retained");return;}
    for(i=0;i<AR_DRAFT_COUNT;i++)if(store->entries[i].key){char data[1700],*line[9],*cursor;int n,slot,k,state,found=-1;TransferJob *j=NULL;const ArDraft *d=&store->entries[i];
        if(strlen(d->text)>=sizeof(data))continue;
        strcpy(data,d->text);cursor=data;
        for(n=0;n<9;n++){line[n]=cursor;if(n==8)break;cursor=strchr(cursor,'\n');if(!cursor)break;*cursor++=0;}
        if(n!=8 || strcmp(line[0],"1"))continue;
        state=atoi(line[3]);if(state<3 || state>5 || !line[7][0] || strpbrk(line[7],"\r\n"))continue;
        for(slot=0;slot<(G.multi?PREFS_SERVERS_MAX:1);slot++){int s=G.multi?slot:G.active_server;const char *server=G.multi?G.prefs.servers[s].url:G.prefs.server;if(!strcmp(server,line[1]) && !strcmp(transfers_account(s),line[2])){found=s;break;}}
        if(found<0)continue;
        slot=found;
        for(k=0;k<TRANSFER_JOBS;k++)if(!strcmp(transfer_jobs[k].history_key,d->key))break;
        if(k<TRANSFER_JOBS)continue;
        for(k=0;k<TRANSFER_JOBS;k++)if(!transfer_jobs[k].state){j=&transfer_jobs[k];break;}
        if(!j)break;
        memset(j,0,sizeof(*j));j->state=state;j->kind=NC_DOWNLOAD;j->image=atoi(line[4])!=0;j->finished=atoll(line[5]);j->total=atoll(line[6]);j->serial=++transfers_serial;j->slot=slot;j->generation=G.servers[slot].generation;
        ar_strlcpy(j->history_key,d->key,sizeof(j->history_key));ar_strlcpy(j->account,line[2],sizeof(j->account));ar_strlcpy(j->path,line[7],sizeof(j->path));ar_strlcpy(j->status,line[8],sizeof(j->status));
        if(state!=3)ar_strlcpy(j->status,"Previous-session failure/cancellation; download again from the original message",sizeof(j->status));
        if(state==3 && image_file_size(j->path)<0)ar_strlcpy(j->status,"Completed earlier; saved file is no longer at this path",sizeof(j->status));
    }
    drafts_free(store);ar_free(store);
}
static void transfer_history_clear(void)
{
    int i;for(i=0;i<TRANSFER_JOBS;i++){TransferJob *j=&transfer_jobs[i];if(j->state!=3 || !transfers_matches(j))continue;
        if(j->history_key[0] && transfer_history_transaction(j->history_key,"")<0){set_status("Could not clear transfer history; record retained");continue;}memset(j,0,sizeof(*j));}
}
static int transfers_matches(const TransferJob *j)
{
    const char *p=FilePart(j->path);if(!transfers_filter[0])return 1;
    while(*p){if(!ar_strncasecmp(p,transfers_filter,strlen(transfers_filter)))return 1;p++;}return 0;
}
