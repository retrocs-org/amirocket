/* Optional local desktop delivery. No Shell commands and no network requests. */
#define AMINOTIS_QUEUE 4
static struct ANClient aminotis_client;
static struct ANRequest aminotis_queue[AMINOTIS_QUEUE];
static int aminotis_count,aminotis_test_pending;
static struct {int slot,generation,mention,test;ULONG account;char room[64];} aminotis_targets[AMINOTIS_QUEUE];
static ar_ms aminotis_sent,aminotis_next;
static ULONG aminotis_serial,aminotis_accepted,aminotis_dropped;
static Object *aminotis_feedback;
static struct Window *aminotis_feedback_win;
static char aminotis_status[160]="AmiNotis is optional; start its service separately.";
static int aminotis_enabled(void){return !strcmp(prefs_extra(&G.prefs,"workspace.aminotis","1"),"1");}
static int aminotis_available(void)
{struct MsgPort *port;Forbid();port=FindPort(AN_PORT);Permit();return port!=NULL;}
static ULONG aminotis_hash(const char *text,ULONG hash)
{const unsigned char *p=(const unsigned char *)(text?text:"");while(*p){hash^=*p++;hash*=16777619UL;}return hash;}
static ULONG aminotis_account(int slot)
{
    const ServerPrefs *p=&G.prefs.servers[slot];const char *uid=slot==G.active_server?G.presence_user_id:G.servers[slot].presence_user_id;
    if(!*uid)uid=p->user_id;
    return aminotis_hash(uid,aminotis_hash(p->url,2166136261UL));
}
static int aminotis_target_valid(int index)
{
    int slot=aminotis_targets[index].slot;const ServerPrefs *p=&G.prefs.servers[slot];
    return aminotis_targets[index].test || (aminotis_enabled() && aminotis_targets[index].generation==G.servers[slot].generation && aminotis_targets[index].account==aminotis_account(slot) && !p->quiet && !notification_paused() && !room_alert_blocked(slot,aminotis_targets[index].room) && (!p->notify_mentions || aminotis_targets[index].mention) && !(slot==G.active_server && !strcmp(aminotis_targets[index].room,G.cur_rid) && conversation_visible()));
}
static void aminotis_feedback_set(const char *text)
{
    ar_strlcpy(aminotis_status,text,sizeof(aminotis_status));
    if(aminotis_feedback && aminotis_feedback_win)SetGadgetAttrs((struct Gadget *)aminotis_feedback,aminotis_feedback_win,NULL,GA_Text,(ULONG)aminotis_status,TAG_END);
}
static ULONG aminotis_signal(void){return aminotis_client.reply?1UL<<aminotis_client.reply->mp_SigBit:0;}
static void aminotis_stop(void)
{an_close(&aminotis_client);aminotis_count=aminotis_test_pending=0;aminotis_sent=aminotis_next=0;}
static void aminotis_pump(void)
{
    struct ANResponse reply;ar_ms now=amiga_local_ms();
    if(aminotis_client.pending){
        if(an_receive(&aminotis_client,&reply)){
            if(reply.result==AN_OK || reply.result==AN_REPLACED){aminotis_accepted++;aminotis_feedback_set(aminotis_test_pending?"Test accepted; AmiNotis popup/sound rules apply.":"AmiNotis accepted the notification.");}
            else {aminotis_dropped++;aminotis_feedback_set(reply.result==AN_VERSION_ERROR?"Protocol mismatch. Update AmiNotis and SDK together.":"Rejected by AmiNotis; check its inbox and settings.");}
            aminotis_test_pending=0;
        }else if(now-aminotis_sent>=5000){aminotis_dropped++;an_close(&aminotis_client);aminotis_test_pending=0;aminotis_feedback_set("Delivery unconfirmed: no reply. No automatic retry.");}
    }
    if(!aminotis_enabled() && !aminotis_test_pending)aminotis_count=0;
    if(!aminotis_client.pending && aminotis_count && now>=aminotis_next){
        int result=aminotis_target_valid(0)?an_submit(&aminotis_client,&aminotis_queue[0]):AN_INVALID;aminotis_count--;memmove(aminotis_queue,aminotis_queue+1,aminotis_count*sizeof(aminotis_queue[0]));memmove(aminotis_targets,aminotis_targets+1,aminotis_count*sizeof(aminotis_targets[0]));
        if(result==AN_OK){aminotis_sent=now;aminotis_next=now+2000;aminotis_feedback_set("Waiting for AmiNotis...");}
        else{aminotis_dropped++;aminotis_test_pending=0;aminotis_feedback_set(result==AN_UNAVAILABLE?"AmiNotis not running. Start its service and test again.":"AmiNotis busy. Alert skipped; no automatic retry.");}
    }
}
static void aminotis_text(char *out,int size,const char *utf8)
{Buf latin;buf_init(&latin);utf8_to_latin1(&latin,utf8?utf8:"",1);ar_strlcpy(out,buf_str(&latin),size);buf_free(&latin);}
static int aminotis_post(int slot,const char *rid,const char *id,const char *user,const char *text,int test)
{
    struct ANRequest request;ULONG source,event;int i;
    if(!test && (!aminotis_enabled() || !notification_allowed(slot,rid,user,text) || (slot==G.active_server && !strcmp(rid,G.cur_rid) && conversation_visible())))return 0;
    if(!test && !aminotis_available())return 0;
    if(test && (aminotis_client.pending || aminotis_count)){aminotis_feedback_set("Notification pending; test again after it completes.");return 0;}
    an_request(&request,AN_POST);strcpy(request.event.app,"AmiRocket");strcpy(request.event.name,"AmiRocket");request.event.severity=AN_INFO;request.event.badge=1;
    /* The service applies its own presentation rules; the caller suppresses local sound. */
    request.event.presentation=0;
    source=aminotis_account(slot);
    snprintf(request.event.source,sizeof(request.event.source),"profile-%d-%08lx",slot+1,(unsigned long)source);
    event=aminotis_hash(id,aminotis_hash(rid,source));snprintf(request.event.event,sizeof(request.event.event),"message-%08lx",(unsigned long)event);
    if(test){snprintf(request.event.event,sizeof(request.event.event),"test-%08lx-%lu",(unsigned long)amiga_local_ms(),(unsigned long)++aminotis_serial);strcpy(request.event.title,"AmiRocket notification test");strcpy(request.event.body,"AmiNotis desktop notifications are connected.");}
    else {Buf title;const RcRoomList *rooms=slot==G.active_server?&G.rooms:&G.servers[slot].rooms;const char *name="conversation";buf_init(&title);for(i=0;i<rooms->count;i++)if(!strcmp(rooms->items[i].rid,rid)){name=rooms->items[i].name;break;}buf_printf(&title,"%s - %s",user?user:"New message",name?name:"conversation");aminotis_text(request.event.title,sizeof(request.event.title),buf_str(&title));buf_free(&title);
        if(!strcmp(prefs_extra(&G.prefs,"workspace.aminotis_preview","0"),"1"))aminotis_text(request.event.body,sizeof(request.event.body),text);else strcpy(request.event.body,"New activity in AmiRocket. Open the client to read it.");}
    if(aminotis_count==AMINOTIS_QUEUE){aminotis_dropped++;aminotis_feedback_set("AmiNotis queue full; notification skipped.");return 0;}
    aminotis_targets[aminotis_count].slot=slot;aminotis_targets[aminotis_count].generation=G.servers[slot].generation;aminotis_targets[aminotis_count].account=source;aminotis_targets[aminotis_count].test=test;ar_strlcpy(aminotis_targets[aminotis_count].room,rid,sizeof(aminotis_targets[aminotis_count].room));
    {const char *me=slot==G.active_server?G.username:G.servers[slot].username;aminotis_targets[aminotis_count].mention=notification_mention(text,me)||notification_mention(text,"all")||notification_mention(text,"here");}
    aminotis_queue[aminotis_count++]=request;if(test){aminotis_test_pending=1;aminotis_next=0;}aminotis_pump();return aminotis_client.pending || aminotis_count;
}
