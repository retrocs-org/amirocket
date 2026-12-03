#include "../src/amiga/aminotis-sdk/aminotis_wire.h"
static void qa_aminotis_reply(struct ANMessage *message,int result)
{if(message){Forbid();message->response.result=result;message->phase=AN_REPLIED;ReplyMsg(&message->message);Permit();}}
static void qa_aminotis(void)
{
    Prefs *saved=ar_malloc(sizeof(Prefs));struct MsgPort *service;struct ANMessage *message;char event[48];int slot=G.active_server,i;ULONG accepted=aminotis_accepted,dropped=aminotis_dropped;
    qa_trace("QA optional AmiNotis SDK, privacy, bounded queues and asynchronous timeout\n");QA(saved!=NULL);if(!saved)return;*saved=G.prefs;
    aminotis_stop();QA(aminotis_enabled());QA(!aminotis_post(slot,"an-room","one","other-user","private text",0));
    Forbid();service=FindPort(AN_PORT);Permit();QA(service==NULL);if(service){ar_free(saved);return;}
    aminotis_post(slot,"","","","",1);QA(!aminotis_client.pending && strstr(aminotis_status,"not running"));
    service=CreateMsgPort();QA(service!=NULL);if(!service){G.prefs=*saved;ar_free(saved);return;}service->mp_Node.ln_Name=(STRPTR)AN_PORT;AddPort(service);
    prefs_set(&G.prefs,"workspace.aminotis","0");QA(!aminotis_enabled() && !aminotis_post(slot,"an-room","disabled","other-user","private text",0));
    prefs_set(&G.prefs,"workspace.aminotis","1");prefs_set(&G.prefs,"workspace.aminotis_preview","0");G.prefs.servers[slot].quiet=0;G.prefs.servers[slot].notify_mentions=0;
    QA(aminotis_post(slot,"an-room","one","other-user","private text",0));message=(struct ANMessage *)GetMsg(service);QA(message && message->request.operation==AN_POST && message->request.event.presentation==0);
    if(message){QA(!strstr(message->request.event.body,"private text") && !strcmp(message->request.event.app,"AmiRocket"));strcpy(event,message->request.event.event);}else event[0]=0;
    qa_aminotis_reply(message,AN_OK);aminotis_pump();QA(!aminotis_client.pending && aminotis_accepted==accepted+1);
    prefs_set(&G.prefs,"workspace.aminotis_preview","1");aminotis_next=0;
    QA(aminotis_post(slot,"an-room","one","other-user","private text",0));message=(struct ANMessage *)GetMsg(service);QA(message && !strcmp(event,message->request.event.event) && strstr(message->request.event.body,"private text"));qa_aminotis_reply(message,AN_REPLACED);aminotis_pump();
    G.prefs.servers[slot].quiet=1;QA(!aminotis_post(slot,"an-room","quiet","other-user","private text",0));G.prefs.servers[slot].quiet=0;
    G.prefs.servers[slot].notify_mentions=1;QA(!aminotis_post(slot,"an-room","plain","other-user","no mention",0));G.prefs.servers[slot].notify_mentions=0;
    {char until[32];snprintf(until,sizeof(until),"%lld",amiga_local_ms()+60000);prefs_set(&G.prefs,"workspace.notifications_until",until);
     QA(notification_paused() && !notification_allowed(slot,"an-room","other-user","private text"));
     QA(!aminotis_post(slot,"an-room","paused","other-user","private text",0));
     snprintf(until,sizeof(until),"%lld",amiga_local_ms()-1);prefs_set(&G.prefs,"workspace.notifications_until",until);QA(!notification_paused() && notification_allowed(slot,"an-room","other-user","private text"));
     prefs_set(&G.prefs,"workspace.notifications_until","0");}
    aminotis_next=0;QA(aminotis_post(slot,"an-room","pending","other-user","private text",0));QA(aminotis_client.pending && aminotis_signal());
    for(i=0;i<AMINOTIS_QUEUE;i++){QA(aminotis_post(slot,"an-room","queued","other-user","private text",0));}
    QA(!aminotis_post(slot,"an-room","overflow","other-user","private text",0) && aminotis_count==AMINOTIS_QUEUE);
    aminotis_stop();QA(!aminotis_client.pending && !aminotis_client.reply && !aminotis_count && GetMsg(service)==NULL);
    aminotis_post(slot,"","","","",1);QA(aminotis_client.pending!=NULL);aminotis_sent=amiga_local_ms()-6000;aminotis_pump();QA(!aminotis_client.pending && !aminotis_test_pending && GetMsg(service)==NULL && strstr(aminotis_status,"unconfirmed"));
    aminotis_next=0;aminotis_post(slot,"an-room","stale","other-user","private text",0);message=(struct ANMessage *)GetMsg(service);qa_aminotis_reply(message,AN_OK);aminotis_pump();
    aminotis_post(slot,"an-room","queued-stale","other-user","private text",0);QA(aminotis_count==1);G.servers[slot].generation++;aminotis_next=0;aminotis_pump();QA(!aminotis_client.pending && GetMsg(service)==NULL);G.servers[slot].generation--;
    aminotis_next=0;aminotis_post(slot,"","","","",1);message=(struct ANMessage *)GetMsg(service);qa_aminotis_reply(message,AN_VERSION_ERROR);aminotis_pump();QA(strstr(aminotis_status,"Protocol mismatch")!=NULL);
    aminotis_stop();RemPort(service);DeleteMsgPort(service);G.prefs=*saved;ar_free(saved);QA(aminotis_dropped>dropped);
}
