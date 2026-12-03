/* Local diagnostics and conversation controls; these add no server requests. */
static ULONG resource_start_free,resource_lowest,resource_samples;
static void resource_sample(void)
{
    ULONG current=AvailMem(MEMF_ANY);if(!resource_start_free)resource_start_free=current;
    if(!resource_samples || current<resource_lowest)resource_lowest=current;
    resource_samples++;
}
static void resource_report(void)
{
    char text[1400],pool[160];size_t bytes,blocks,peak;int i,queued=0,active=0;resource_sample();
    ar_mem_stats(&bytes,&blocks,&peak);snprintf(pool,sizeof(pool),"Native tracked pool: %lu KiB in %lu blocks; peak %lu KiB\n",(ULONG)bytes/1024,(ULONG)blocks,(ULONG)peak/1024);
    for(i=0;i<TRANSFER_JOBS;i++){queued+=transfer_jobs[i].state==1;active+=transfer_jobs[i].state==2;}
    snprintf(text,sizeof(text),"AmiRocket " AR_VERSION " (" AR_DATE ")\n%sSystem free: %lu KiB\nLargest free block: %lu KiB\nFirst sample: %lu KiB; lowest: %lu KiB\nSamples: %lu (every two seconds)\nRetained messages: %d; rendered rows: %d\nTransfer queue: %d waiting, %d active (maximum 8)\n\nMemory is system-wide, not a per-process allocation count.\nSee Preferences / Diagnostics for request counts and network health.",pool,AvailMem(MEMF_ANY)/1024,AvailMem(MEMF_ANY|MEMF_LARGEST)/1024,resource_start_free/1024,resource_lowest/1024,resource_samples,G.msgs.count,G.chat.n,queued,active);
    {struct EasyStruct es={sizeof(es),0,"Resource diagnostics","%s","Copy report|Close"};if(EasyRequest(G.win,&es,NULL,(ULONG)text)==1)clipboard_write(text);}
}
#define CAP_COUNT 6
typedef struct {int generation,observed[CAP_COUNT];char version[32];} CapabilityState;
static CapabilityState capabilities[PREFS_SERVERS_MAX];
static int capability_index(int kind)
{
    switch(kind){case NC_SEARCH:return 0;case NC_UPLOAD:return 1;case NC_THREAD:case NC_THREAD_SEND:return 2;case NC_EDIT:return 3;case NC_DELETE:return 4;case NC_REACT:return 5;}return -1;
}
static void capability_observe(NetMsg *m)
{
    int k,slot=m->server_slot;CapabilityState *c;
    if(slot<0 || slot>=PREFS_SERVERS_MAX || m->server_generation!=G.servers[slot].generation)return;
    c=&capabilities[slot];
    if(c->generation!=m->server_generation){memset(c,0,sizeof(*c));c->generation=m->server_generation;}
    if(m->server_version[0])ar_strlcpy(c->version,m->server_version,sizeof(c->version));
    k=capability_index(m->kind);if(k<0)return;
    c->observed[k]=m->rc==RC_OK?200:m->http_status>=400?m->http_status:-1;
    if(m->rc!=RC_OK && m->http_status==403)ar_strlcpy(m->text,"This account is not permitted to perform this action in this conversation",sizeof(m->text));
    if(m->rc!=RC_OK && (m->http_status==404 || m->http_status==405))ar_strlcpy(m->text,"Endpoint or target unavailable on this server (HTTP 404/405); check support and permissions",sizeof(m->text));
}
static void capability_report(void)
{
    static const char *names[]={"Search","Upload","Threads","Edit","Delete","Reactions"};CapabilityState *c=&capabilities[G.active_server];Buf b;int i;
    buf_init(&b);buf_printf(&b,"Server version: %s\n",c->version[0]?c->version:"not reported");
    for(i=0;i<CAP_COUNT;i++){int code=c->generation==G.servers[G.active_server].generation?c->observed[i]:0;buf_printf(&b,"%s: %s\n",names[i],code==200?"last action succeeded":code==403?"last action denied by permissions":code==404 || code==405?"endpoint or target unavailable":code==429 || code==503?"server busy / throttled":code?"last action failed; see Diagnostics":"not tried");}
    buf_puts(&b,"\nObservations are cached for this account session. Permissions can vary by room; no extra probes are sent.");request("Server capabilities",buf_str(&b));buf_free(&b);
}
static void conversation_options(void)
{
    Object *root,*obj,*history,*mute,*mention,*dm;struct Window *win;char key[80];int done=0;
    room_option_key(G.active_server,G.cur_rid,"mute",key);
    root=VLayoutObject,LAYOUT_SpaceOuter,TRUE,LAYOUT_VertSpacing,8,
        LAYOUT_AddChild,panel_text("Saved history is private plain text: up to 12 messages per room,\n64 account-separated room snapshots, up to 1 MiB on disk.\nIt may be outdated; attachments are not stored. Off by default."),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,history=panel_check(830,"Save recent text history on this computer",history_enabled()),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,mute=panel_check(831,"Mute alerts for this conversation (unread counts remain)",!strcmp(prefs_extra(&G.prefs,key,"0"),"1")),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,mention=mk_string(832,prefs_extra(&G.prefs,"workspace.sound_mention",""),256,0),CHILD_Label,panel_label("Mention sound (blank: default)"),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,dm=mk_string(833,prefs_extra(&G.prefs,"workspace.sound_dm",""),256,0),CHILD_Label,panel_label("Direct-message sound (blank: default)"),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_AddChild,panel_button(834,"Snooze 15 minutes"),LAYOUT_AddChild,panel_button(838,"Snooze 1 hour"),LAYOUT_AddChild,panel_button(839,"Snooze 8 hours"),LAYOUT_AddChild,panel_button(835,"Resume alerts"),End,CHILD_WeightedHeight,0,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_AddChild,panel_button(836,"Save"),LAYOUT_AddChild,panel_button(837,"Cancel"),End,CHILD_WeightedHeight,0,End;
    obj=panel_window(root,"Conversation and history options",620);win=obj?RA_OpenWindow(obj):NULL;if(!win){if(obj)DisposeObject(obj);return;}
    G.panel_depth++;
    while(!done && !G.quit){ULONG r;UWORD code;while((r=RA_HandleInput(obj,&code))!=WMHI_LASTMSG){int id=r&WMHI_GADGETMASK;
        if((r&WMHI_CLASSMASK)==WMHI_CLOSEWINDOW || ((r&WMHI_CLASSMASK)==WMHI_RAWKEY && (r&WMHI_KEYMASK)==0x45)){done=1;continue;}
        if((r&WMHI_CLASSMASK)!=WMHI_GADGETUP)continue;
        if(id==837)done=1;
        if(id==834 || id==835 || id==838 || id==839){char until[32];int minutes=id==834?15:id==838?60:id==839?480:0;
            room_option_key(G.active_server,G.cur_rid,"snooze",key);snprintf(until,sizeof(until),"%lld",minutes?amiga_local_ms()+(ar_ms)minutes*60000:0);
            if(prefs_set(&G.prefs,key,until)){request("Notifications","No room to store this pause.");continue;}
            if(!minutes){room_option_key(G.active_server,G.cur_rid,"mute",key);prefs_set(&G.prefs,key,"0");SetGadgetAttrs((struct Gadget *)mute,win,NULL,GA_Selected,FALSE,TAG_END);}
            if(prefs_save_client_state()<0)request("Notifications","Applied for this session; could not save the setting.");
            set_status(minutes?"Conversation alerts snoozed locally":"Conversation alerts resumed; global pause may still apply");}
        if(id==836){const char *m=str_of(mention),*d=str_of(dm);if(strpbrk(m,"\r\n") || strpbrk(d,"\r\n")){request("Sound paths","Use a single-line path");continue;}
            if(prefs_set(&G.prefs,"workspace.history",checked(history)?"1":"0")<0 || prefs_set(&G.prefs,"workspace.sound_mention",m)<0 || prefs_set(&G.prefs,"workspace.sound_dm",d)<0){request("Settings","No room to save these settings");continue;}
            room_option_key(G.active_server,G.cur_rid,"mute",key);if(prefs_set(&G.prefs,key,checked(mute)?"1":"0")<0){request("Settings","No room for another room mute");continue;}prefs_save_client_state();if(history_enabled())history_snapshot();done=1;
        }
    }if(!done)panel_wait(obj);}
    G.panel_depth--;DisposeObject(obj);
}
static int saved_conversations_once(void)
{
    ArDrafts *store;Object *root,*obj,*list;struct Window *win;struct List nodes;int map[64],count=0,i,done=0,refresh=0;char account[512],usage[192];
    if(!history_enabled() || !conversation_key(G.active_server,"_",account,sizeof(account))){request("Saved conversations","Enable text history in Conversation options and sign in (or remember your account) first.");return 0;}
    {char *end=strrchr(account,'\n');if(end)end[1]=0;else return 0;}
    store=history_store();if(!store){request("Saved conversations","Saved history could not be read; existing data was left unchanged.");return 0;}
    NewList(&nodes);
    for(i=0;i<AR_DRAFT_COUNT;i++)if(store->entries[i].key && !strncmp(store->entries[i].key,account,strlen(account))){
        const char *rid=strrchr(store->entries[i].key,'\n');char name[256];JDoc doc;Buf label;struct Node *node;
        ar_strlcpy(name,rid?rid+1:"Saved room",sizeof(name));
        if(!json_parse(&doc,store->entries[i].text,strlen(store->entries[i].text))){json_str(&doc,json_get(&doc,0,"name"),name,sizeof(name));json_free(&doc);}
        buf_init(&label);utf8_to_latin1(&label,name,0);node=AllocListBrowserNode(1,LBNA_Column,0,LBNCA_CopyText,TRUE,LBNCA_Text,(ULONG)buf_str(&label),TAG_END);buf_free(&label);
        if(node){AddTail(&nodes,node);map[count++]=i;}
    }
    snprintf(usage,sizeof(usage),"%d saved rooms for this account. Private cache: %ld KiB.\nExpiry: %d days (0 = keep indefinitely). Checked when cache is used.",count,(history_disk_usage()+1023)/1024,history_expiry_days());
    root=VLayoutObject,LAYOUT_SpaceOuter,TRUE,
        LAYOUT_AddChild,panel_text(usage),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,panel_text("Saved text only - may be outdated. No read receipt or network\nrequest is sent when you open a snapshot."),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,list=ListBrowserObject,GA_ID,840,GA_RelVerify,TRUE,LISTBROWSER_Labels,(ULONG)&nodes,LISTBROWSER_Selected,0,End,CHILD_MinHeight,130,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_AddChild,panel_button(841,"Open read-only snapshot"),LAYOUT_AddChild,panel_button(843,"Delete selected snapshot"),LAYOUT_AddChild,panel_button(844,"Expiry..."),LAYOUT_AddChild,panel_button(842,"Close"),End,CHILD_WeightedHeight,0,End;
    obj=panel_window(root,"Saved conversations for this account",620);win=obj?RA_OpenWindow(obj):NULL;
#ifdef AR_WEBSITE_SCREENSHOTS
    if(win){website_saved_capture(win);done=1;}
#endif
    if(win){G.panel_depth++;while(!done && !G.quit){ULONG r,row;UWORD code;
        while((r=RA_HandleInput(obj,&code))!=WMHI_LASTMSG){int id=r&WMHI_GADGETMASK;
            if((r&WMHI_CLASSMASK)==WMHI_CLOSEWINDOW || ((r&WMHI_CLASSMASK)==WMHI_RAWKEY && (r&WMHI_KEYMASK)==0x45)){done=1;continue;}
            if((r&WMHI_CLASSMASK)!=WMHI_GADGETUP)continue;
            if(id==842)done=1;
            if(id==844){struct EasyStruct es={sizeof(es),0,"Saved-history expiry","Choose retention. Older and undated snapshots are removed on the next cache access.","7 days|30 days|90 days|Keep indefinitely"};int choice=EasyRequest(win,&es,NULL);const char *days=choice==1?"7":choice==2?"30":choice==3?"90":choice==4?"0":NULL;
                if(days && prefs_set(&G.prefs,"workspace.history_days",days)==0){prefs_save_client_state();set_status("Cache expiry updated");refresh=done=1;}}
            if(id==843){row=~0UL;GetAttr(LISTBROWSER_Selected,list,&row);if(row<(ULONG)count && map[row]>=0){
                struct EasyStruct es={sizeof(es),0,"Delete saved snapshot","Remove this local snapshot? The server conversation is unchanged.","Delete snapshot|Cancel"};
                if(EasyRequest(win,&es,NULL)==1){if(history_delete_key(store->entries[map[row]].key)<0)request("Saved history","Could not delete the snapshot; check disk permissions.");
                    else{set_status("Snapshot deleted");refresh=done=1;}}
            }}
            if(id==841){row=~0UL;GetAttr(LISTBROWSER_Selected,list,&row);if(row<(ULONG)count && map[row]>=0 && draft_checkpoint()){
                const char *rid=strrchr(store->entries[map[row]].key,'\n');
                if(history_open_snapshot(rid+1))done=1;else request("Saved history","The current draft could not be retained; the conversation was left unchanged.");
            }}
        }if(!done)panel_wait(obj);
    }G.panel_depth--;}
    if(list)SetAttrs(list,LISTBROWSER_Labels,~0UL,TAG_END);
    free_list(&nodes);if(obj)DisposeObject(obj);else if(root)DisposeObject(root);
    drafts_free(store);ar_free(store);return refresh;
}

static void saved_conversations(void){while(!G.quit && saved_conversations_once()){} }
