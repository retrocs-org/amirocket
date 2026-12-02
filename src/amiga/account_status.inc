/* Explicit self-only status changes, bound to the workspace/account on opening. */
static struct {
    Object *obj,*info,*choice[4],*apply,*change,*message,*refresh;
    struct Window *win;
    int slot,generation,serial,busy,selected,confirmed,request_kind;
    ar_ms deadline;
    char uid[64];
} account_status;
static const char *account_status_names[]={"online","away","busy","offline"};
static int account_status_current(void)
{return account_status.win&&G.connected&&G.active_server==account_status.slot&&G.servers[account_status.slot].generation==account_status.generation&&!strcmp(G.presence_user_id,account_status.uid);}
static void account_status_info(const char *text)
{SetGadgetAttrs((struct Gadget *)account_status.info,account_status.win,NULL,GA_Text,(ULONG)text,TAG_END);}
static void account_status_select(int selected)
{
    int i;account_status.selected=selected;
    for(i=0;i<4;i++){SetGadgetAttrs((struct Gadget *)account_status.choice[i],account_status.win,NULL,GA_Selected,i==selected,TAG_END);RefreshGList((struct Gadget *)account_status.choice[i],account_status.win,NULL,1);}
}
static void account_status_reply(NetMsg *m)
{
    int i;
    if(!account_status.win||m->server_slot!=account_status.slot||m->server_generation!=account_status.generation||m->a_before!=account_status.serial||!account_status_current())return;
    account_status.busy=0;account_status.deadline=0;
    SetGadgetAttrs((struct Gadget *)account_status.refresh,account_status.win,NULL,GA_Disabled,FALSE,TAG_END);
    if(m->rc!=RC_OK){account_status_info(m->kind==NC_USER_STATUS_GET?"Could not read status; choose one to apply":"Failed / unconfirmed; choices retained");}
    else if(m->kind==NC_USER_STATUS_GET){int found=0;for(i=0;i<4;i++)if(m->a_pass&&!strcmp(m->a_pass,account_status_names[i])){account_status_select(i);found=1;}account_status_info(found?"Current status loaded; choose a status, then Apply":"Status unavailable; Refresh or choose one to apply");}
    else{account_status.confirmed=1;account_status_info("Status confirmed");{NetMsg *poll=netmsg_new(NC_PRESENCE);if(poll)server_send(account_status.slot,poll);}}
    SetGadgetAttrs((struct Gadget *)account_status.apply,account_status.win,NULL,GA_Disabled,account_status.selected<0,TAG_END);
}
static void account_status_request(int kind)
{
    NetMsg *m;ULONG change=0;STRPTR text=NULL;Buf utf8;
    if(account_status.busy||!account_status_current())return;
    if(kind==NC_USER_STATUS_SET&&account_status.selected<0)return;
    m=netmsg_new(kind);if(!m){account_status_info("Not enough memory");return;}
    m->a_uid=ar_strdup(account_status.uid);m->a_before=++account_status.serial;buf_init(&utf8);
    if(kind==NC_USER_STATUS_SET){
        m->a_pass=ar_strdup(account_status_names[account_status.selected]);GetAttr(GA_Selected,account_status.change,&change);
        if(change){GetAttr(STRINGA_TextVal,account_status.message,(ULONG *)&text);latin1_to_utf8(&utf8,text?(const char *)text:"");m->a_text=ar_strdup(buf_str(&utf8));}
    }
    if(!m->a_uid||(kind==NC_USER_STATUS_SET&&(!m->a_pass||(change&&!m->a_text)||utf8.oom))){netmsg_free(m);buf_free(&utf8);account_status_info("Not enough memory");return;}
    buf_free(&utf8);account_status.busy=1;account_status.request_kind=kind;account_status.deadline=amiga_local_ms()+30000;SetGadgetAttrs((struct Gadget *)account_status.refresh,account_status.win,NULL,GA_Disabled,TRUE,TAG_END);SetGadgetAttrs((struct Gadget *)account_status.apply,account_status.win,NULL,GA_Disabled,TRUE,TAG_END);
    account_status_info(kind==NC_USER_STATUS_GET?"Reading your status...":"Applying; waiting for confirmation...");server_send(account_status.slot,m);
}
static Object *account_status_build(void)
{
    Object *root;
    root=VLayoutObject,LAYOUT_SpaceOuter,TRUE,LAYOUT_VertSpacing,6,
        LAYOUT_AddChild,account_status.info=panel_button(860,"Your status for this workspace"),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,account_status.choice[0]=panel_check(861,"Online",0),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,account_status.choice[1]=panel_check(862,"Away",0),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,account_status.choice[2]=panel_check(863,"Busy",0),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,account_status.choice[3]=panel_check(864,"Invisible (offline)",0),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,account_status.change=panel_check(865,"Change custom message",0),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,account_status.message=mk_string(866,"",128,0),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,panel_text("Unchecked keeps your current message.\nChecked with empty text clears it.\nThe server may restrict Invisible status."),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,HLayoutObject,
            LAYOUT_AddChild,account_status.apply=panel_button(867,"Apply"),
            LAYOUT_AddChild,account_status.refresh=panel_button(869,"Refresh"),
            LAYOUT_AddChild,panel_button(868,"Cancel"),
        End,CHILD_WeightedHeight,0,
    End;
    return panel_window(root,"My status",460);
}
static void account_status_open(void)
{
    ULONG result;UWORD code;int done=0;
    if(!G.connected||!G.presence_user_id[0]){request("My status","Connect to a workspace first.");return;}
    if(account_status.win)return;
    account_status.slot=G.active_server;account_status.generation=G.servers[G.active_server].generation;ar_strlcpy(account_status.uid,G.presence_user_id,sizeof(account_status.uid));
    account_status.busy=account_status.confirmed=0;account_status.selected=-1;
    account_status.obj=account_status_build();account_status.win=account_status.obj?RA_OpenWindow(account_status.obj):NULL;
    if(!account_status.win){if(account_status.obj)DisposeObject(account_status.obj);return;}
    G.panel_depth++;account_status_request(NC_USER_STATUS_GET);
    while(!done&&!G.quit&&!account_status.confirmed){
        while((result=RA_HandleInput(account_status.obj,&code))!=WMHI_LASTMSG){
            switch(result&WMHI_CLASSMASK){
            case WMHI_CLOSEWINDOW:done=1;break;
            case WMHI_GADGETUP:{int id=result&WMHI_GADGETMASK;
                if(id>=861&&id<=864&&!account_status.busy){account_status_select(id-861);SetGadgetAttrs((struct Gadget *)account_status.apply,account_status.win,NULL,GA_Disabled,FALSE,TAG_END);}
                else if(id==867)account_status_request(NC_USER_STATUS_SET);
                else if(id==869)account_status_request(NC_USER_STATUS_GET);
                else if(id==868)done=1;
                break;}
            }
        }
        if(!account_status_current()){account_status_info("Workspace changed; close and reopen");SetGadgetAttrs((struct Gadget *)account_status.apply,account_status.win,NULL,GA_Disabled,TRUE,TAG_END);}
        if(!done&&!account_status.confirmed&&!G.quit)panel_wait(account_status.obj);
    }
    account_status.win=NULL;account_status.serial++;DisposeObject(account_status.obj);account_status.obj=NULL;G.panel_depth--;
}

static void account_status_tick(void)
{
    if(!account_status.win || !account_status.busy || !account_status.deadline || amiga_local_ms()<account_status.deadline)return;
    account_status.busy=0;account_status.deadline=0;account_status.serial++;
    account_status_info(account_status.request_kind==NC_USER_STATUS_GET?"Status read timed out; Refresh or choose a status":"Update unconfirmed; Refresh before trying again");
    SetGadgetAttrs((struct Gadget *)account_status.refresh,account_status.win,NULL,GA_Disabled,!account_status_current(),TAG_END);
    SetGadgetAttrs((struct Gadget *)account_status.apply,account_status.win,NULL,GA_Disabled,!account_status_current() || account_status.selected<0,TAG_END);
}
