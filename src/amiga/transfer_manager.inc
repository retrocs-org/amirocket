/* Bounded, modeless transfer queue. Commands retain their original account. */
#define TRANSFER_JOBS 8
typedef struct { NetMsg *queued; int state,kind,slot,generation,preview,image,rc,http_status,dos_error; ULONG serial; ar_ms started,budget,bytes,total; char account[64],url[512],path[512],status[256]; } TransferJob;
static TransferJob transfer_jobs[TRANSFER_JOBS];
static Object *transfers_obj,*transfers_list,*transfers_info,*transfers_gauge;
static struct Window *transfers_win;
static struct List transfers_nodes;
static ULONG transfers_serial=0x10000000UL;
static int transfers_ready;
static void transfers_rows(void)
{
    int i;ULONG selected=~0UL;
    if(!transfers_win)return;
    GetAttr(LISTBROWSER_Selected,transfers_list,&selected);
    SetGadgetAttrs((struct Gadget *)transfers_list,transfers_win,NULL,LISTBROWSER_Labels,~0UL,TAG_END);free_list(&transfers_nodes);
    for(i=0;i<TRANSFER_JOBS;i++){
        char label[400];struct Node *n;TransferJob *j=&transfer_jobs[i];
        snprintf(label,sizeof(label),"%d  %s  %s",i+1,j->state==0?"Empty":j->state==1?"Queued":j->state==2?"Active":j->state==3?"Saved / sent":j->state==5?"Cancelled":"Failed / unconfirmed",j->state?(char *)FilePart(j->path):"");
        n=AllocListBrowserNode(1,LBNA_Column,0,LBNCA_CopyText,TRUE,LBNCA_Text,(ULONG)label,TAG_END);if(n)AddTail(&transfers_nodes,n);
    }
    SetGadgetAttrs((struct Gadget *)transfers_list,transfers_win,NULL,LISTBROWSER_Labels,(ULONG)&transfers_nodes,LISTBROWSER_Selected,selected,TAG_END);
}
static void transfers_close(void)
{
    if(transfers_obj){SetAttrs(transfers_list,LISTBROWSER_Labels,~0UL,TAG_END);free_list(&transfers_nodes);DisposeObject(transfers_obj);}
    transfers_obj=transfers_list=transfers_info=transfers_gauge=NULL;transfers_win=NULL;
}
static void transfers_open(void)
{
    Object *root;if(transfers_win){WindowToFront(transfers_win);ActivateWindow(transfers_win);return;}
    NewList(&transfers_nodes);
    root=VLayoutObject,LAYOUT_SpaceOuter,TRUE,
        LAYOUT_AddChild,transfers_list=ListBrowserObject,GA_ID,820,GA_RelVerify,TRUE,LISTBROWSER_Labels,(ULONG)&transfers_nodes,End,CHILD_MinHeight,130,
        LAYOUT_AddChild,transfers_info=panel_button(821,"Select a transfer for progress and its destination"),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,transfers_gauge=FuelGaugeObject,FUELGAUGE_Min,0,FUELGAUGE_Max,100,FUELGAUGE_Level,0,FUELGAUGE_Percent,TRUE,End,CHILD_MinHeight,18,CHILD_WeightedHeight,0,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_AddChild,panel_button(822,"Cancel selected"),LAYOUT_AddChild,panel_button(823,"Retry download"),LAYOUT_AddChild,panel_button(824,"Copy path"),LAYOUT_AddChild,panel_button(827,"Details"),LAYOUT_AddChild,panel_button(825,"Open saved image"),LAYOUT_AddChild,panel_button(826,"Hide"),End,CHILD_WeightedHeight,0,End;
    transfers_obj=panel_window(root,"AmiRocket transfers",600);transfers_win=transfers_obj?RA_OpenWindow(transfers_obj):NULL;
    if(!transfers_win){if(transfers_obj)DisposeObject(transfers_obj);else if(root)DisposeObject(root);transfers_obj=NULL;return;}
    transfers_rows();
    {int i,selection=0;for(i=0;i<TRANSFER_JOBS;i++)if(transfer_jobs[i].state==2){selection=i;break;}SetGadgetAttrs((struct Gadget *)transfers_list,transfers_win,NULL,LISTBROWSER_Selected,selection,TAG_END);}
}
static ULONG transfers_signal(void){ULONG mask=0;if(transfers_obj)GetAttr(WINDOW_SigMask,transfers_obj,&mask);return mask;}
static const char *transfers_account(int slot)
{
    const char *uid=slot==G.active_server?G.presence_user_id:G.servers[slot].presence_user_id;
    if(!*uid)uid=G.multi?G.prefs.servers[slot].user_id:G.prefs.user_id;
    return uid;
}
static int transfers_identity(const TransferJob *j)
{
    return j->generation==G.servers[j->slot].generation && (!j->account[0] || !strcmp(j->account,transfers_account(j->slot)));
}
static int transfers_next(void)
{
    int i,next=-1;for(i=0;i<TRANSFER_JOBS;i++)if(transfer_jobs[i].state==1 && (next<0 || transfer_jobs[i].serial<transfer_jobs[next].serial))next=i;return next;
}
static void transfers_start(void)
{
    int i,next=-1;
    for(i=0;i<TRANSFER_JOBS;i++)if(transfer_jobs[i].state==2)return;
    for(i=0;i<TRANSFER_JOBS;i++)if(transfer_jobs[i].state==1){TransferJob *j=&transfer_jobs[i];
        if(!transfers_identity(j)){netmsg_free(j->queued);j->queued=NULL;j->state=5;strcpy(j->status,"Account changed; queued transfer cancelled");continue;}

    }
    next=transfers_next();
    if(next>=0){TransferJob *j=&transfer_jobs[next];NetMsg *m=j->queued;j->queued=NULL;j->state=2;j->started=amiga_local_ms();strcpy(j->status,"Connecting / waiting for server...");m->sent_at=j->serial;server_send(j->slot,m);}
    transfers_rows();
}
static int transfers_retry(TransferJob *j)
{
    NetMsg *m;int i;
    if(j->state<4 || j->kind!=NC_DOWNLOAD || !transfers_identity(j))return 0;
    for(i=0;i<TRANSFER_JOBS;i++)if(&transfer_jobs[i]!=j && (transfer_jobs[i].state==1 || transfer_jobs[i].state==2) && !strcmp(transfer_jobs[i].path,j->path)){set_status("Destination already has a pending transfer; retry was not queued");return 0;}
    m=netmsg_new(NC_DOWNLOAD);if(!m)return 0;m->a_url=ar_strdup(j->url);m->a_text=ar_strdup(j->path);m->a_verify=j->preview;m->a_background=j->image;m->a_before=j->budget;m->a_uid=ar_strdup(j->account);
    if(!m->a_url || !m->a_text || !m->a_uid){netmsg_free(m);return 0;}
    j->queued=m;j->serial=++transfers_serial;j->state=1;j->bytes=j->total=0;strcpy(j->status,"Queued for explicit retry");transfers_start();return 1;
}
static void transfers_reconcile(void)
{
    int i;for(i=0;i<TRANSFER_JOBS;i++){TransferJob *j=&transfer_jobs[i];
        if(transfers_identity(j))continue;
        if(j->state==2){worker_cancel_transfer(j->slot,j->serial);strcpy(j->status,"Account changed; cancelling active transfer...");}
        if(j->state==1){netmsg_free(j->queued);j->queued=NULL;j->state=5;strcpy(j->status,"Account changed; queued transfer cancelled");}
    }
}
static int transfers_enqueue(NetMsg *m)
{
    int i;TransferJob *j=NULL;const char *uid=transfers_account(G.active_server);
    if(!m)return 0;
    if(!*uid){netmsg_free(m);set_status("Sign in before queuing an attachment transfer");return 0;}
    for(i=0;i<TRANSFER_JOBS;i++)if((transfer_jobs[i].state==1 || transfer_jobs[i].state==2) && m->a_text && !strcmp(transfer_jobs[i].path,m->a_text)) {netmsg_free(m);set_status("That file already has a pending transfer");return 0;}
    for(i=0;i<TRANSFER_JOBS;i++)if(!transfer_jobs[i].state){j=&transfer_jobs[i];break;}
    if(!j)for(i=0;i<TRANSFER_JOBS;i++)if(transfer_jobs[i].state>=3){j=&transfer_jobs[i];break;}
    if(!j || strlen(m->a_url?m->a_url:"")>=512 || strlen(m->a_text?m->a_text:"")>=512){netmsg_free(m);set_status("Transfer queue full or path too long; try again after a transfer finishes");return 0;}
    ar_free(m->a_uid);m->a_uid=ar_strdup(uid);if(!m->a_uid){netmsg_free(m);return 0;}
    memset(j,0,sizeof(*j));ar_strlcpy(j->account,uid,sizeof(j->account));j->state=1;j->kind=m->kind;j->preview=m->a_verify;j->image=m->a_background || m->a_verify;j->budget=m->a_before;j->slot=G.active_server;j->generation=G.servers[j->slot].generation;j->serial=++transfers_serial;j->queued=m;
    ar_strlcpy(j->url,m->a_url?m->a_url:"",sizeof(j->url));ar_strlcpy(j->path,m->a_text?m->a_text:"",sizeof(j->path));strcpy(j->status,"Queued");
    transfers_ready=1;transfers_start();transfers_open();set_status("Transfer queued; you can continue chatting");return 1;
}
static int transfers_event(NetMsg *m)
{
    int i;for(i=0;i<TRANSFER_JOBS;i++){
        TransferJob *j=&transfer_jobs[i];if(j->state!=2 || m->sent_at!=j->serial || m->server_slot!=j->slot)continue;
        if(m->kind==NE_TRANSFER){j->bytes=m->a_before;j->total=m->a_interval;transfer_caption(m->a_before,m->a_interval,j->started,amiga_local_ms(),j->status,sizeof(j->status));if(transfers_win){SetGadgetAttrs((struct Gadget *)transfers_info,transfers_win,NULL,GA_Text,(ULONG)j->status,TAG_END);SetGadgetAttrs((struct Gadget *)transfers_gauge,transfers_win,NULL,FUELGAUGE_Level,j->total>0?(ULONG)(j->bytes*100/j->total):0,TAG_END);}return 1;}
        if(m->kind!=NC_DOWNLOAD && m->kind!=NC_UPLOAD)return 0;
        j->rc=m->rc;j->http_status=m->http_status;j->dos_error=m->dos_error;j->state=m->rc==RC_OK?3:m->transfer_error==AR_TRANSFER_CANCELLED || !strcmp(m->text,"Download cancelled")?5:4;
        ar_strlcpy(j->status,m->text[0]?m->text:m->rc==RC_OK?"Completed":rc_strerror(m->rc),sizeof(j->status));
        if(!transfers_identity(j)){j->state=5;transfer_failure_text(m->rc,m->http_status,AR_TRANSFER_ACCOUNT,NULL,j->kind==NC_UPLOAD,j->status,sizeof(j->status));}
        else if(m->rc!=RC_OK)transfer_failure_text(m->rc,m->http_status,m->transfer_error?m->transfer_error:j->state==5?AR_TRANSFER_CANCELLED:0,m->text,j->kind==NC_UPLOAD,j->status,sizeof(j->status));
        if(transfers_identity(j)){
            if(j->kind==NC_UPLOAD && j->rc==RC_OK){NetMsg *poll=netmsg_new(NC_POLL_NOW);if(poll)server_send(j->slot,poll);}
            if(j->kind==NC_DOWNLOAD && j->rc==RC_OK && j->preview)launch_image_viewer(j->path);
        }
        if(j->preview==2){int k;for(k=0;k<4;k++)if(G.external_images[k].url && !strcmp(G.external_images[k].path,j->path)){if(j->rc!=RC_OK)DeleteFile(j->path);break;}G.external_pending=0;}
        if(transfers_win){SetGadgetAttrs((struct Gadget *)transfers_info,transfers_win,NULL,GA_Text,(ULONG)j->status,TAG_END);if(j->rc==RC_OK)SetGadgetAttrs((struct Gadget *)transfers_gauge,transfers_win,NULL,FUELGAUGE_Level,100,TAG_END);}
        set_status(j->status);transfers_start();return 1;
    }return 0;
}
static void transfers_handle(void)
{
    ULONG r,row;UWORD code;if(!transfers_win)return;
    while(transfers_obj && (r=RA_HandleInput(transfers_obj,&code))!=WMHI_LASTMSG){int id=r&WMHI_GADGETMASK;TransferJob *j;
        if((r&WMHI_CLASSMASK)==WMHI_CLOSEWINDOW || ((r&WMHI_CLASSMASK)==WMHI_RAWKEY && (r&WMHI_KEYMASK)==0x45) || ((r&WMHI_CLASSMASK)==WMHI_GADGETUP && id==826)){transfers_close();return;}
        if((r&WMHI_CLASSMASK)!=WMHI_GADGETUP)continue;
        row=~0UL;GetAttr(LISTBROWSER_Selected,transfers_list,&row);if(row>=TRANSFER_JOBS)continue;j=&transfer_jobs[row];
        if(id==820){SetGadgetAttrs((struct Gadget *)transfers_info,transfers_win,NULL,GA_Text,(ULONG)j->status,TAG_END);SetGadgetAttrs((struct Gadget *)transfers_gauge,transfers_win,NULL,FUELGAUGE_Level,j->state==3?100:j->total>0?(ULONG)(j->bytes*100/j->total):0,TAG_END);continue;}
        if(id==822){if(j->state==1){netmsg_free(j->queued);j->queued=NULL;j->state=5;strcpy(j->status,"Cancelled before starting");}else if(j->state==2){worker_cancel_transfer(j->slot,j->serial);strcpy(j->status,"Cancelling...");}}
        if(id==823)transfers_retry(j);
        if(id==827 && j->state){char details[1100];snprintf(details,sizeof(details),"%s\n\nDestination: %s\nHTTP: %d; local DOS error: %d\nThe destination is retained for explicit download retry.",j->status,j->path,j->http_status,j->dos_error);request("Transfer details",details);}
        if(id==824 && j->state)clipboard_write(j->path);
        if(id==825 && j->state==3 && j->kind==NC_DOWNLOAD && j->image && transfers_identity(j))launch_image_viewer(j->path);
        transfers_rows();
    }
}
static void transfers_shutdown(void)
{
    int i;transfers_close();for(i=0;i<TRANSFER_JOBS;i++){TransferJob *j=&transfer_jobs[i];if(j->state==2)worker_cancel_transfer(j->slot,j->serial);if(j->queued)netmsg_free(j->queued);j->queued=NULL;if(j->state==1 || j->state==2)j->state=5;}transfers_ready=0;
}
