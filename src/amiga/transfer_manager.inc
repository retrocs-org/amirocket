/* Bounded, modeless transfer queue. Commands retain their original account. */
#define TRANSFER_JOBS 64
#define TRANSFER_PENDING 8
typedef struct { NetMsg *queued; int state,kind,slot,generation,preview,image,rc,http_status,dos_error; ULONG serial; ar_ms started,budget,bytes,total,finished;char history_key[96]; char account[64],url[512],path[512],status[256]; } TransferJob;
static TransferJob transfer_jobs[TRANSFER_JOBS];
static const char *transfers_account(int slot);
static Object *transfers_obj,*transfers_list,*transfers_info,*transfers_gauge;
static struct Window *transfers_win;
static struct List transfers_nodes;
static ULONG transfers_serial=0x10000000UL;
static int transfers_ready;
static int transfers_identity(const TransferJob *j);
static Object *transfers_tabs[3],*transfers_buttons[5];
static int transfers_view,transfers_count,transfers_map[TRANSFER_JOBS];
static ULONG transfers_ids[TRANSFER_JOBS];
static char transfers_tab_labels[3][48],transfers_filter[128];
static Object *transfers_find;
#include "transfer_history.inc"
static int transfers_visible(const TransferJob *j,int view)
{
    return view==0?(j->state==1 || j->state==2):view==1?j->state==3:j->state==4 || j->state==5;
}
static TransferJob *transfers_selected(void)
{
    ULONG row=~0UL;TransferJob *j;if(!transfers_win)return NULL;
    GetAttr(LISTBROWSER_Selected,transfers_list,&row);if(row>=(ULONG)transfers_count)return NULL;
    j=&transfer_jobs[transfers_map[row]];return j->serial==transfers_ids[row] && transfers_visible(j,transfers_view)?j:NULL;
}
static void transfers_progress(void)
{
    TransferJob *j=transfers_selected();int i;
    const char *empty[]={"No downloads in progress","No completed downloads","No failed or cancelled downloads"};
    if(!transfers_win)return;
    SetGadgetAttrs((struct Gadget *)transfers_info,transfers_win,NULL,GA_Text,(ULONG)(j?j->status:transfers_count?"Select a file for progress and its destination":empty[transfers_view]),TAG_END);
    SetGadgetAttrs((struct Gadget *)transfers_gauge,transfers_win,NULL,FUELGAUGE_Level,j?(j->state==3?100:j->total>0?(ULONG)(j->bytes*100/j->total):0):0,TAG_END);
    for(i=0;i<5;i++){int enabled=j!=NULL;
        if(i==0)enabled=j && (j->state==1 || j->state==2);
        if(i==1)enabled=j && j->state>=4 && j->kind==NC_DOWNLOAD && transfers_identity(j) && j->url[0];
        if(i==4)enabled=j && j->state==3 && j->kind==NC_DOWNLOAD && j->image && transfers_identity(j) && image_file_size(j->path)>=0;
        SetGadgetAttrs((struct Gadget *)transfers_buttons[i],transfers_win,NULL,GA_Disabled,!enabled,TAG_END);}
}
static void transfers_rows(void)
{
    int i,counts[3]={0,0,0};ULONG selected=~0UL,serial=0;TransferJob *old;
    const char *names[]={"Downloads","Completed","Failed"};
    if(!transfers_win)return;
    old=transfers_selected();if(old)serial=old->serial;
    SetGadgetAttrs((struct Gadget *)transfers_list,transfers_win,NULL,LISTBROWSER_Labels,~0UL,TAG_END);free_list(&transfers_nodes);transfers_count=0;
    for(i=0;i<TRANSFER_JOBS;i++){
        char label[400];struct Node *n;TransferJob *j=&transfer_jobs[i];int v;
        for(v=0;v<3;v++)if(transfers_visible(j,v))counts[v]++;
        if(!transfers_visible(j,transfers_view) || !transfers_matches(j))continue;
        snprintf(label,sizeof(label),"%s  %s",j->state==1?"Queued":j->state==2?"Active":j->state==3?"Completed":j->state==5?"Cancelled":"Failed",(char *)FilePart(j->path));
        if(j->finished){char date[16],time[8];size_t used=strlen(label);ms_format_date(j->finished,date);ms_format_hm(j->finished,time);snprintf(label+used,sizeof(label)-used,"  (%s %s)",date,time);}
        n=AllocListBrowserNode(1,LBNA_Column,0,LBNCA_CopyText,TRUE,LBNCA_Text,(ULONG)label,TAG_END);
        if(n){AddTail(&transfers_nodes,n);transfers_map[transfers_count]=i;transfers_ids[transfers_count]=j->serial;if(serial && serial==j->serial)selected=transfers_count;transfers_count++;}
    }
    if(selected==~0UL && transfers_count)selected=0;
    SetGadgetAttrs((struct Gadget *)transfers_list,transfers_win,NULL,LISTBROWSER_Labels,(ULONG)&transfers_nodes,LISTBROWSER_Selected,selected,TAG_END);
    for(i=0;i<3;i++){snprintf(transfers_tab_labels[i],sizeof(transfers_tab_labels[i]),"%s (%d)",names[i],counts[i]);SetGadgetAttrs((struct Gadget *)transfers_tabs[i],transfers_win,NULL,GA_Text,(ULONG)transfers_tab_labels[i],GA_Selected,i==transfers_view,TAG_END);}
    transfers_progress();
}
static void transfers_close(void)
{
    if(transfers_obj){SetAttrs(transfers_list,LISTBROWSER_Labels,~0UL,TAG_END);free_list(&transfers_nodes);DisposeObject(transfers_obj);}
    transfers_obj=transfers_list=transfers_info=transfers_gauge=NULL;transfers_win=NULL;transfers_count=0;
}
static void transfers_open(void)
{
    Object *root;if(transfers_win){WindowToFront(transfers_win);ActivateWindow(transfers_win);return;}
    transfer_history_load();NewList(&transfers_nodes);transfers_view=0;transfers_count=0;
    root=VLayoutObject,LAYOUT_SpaceOuter,TRUE,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_AddChild,transfers_tabs[0]=panel_button(830,"Downloads"),LAYOUT_AddChild,transfers_tabs[1]=panel_button(831,"Completed"),LAYOUT_AddChild,transfers_tabs[2]=panel_button(832,"Failed"),End,CHILD_WeightedHeight,0,
        LAYOUT_AddChild,transfers_find=mk_string(833,transfers_filter,127,0),CHILD_Label,panel_label("Find filename (Enter)"),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,transfers_list=ListBrowserObject,GA_ID,820,GA_RelVerify,TRUE,LISTBROWSER_Labels,(ULONG)&transfers_nodes,End,CHILD_MinHeight,130,
        LAYOUT_AddChild,transfers_info=panel_button(821,"Select a transfer for progress and its destination"),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,transfers_gauge=FuelGaugeObject,FUELGAUGE_Min,0,FUELGAUGE_Max,100,FUELGAUGE_Level,0,FUELGAUGE_Percent,TRUE,End,CHILD_MinHeight,18,CHILD_WeightedHeight,0,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_AddChild,transfers_buttons[0]=panel_button(822,"Cancel"),LAYOUT_AddChild,transfers_buttons[1]=panel_button(823,"Retry"),LAYOUT_AddChild,transfers_buttons[3]=panel_button(827,"Details"),LAYOUT_AddChild,panel_button(834,"Clear completed"),End,CHILD_WeightedHeight,0,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_AddChild,transfers_buttons[2]=panel_button(824,"Copy path"),LAYOUT_AddChild,panel_button(835,"Show drawer"),LAYOUT_AddChild,transfers_buttons[4]=panel_button(825,"Open image"),LAYOUT_AddChild,panel_button(826,"Hide"),End,CHILD_WeightedHeight,0,End;
    transfers_obj=panel_window(root,"AmiRocket transfers",600);transfers_win=transfers_obj?RA_OpenWindow(transfers_obj):NULL;
    if(!transfers_win){if(transfers_obj)DisposeObject(transfers_obj);else if(root)DisposeObject(root);transfers_obj=NULL;return;}
    transfers_rows();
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
    if(j->state<4 || j->kind!=NC_DOWNLOAD || !j->url[0] || !transfers_identity(j))return 0;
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
    {int pending=0;for(i=0;i<TRANSFER_JOBS;i++)if(transfer_jobs[i].state==1 || transfer_jobs[i].state==2)pending++;if(pending>=TRANSFER_PENDING){netmsg_free(m);set_status("Eight transfers are already pending; wait for one to finish");return 0;}}
    if(!*uid){netmsg_free(m);set_status("Sign in before queuing an attachment transfer");return 0;}
    for(i=0;i<TRANSFER_JOBS;i++)if((transfer_jobs[i].state==1 || transfer_jobs[i].state==2) && m->a_text && !strcmp(transfer_jobs[i].path,m->a_text)) {netmsg_free(m);set_status("That file already has a pending transfer");return 0;}
    for(i=0;i<TRANSFER_JOBS;i++)if(!transfer_jobs[i].state){j=&transfer_jobs[i];break;}
    if(!j)for(i=0;i<TRANSFER_JOBS;i++)if(transfer_jobs[i].state>=3 && (!j || transfer_jobs[i].finished<j->finished))j=&transfer_jobs[i];
    if(!j || strlen(m->a_url?m->a_url:"")>=512 || strlen(m->a_text?m->a_text:"")>=512){netmsg_free(m);set_status("Transfer queue full or path too long; try again after a transfer finishes");return 0;}
    ar_free(m->a_uid);m->a_uid=ar_strdup(uid);if(!m->a_uid){netmsg_free(m);return 0;}
    memset(j,0,sizeof(*j));ar_strlcpy(j->account,uid,sizeof(j->account));j->state=1;j->kind=m->kind;j->preview=m->a_verify;j->image=m->a_background || m->a_verify;j->budget=m->a_before;j->slot=G.active_server;j->generation=G.servers[j->slot].generation;j->serial=++transfers_serial;j->queued=m;
    ar_strlcpy(j->url,m->a_url?m->a_url:"",sizeof(j->url));ar_strlcpy(j->path,m->a_text?m->a_text:"",sizeof(j->path));strcpy(j->status,"Queued");
    transfers_ready=1;transfers_view=0;transfers_start();transfers_open();set_status("Transfer queued; you can continue chatting");return 1;
}
static int transfers_event(NetMsg *m)
{
    int i;for(i=0;i<TRANSFER_JOBS;i++){
        TransferJob *j=&transfer_jobs[i];if(j->state!=2 || m->sent_at!=j->serial || m->server_slot!=j->slot)continue;
        if(m->kind==NE_TRANSFER){j->bytes=m->a_before;j->total=m->a_interval;transfer_caption(m->a_before,m->a_interval,j->started,amiga_local_ms(),j->status,sizeof(j->status));if(transfers_win)transfers_progress();return 1;}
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
        j->finished=amiga_local_ms();transfer_history_save(j);
        set_status(j->status);transfers_start();return 1;
    }return 0;
}
static void transfers_handle(void)
{
    ULONG r;UWORD code;if(!transfers_win)return;
    while(transfers_obj && (r=RA_HandleInput(transfers_obj,&code))!=WMHI_LASTMSG){int id=r&WMHI_GADGETMASK;TransferJob *j;
        if((r&WMHI_CLASSMASK)==WMHI_CLOSEWINDOW || ((r&WMHI_CLASSMASK)==WMHI_RAWKEY && (r&WMHI_KEYMASK)==0x45) || ((r&WMHI_CLASSMASK)==WMHI_GADGETUP && id==826)){transfers_close();return;}
        if((r&WMHI_CLASSMASK)!=WMHI_GADGETUP)continue;
        if(id>=830 && id<=832){transfers_view=id-830;transfers_count=0;transfers_rows();continue;}
        if(id==833){ar_strlcpy(transfers_filter,str_of(transfers_find),sizeof(transfers_filter));transfers_count=0;transfers_rows();continue;}
        if(id==834){transfer_history_clear();transfers_rows();continue;}
        j=transfers_selected();if(!j)continue;
        if(id==820){transfers_progress();continue;}
        if(id==822){if(j->state==1){netmsg_free(j->queued);j->queued=NULL;j->state=5;strcpy(j->status,"Cancelled before starting");}else if(j->state==2){worker_cancel_transfer(j->slot,j->serial);strcpy(j->status,"Cancelling...");}}
        if(id==823)transfers_retry(j);
        if(id==827 && j->state){char details[1100];snprintf(details,sizeof(details),"%s\n\nDestination: %s\nHTTP: %d; local DOS error: %d\nThe destination is retained for explicit download retry.",j->status,j->path,j->http_status,j->dos_error);request("Transfer details",details);}
        if(id==824 && j->state)clipboard_write(j->path);
        if(id==835 && j->state){char drawer[512],*part;struct Library *WorkbenchBase=OpenLibrary("workbench.library",44);ar_strlcpy(drawer,j->path,sizeof(drawer));part=FilePart(drawer);if(part && part>drawer)*part=0;else drawer[0]=0;if(!WorkbenchBase || !drawer[0] || !OpenWorkbenchObjectA(drawer,NULL))request("Destination",j->path);if(WorkbenchBase)CloseLibrary(WorkbenchBase);}
        if(id==825 && j->state==3 && j->kind==NC_DOWNLOAD && j->image && transfers_identity(j))launch_image_viewer(j->path);
        if(j->state==5){j->finished=amiga_local_ms();transfer_history_save(j);}
        transfers_rows();
    }
}
static void transfers_shutdown(void)
{
    int i;transfers_close();for(i=0;i<TRANSFER_JOBS;i++){TransferJob *j=&transfer_jobs[i];if(j->state==2)worker_cancel_transfer(j->slot,j->serial);if(j->queued)netmsg_free(j->queued);j->queued=NULL;if(j->state==1 || j->state==2){j->state=5;j->finished=amiga_local_ms();strcpy(j->status,"Cancelled when AmiRocket closed");transfer_history_save(j);}}transfers_ready=0;
}
