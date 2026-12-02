/* Native UX polish: bounded local navigation, explicit actions, no auto-send. */
static const RcMsg *polish_selected(void)
{
    int i;if(!G.copy_chat||G.server_view||strcmp(G.copy_rid,G.cur_rid))return NULL;
    for(i=0;i<G.msgs.count;i++)if(!strcmp(G.msgs.items[i].id,G.copy_id))return &G.msgs.items[i];
    return NULL;
}
static int draft_has(int slot,const char *rid)
{
    char key[512];const char *uid;const ArDraft *d;
    if(!rid||!*rid||!G.drafts||slot<0||slot>=PREFS_SERVERS_MAX)return 0;
    if(slot==G.active_server&&!strcmp(rid,G.cur_rid)&&G.g[G_INPUT])return strspn(G.hook_buf," \t\r\n")!=strlen(G.hook_buf);
    uid=slot==G.active_server?G.presence_user_id:G.servers[slot].presence_user_id;if(!*uid)uid=G.prefs.servers[slot].user_id;
    snprintf(key,sizeof(key),"%s\n%s\n%s",G.multi?G.prefs.servers[slot].url:G.prefs.server,uid,rid);d=drafts_get(G.drafts,key);
    return d&&d->text&&strspn(d->text," \t\r\n")!=strlen(d->text);
}
static struct {int slot,generation;char rid[64],label[160];} nav_items[32];
static int nav_count,nav_cursor=-1,nav_replay;
static void navigation_record(const char *rid)
{
    const RcRoom *room;Buf name;int n;if(nav_replay||!rid||!*rid)return;
    if(nav_cursor>=0&&nav_items[nav_cursor].slot==G.active_server&&!strcmp(nav_items[nav_cursor].rid,rid)&&nav_items[nav_cursor].generation==G.servers[G.active_server].generation)return;
    nav_count=nav_cursor+1;if(nav_count==32){memmove(nav_items,nav_items+1,sizeof(nav_items[0])*31);nav_count=31;}
    n=nav_count++;nav_cursor=n;nav_items[n].slot=G.active_server;nav_items[n].generation=G.servers[G.active_server].generation;ar_strlcpy(nav_items[n].rid,rid,64);
    room=find_room(rid);buf_init(&name);utf8_to_latin1(&name,room?room->name:rid,0);snprintf(nav_items[n].label,160,"%s / %s",G.multi?server_display(G.active_server):G.host,buf_str(&name));buf_free(&name);
}
static int navigation_open(int slot,int generation,const char *rid)
{
    char target[64];const RcRoom *room;
    if(slot<0||slot>=PREFS_SERVERS_MAX||G.servers[slot].generation!=generation)return 0;
    if(!draft_checkpoint())return 0;
    ar_strlcpy(target,rid,sizeof(target));
    if(slot!=G.active_server)server_select(slot);
    if(G.active_server!=slot||!G.connected)return 0;
    room=find_room(target);if(!room)return 0;
    G.server_view=0;ar_strlcpy(G.cur_rid,target,sizeof(G.cur_rid));cmd_open_room(G.cur_rid);rooms_rebuild();return !strcmp(G.cur_rid,target);
}
static void navigation_go(int direction)
{
    int i;for(i=nav_cursor+direction;i>=0&&i<nav_count;i+=direction){int ok;nav_replay=1;ok=navigation_open(nav_items[i].slot,nav_items[i].generation,nav_items[i].rid);nav_replay=0;if(ok){nav_cursor=i;return;}}
    set_status(direction<0?"No earlier conversation":"No later conversation");
}
/* Shared bounded chooser. Native list supports arrows, Return and Escape. */
static long plugin_choose(void *context,const char *title,const char *items)
{
    struct List nodes;Object *root,*obj,*list,*filter;char names[64][180];int mapping[64],visible=0;struct Window *win;const char *p=items;int count=0,done=0,slot=G.active_server,generation=G.servers[slot].generation;long answer=-1;ULONG result,row=0;UWORD code;char rid[64];(void)context;
    if(!G.win||!items||strlen(items)>16384)return -1;
    ar_strlcpy(rid,G.cur_rid,sizeof(rid));NewList(&nodes);
    while(*p&&count<64){char label[180];struct Node *node;size_t n=strcspn(p,"\n");snprintf(label,sizeof(label),"%.*s",(int)n,p);node=AllocListBrowserNode(1,LBNA_Column,0,LBNCA_CopyText,TRUE,LBNCA_Text,(ULONG)label,TAG_END);if(!node)break;AddTail(&nodes,node);ar_strlcpy(names[count],label,sizeof(names[count]));mapping[count]=count;count++;p+=n;if(*p)p++;}
    if(!count){free_list(&nodes);return -1;}
    visible=count;root=VLayoutObject,LAYOUT_SpaceOuter,TRUE,LAYOUT_AddChild,filter=mk_string(963,"",95,0),CHILD_Label,panel_label("Find (Enter)"),CHILD_WeightedHeight,0,LAYOUT_AddChild,list=ListBrowserObject,GA_ID,960,GA_RelVerify,TRUE,GA_TabCycle,TRUE,LISTBROWSER_Labels,(ULONG)&nodes,LISTBROWSER_Selected,0,End,CHILD_MinHeight,160,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_AddChild,panel_button(961,"Choose"),LAYOUT_AddChild,panel_button(962,"Cancel"),End,CHILD_WeightedHeight,0,End;
    obj=panel_window(root,title?title:"Choose",520);win=obj?RA_OpenWindow(obj):NULL;
    if(!win){if(obj)DisposeObject(obj);free_list(&nodes);return -1;}G.panel_depth++;
#ifdef AR_WEBSITE_SCREENSHOTS
    website_polish_capture(win,"quick-switch");done=1;
#endif
    while(!done&&!G.quit){while((result=RA_HandleInput(obj,&code))!=WMHI_LASTMSG){int id=result&WMHI_GADGETMASK;
        if((result&WMHI_CLASSMASK)==WMHI_CLOSEWINDOW||((result&WMHI_CLASSMASK)==WMHI_RAWKEY&&code==0x45))done=1;
        if(((result&WMHI_CLASSMASK)==WMHI_GADGETUP&&id==961)||((result&WMHI_CLASSMASK)==WMHI_RAWKEY&&code==0x44)){GetAttr(LISTBROWSER_Selected,list,&row);if(row<(ULONG)visible)answer=mapping[row];done=1;}
        if((result&WMHI_CLASSMASK)==WMHI_GADGETUP&&id==962)done=1;
        if((result&WMHI_CLASSMASK)==WMHI_GADGETUP&&id==963){char query[96];int i;ar_strlcpy(query,str_of(filter),sizeof(query));SetGadgetAttrs((struct Gadget *)list,win,NULL,LISTBROWSER_Labels,~0UL,TAG_END);free_list(&nodes);visible=0;
            for(i=0;i<count;i++){const char *q=names[i];int match=!query[0];struct Node *node;while(!match&&*q){if(!ar_strncasecmp(q,query,strlen(query)))match=1;q++;}if(!match)continue;
                node=AllocListBrowserNode(1,LBNA_Column,0,LBNCA_CopyText,TRUE,LBNCA_Text,(ULONG)names[i],TAG_END);if(node){AddTail(&nodes,node);mapping[visible++]=i;}}
            SetGadgetAttrs((struct Gadget *)list,win,NULL,LISTBROWSER_Labels,(ULONG)&nodes,LISTBROWSER_Selected,0,TAG_END);}
        }
        if(slot!=G.active_server||generation!=G.servers[slot].generation||strcmp(rid,G.cur_rid)){answer=-1;done=1;}
        if(!done)panel_wait(obj);
    }
    SetAttrs(list,LISTBROWSER_Labels,~0UL,TAG_END);DisposeObject(obj);free_list(&nodes);G.panel_depth--;return answer;
}
static long plugin_selection_info(void *context,char *out,long size)
{
    const RcMsg *m=polish_selected();char date[16],time[8];Buf name;(void)context;if(!out||size<1||!m)return -1;
    ms_format_date(m->ts_ms-G.tz_ms,date);ms_format_hm(m->ts_ms-G.tz_ms,time);buf_init(&name);utf8_to_latin1(&name,m->username?m->username:"?",0);
    snprintf(out,size,"%s (%s %s)",buf_str(&name),date,time);buf_free(&name);return 0;
}
static void quick_popup(void)
{
    /* Recent history first, followed by every subscribed room. The existing
     * live sidebar filter remains available for full-text conversation lookup. */
    struct {int slot,generation;char rid[64];} choices[64];Buf labels;int count=0,i,s;long selected;buf_init(&labels);
    for(i=nav_count-1;i>=0&&count<24;i--){int j,duplicate=0;for(j=0;j<count;j++)if(choices[j].slot==nav_items[i].slot&&!strcmp(choices[j].rid,nav_items[i].rid))duplicate=1;
        if(duplicate||nav_items[i].generation!=G.servers[nav_items[i].slot].generation)continue;
        choices[count].slot=nav_items[i].slot;choices[count].generation=nav_items[i].generation;ar_strlcpy(choices[count++].rid,nav_items[i].rid,64);buf_printf(&labels,"Recent: %s\n",nav_items[i].label);}
    for(s=0;s<(G.multi?PREFS_SERVERS_MAX:1)&&count<64;s++){int slot=G.multi?s:G.active_server;const RcRoomList *rooms=slot==G.active_server?&G.rooms:&G.servers[slot].rooms;
        for(i=0;i<rooms->count&&count<64;i++){int j,duplicate=0;const RcRoom *r=&rooms->items[i];for(j=0;j<count;j++)if(choices[j].slot==slot&&!strcmp(choices[j].rid,r->rid))duplicate=1;if(duplicate)continue;
            choices[count].slot=slot;choices[count].generation=G.servers[slot].generation;ar_strlcpy(choices[count++].rid,r->rid,64);buf_printf(&labels,"%s / ",G.multi?server_display(slot):G.host);utf8_to_latin1(&labels,r->name,0);buf_printf(&labels,"%s\n",draft_has(slot,r->rid)?" [draft]":"");}}
    selected=plugin_choose(NULL,"Quick switch - recent conversations first",buf_str(&labels));if(selected>=0&&selected<count)navigation_open(choices[selected].slot,choices[selected].generation,choices[selected].rid);buf_free(&labels);
}
static void polish_react(const char *code)
{
    const RcMsg *target=polish_selected();NetMsg *m;if(!target||!G.connected||G.offline_view||G.inline_reaction_pending)return;
    m=netmsg_new(NC_REACT);if(!m)return;m->a_rid=ar_strdup(G.cur_rid);m->a_uid=ar_strdup(target->id);m->a_text=ar_strdup(code);m->a_interval=-1;m->a_verify=!rc_reaction_has(target,code,G.username);
    if(!m->a_rid||!m->a_uid||!m->a_text){netmsg_free(m);return;}G.inline_reaction_pending=1;send_cmd(m);
}
static void polish_quote(void)
{
    const RcMsg *m=polish_selected();Buf quote,plain,latin;char meta[160];const char *p;if(!m||plugin_selection_info(NULL,meta,sizeof(meta))<0)return;
    buf_init(&quote);buf_init(&plain);buf_init(&latin);md_to_plain(&plain,m->text?m->text:"");utf8_to_latin1(&latin,buf_str(&plain),0);buf_printf(&quote,"> %s:\n> ",meta);
    for(p=buf_str(&latin);*p;p++){buf_putc(&quote,*p);if(*p=='\n')buf_puts(&quote,"> ");}buf_puts(&quote,"\n");if(!quote.oom)plugin_insert(NULL,buf_str(&quote));buf_free(&quote);buf_free(&plain);buf_free(&latin);
}
static void message_strip_draw(struct IBox *box)
{
    struct RastPort *rp;struct TextFont *font;int i,width,y,count;const char *labels[]={"", "", "", "+ emoji","Quote","Reply","Copy","More"};const int compact[]={3,4,5,7};const RcMsg *selected=polish_selected();
    if(!selected||box->Height<=48)return;
    rp=G.win->RPort;font=rp->Font;SetFont(rp,G.scr->RastPort.Font);count=box->Width>=384?8:4;width=box->Width/count;y=box->Top+box->Height-24;
    for(i=0;i<count;i++){int index=count==8?i:compact[i],x=box->Left+i*width,n;const char *reaction=index==0?"thumbsup":index==1?"heart":"smile";int own=index<3&&rc_reaction_has(selected,reaction,G.username);
        SetAPen(rp,own?G.pens.accent:G.pens.side_sel);RectFill(rp,x,y,x+width-2,y+22);SetAPen(rp,own?G.pens.accent_text:G.pens.side_sel_text);Move(rp,x+3,y+15);
        if(index<3){int emoji=emoji_resolve_code(reaction,strlen(reaction));if(emoji>=0&&width>=18)view_emoji_sized(rp,&G.pens,x+(width-16)/2,y+3,emoji,16);}
        else{n=strlen(labels[index]);while(n&&TextLength(rp,labels[index],n)>width-6)n--;if(n)Text(rp,labels[index],n);}}
    SetFont(rp,font);
}
static int message_strip_hit(int x,int y,const struct IBox *box)
{
    int count,index;const int compact[]={4,5,6,8};if(!polish_selected()||box->Height<=48||box->Width<8||y<box->Height-24||y>=box->Height||x<0||x>=box->Width)return 0;
    count=box->Width>=384?8:4;index=x/(box->Width/count);if(index>=count)index=count-1;
    G.message_slot=G.active_server;G.message_generation=G.servers[G.active_server].generation;ar_strlcpy(G.message_target,G.copy_id,sizeof(G.message_target));ar_strlcpy(G.message_room,G.cur_rid,sizeof(G.message_room));G.message_pending=count==8?index+1:compact[index];return 1;
}
static void polish_actions(void)
{
    int action=G.message_pending;G.message_pending=0;
    if(action&&(G.message_slot!=G.active_server||G.message_generation!=G.servers[G.active_server].generation||strcmp(G.message_target,G.copy_id)||strcmp(G.message_room,G.cur_rid)))return;
    if(G.profile_pending[0]){char user[96];ar_strlcpy(user,G.profile_pending,sizeof(user));G.profile_pending[0]=0;if(G.profile_slot==G.active_server&&G.profile_generation==G.servers[G.active_server].generation&&!strcmp(G.profile_room,G.cur_rid))members_profile(user);}
    if(action==1)polish_react("thumbsup");else if(action==2)polish_react("heart");else if(action==3)polish_react("smile");
    else if(action==4)emoji_picker_reaction();else if(action==5)polish_quote();else if(action==6||action==8){G.action_focus_reply=action==6;message_actions();G.action_focus_reply=0;}else if(action==7)copy_message();
}
static void polish_diagnostics(void)
{
    Buf text;Object *root,*obj,*editor;struct Window *win;ULONG result;UWORD code;int done=0,i;ServerState *s=&G.servers[G.active_server];buf_init(&text);
    buf_printf(&text,"%s\n\n",s->connection_text);for(i=0;i<s->events.count;i++)buf_printf(&text,"%s\n",s->events.items[i].text?s->events.items[i].text:"");
    root=VLayoutObject,LAYOUT_SpaceOuter,TRUE,LAYOUT_AddChild,editor=TextEditorObject,GA_TEXTEDITOR_ReadOnly,TRUE,GA_TEXTEDITOR_Contents,(ULONG)buf_str(&text),End,CHILD_MinHeight,180,
        LAYOUT_AddChild,panel_button(966,"Close"),CHILD_WeightedHeight,0,End;obj=panel_window(root,"Connection diagnostics",600);win=obj?RA_OpenWindow(obj):NULL;
    if(!win){if(obj)DisposeObject(obj);buf_free(&text);return;}G.panel_depth++;
#ifdef AR_WEBSITE_SCREENSHOTS
    website_polish_capture(win,"connection-diagnostics");done=1;
#endif
    while(!done&&!G.quit){while((result=RA_HandleInput(obj,&code))!=WMHI_LASTMSG)if((result&WMHI_CLASSMASK)==WMHI_CLOSEWINDOW||((result&WMHI_CLASSMASK)==WMHI_GADGETUP&&(result&WMHI_GADGETMASK)==966))done=1;if(!done)panel_wait(obj);}DisposeObject(obj);G.panel_depth--;buf_free(&text);(void)editor;
}
#ifdef AR_GUI_QA
static int layout_test_close,layout_test_avatar;
#endif
static void polish_layout_settings(PrefsPanel *panel)
{
    Object *root,*obj,*compact,*side,*gap,*avatar;struct Window *win;char a[12],b[12],c[12];int done=0;ULONG result;UWORD code;
    snprintf(a,sizeof(a),"%d",atoi(prefs_extra(panel->plugin_draft,"workspace.sidebar","30")));snprintf(b,sizeof(b),"%d",atoi(prefs_extra(panel->plugin_draft,"workspace.message_gap","5")));snprintf(c,sizeof(c),"%d",atoi(prefs_extra(panel->plugin_draft,"workspace.avatar_percent","100")));
    root=VLayoutObject,LAYOUT_SpaceOuter,TRUE,LAYOUT_AddChild,compact=panel_check(970,"Compact preset",atoi(b)==2&&atoi(c)==65),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,side=mk_string(971,a,3,0),CHILD_Label,panel_label("Sidebar width % (15-65)"),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,gap=mk_string(972,b,2,0),CHILD_Label,panel_label("Message spacing (2-10)"),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,avatar=mk_string(973,c,4,0),CHILD_Label,panel_label("Chat avatar size % (50-100)"),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_AddChild,panel_button(974,"Stage layout"),LAYOUT_AddChild,panel_button(975,"Cancel"),End,CHILD_WeightedHeight,0,End;
    obj=panel_window(root,"Layout / density",440);win=obj?RA_OpenWindow(obj):NULL;if(!win){if(obj)DisposeObject(obj);return;}G.panel_depth++;
#ifdef AR_GUI_QA
    if(layout_test_close){layout_test_avatar=atoi(str_of(avatar));layout_test_close=0;done=1;}
#endif
#ifdef AR_WEBSITE_SCREENSHOTS
    website_polish_capture(win,"layout-density");done=1;
#endif
    while(!done&&!G.quit){while((result=RA_HandleInput(obj,&code))!=WMHI_LASTMSG){int id=result&WMHI_GADGETMASK;if((result&WMHI_CLASSMASK)==WMHI_CLOSEWINDOW)done=1;if((result&WMHI_CLASSMASK)!=WMHI_GADGETUP)continue;
        if(id==970){int small=checked(compact);SetGadgetAttrs((struct Gadget *)side,win,NULL,STRINGA_TextVal,(ULONG)(small?"24":"30"),TAG_END);SetGadgetAttrs((struct Gadget *)gap,win,NULL,STRINGA_TextVal,(ULONG)(small?"2":"5"),TAG_END);SetGadgetAttrs((struct Gadget *)avatar,win,NULL,STRINGA_TextVal,(ULONG)(small?"65":"100"),TAG_END);}
        if(id==975)done=1;
        if(id==974){int x=atoi(str_of(side)),y=atoi(str_of(gap)),z=atoi(str_of(avatar));if(x<15||x>65||y<2||y>10||z<50||z>100){request("Layout","Use values within the displayed ranges.");continue;}
            Prefs *staged=ar_malloc(sizeof(Prefs));if(!staged){request("Layout","Not enough memory to stage layout.");continue;}*staged=*panel->plugin_draft;if(prefs_set(staged,"workspace.sidebar",str_of(side))||prefs_set(staged,"workspace.message_gap",str_of(gap))||prefs_set(staged,"workspace.avatar_percent",str_of(avatar)))request("Layout","Settings capacity reached.");else{*panel->plugin_draft=*staged;done=1;}ar_free(staged);}}
        if(!done)panel_wait(obj);}
    DisposeObject(obj);G.panel_depth--;
}
