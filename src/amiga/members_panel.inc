/* On-demand paged members sidebar; no automatic member polling. */
static void members_rows(const char *text)
{
    const char *p=text?text:"";side_clear(&G.member_view);
    while(*p && G.member_view.n<50){const char *end=strchr(p,'\n'),*a=strchr(p,'\t'),*b=a?strchr(a+1,'\t'):NULL;SRow *row;char user[96],name[96],status[16];Buf label;
        if(!end)end=p+strlen(p);
        if(!a||!b||a>=end||b>=end)break;
        snprintf(user,sizeof(user),"%.*s",(int)(a-p),p);snprintf(name,sizeof(name),"%.*s",(int)(b-a-1),a+1);snprintf(status,sizeof(status),"%.*s",(int)(end-b-1),b+1);
        row=side_add(&G.member_view);if(!row)break;row->kind=SR_ROOM;row->is_dm=1;
        ar_strlcpy(row->avatar_user,user,sizeof(row->avatar_user));row->presence=!strcmp(status,"online")?1:!strcmp(status,"away")?2:!strcmp(status,"busy")?3:0;
        buf_init(&label);utf8_to_latin1(&label,user,0);if(name[0]&&strcmp(name,user)){buf_puts(&label," - ");utf8_to_latin1(&label,name,0);}ar_strlcpy(row->label,buf_str(&label),sizeof(row->label));buf_free(&label);
        p=*end?end+1:end;
    }
}
static void members_info(const char *text)
{ar_strlcpy(G.member_caption,text?text:"",sizeof(G.member_caption));if(G.win&&G.g[G_MEMBERINFO])SetGadgetAttrs((struct Gadget *)G.g[G_MEMBERINFO],G.win,NULL,GA_Text,(ULONG)G.member_caption,TAG_END);}
static const char *member_modes[]={"Members","Search","Mentions","Files","Room info"};
static void members_detail(const char *text)
{
    Buf latin;if(!G.win||!G.g[G_MEMBERDETAIL])return;buf_init(&latin);utf8_to_latin1(&latin,text?text:"",1);
    SetGadgetAttrs((struct Gadget *)G.g[G_MEMBERDETAIL],G.win,NULL,GA_TEXTEDITOR_Contents,(ULONG)buf_str(&latin),TAG_END);buf_free(&latin);
}
/* Keep server field order while giving each profile field room to breathe. */
static void members_profile_detail(const char *text)
{
    Buf formatted;const char *p=text?text:"";buf_init(&formatted);
    while(*p){const char *end=strchr(p,'\n');if(!end)end=p+strlen(p);
        if(end>p){buf_append(&formatted,p,end-p);buf_puts(&formatted,"\n\n");}
        p=*end?end+1:end;
    }
    members_detail(buf_str(&formatted));buf_free(&formatted);
}
static void members_controls(void)
{
    int selected=G.member_profile_only||(G.member_selected>=0&&G.member_selected<G.member_view.n)||(G.member_mode==0&&G.member_user[0]);
    if(!G.win)return;
    if(G.g[G_MEMBERRETRY])SetGadgetAttrs((struct Gadget *)G.g[G_MEMBERRETRY],G.win,NULL,GA_Disabled,G.member_pending||!G.connected,TAG_END);
    if(G.g[G_MEMBERACTION])SetGadgetAttrs((struct Gadget *)G.g[G_MEMBERACTION],G.win,NULL,GA_Disabled,!selected||G.member_mode==4,TAG_END);
    if(G.g[G_MEMBERDM])SetGadgetAttrs((struct Gadget *)G.g[G_MEMBERDM],G.win,NULL,GA_Disabled,!selected||G.member_mode!=0||!G.member_user[0],TAG_END);
    if(G.g[G_MEMBEROPEN])SetGadgetAttrs((struct Gadget *)G.g[G_MEMBEROPEN],G.win,NULL,GA_Disabled,!selected||G.member_mode!=3,TAG_END);
    if(G.g[G_MEMBERSAVE])SetGadgetAttrs((struct Gadget *)G.g[G_MEMBERSAVE],G.win,NULL,GA_Disabled,!selected||G.member_mode!=3,TAG_END);
}
static void members_clear(void)
{members_rows("");rc_msglist_free(&G.member_results);G.member_selected=-1;G.member_user[0]=0;members_detail("");members_controls();}
static int members_current(void)
{return G.members_visible&&G.connected&&!G.offline_view&&!G.server_view&&G.member_slot==G.active_server&&!strcmp(G.member_rid,G.cur_rid);}
static void members_request(int reset)
{
    NetMsg *m;Buf filter;int kind=G.member_mode==0?NC_MEMBERS:G.member_mode==1?NC_ROOM_SEARCH:G.member_mode==2?NC_ROOM_MENTIONS:G.member_mode==3?NC_ROOM_FILES:NC_ROOM_INFO;
    if(!G.members_visible)return;
    if(!G.connected||!G.cur_rid[0]||G.offline_view||G.server_view){
        G.member_serial++;G.member_loaded=G.member_pending=0;members_clear();G.member_total=0;
        G.member_slot=G.active_server;ar_strlcpy(G.member_rid,G.cur_rid,sizeof(G.member_rid));
        members_info("Connect and select a room");mark_dirty(DIRTY_SIDE);return;
    }
    if(reset)G.member_offset=0;
    G.member_serial++;ar_strlcpy(G.member_rid,G.cur_rid,sizeof(G.member_rid));G.member_slot=G.active_server;
    G.member_loaded=0;G.member_pending=1;members_clear();G.member_total=0;
    if(G.g[G_MEMBERPREV])SetGadgetAttrs((struct Gadget *)G.g[G_MEMBERPREV],G.win,NULL,GA_Disabled,TRUE,TAG_END);
    if(G.g[G_MEMBERNEXT])SetGadgetAttrs((struct Gadget *)G.g[G_MEMBERNEXT],G.win,NULL,GA_Disabled,TRUE,TAG_END);
    if(G.g[G_MEMBERFILTER])SetGadgetAttrs((struct Gadget *)G.g[G_MEMBERFILTER],G.win,NULL,GA_Disabled,G.member_mode==2||G.member_mode==4,TAG_END);
    if(G.g[G_MEMBERONLINE])SetGadgetAttrs((struct Gadget *)G.g[G_MEMBERONLINE],G.win,NULL,GA_Disabled,G.member_mode!=0,TAG_END);
    if(G.member_mode==1&&!G.member_filter[0]){G.member_loaded=1;G.member_pending=0;members_info("Enter text; press Enter");mark_dirty(DIRTY_SIDE);return;}
    members_info(G.member_mode==0?"Loading members...":G.member_mode==3?"Loading attachments...":"Loading...");m=netmsg_new(kind);if(!m){G.member_loaded=1;G.member_pending=0;members_info("Not enough memory");return;}
    buf_init(&filter);latin1_to_utf8(&filter,G.member_filter);m->a_rid=ar_strdup(G.cur_rid);m->a_text=buf_detach(&filter);m->a_before=G.member_serial;m->a_interval=G.member_offset;m->a_background=G.member_online;m->a_verify=G.member_mode;
    if(!m->a_rid||!m->a_text){netmsg_free(m);G.member_loaded=1;G.member_pending=0;members_info("Not enough memory");return;}send_cmd(m);mark_dirty(DIRTY_CHAT|DIRTY_SIDE);
}
static void members_ensure(void)
{
    if(!G.members_visible)return;
    if(G.member_profile_only){
        if(!G.connected||G.offline_view||G.server_view||G.member_slot!=G.active_server||strcmp(G.member_rid,G.cur_rid)){G.member_serial++;G.member_loaded=1;G.member_pending=0;G.member_user[0]=0;members_info("Conversation changed");members_detail("Use Members to return to the current room's member list.");members_controls();}
        else if(!G.member_loaded&&!G.member_pending&&G.member_user[0])members_action(0);
        return;
    }
    if(!G.connected||!G.cur_rid[0]||G.offline_view||G.server_view){if(G.member_view.n||G.member_loaded||G.member_pending)members_request(1);return;}
    if(G.member_slot!=G.active_server||strcmp(G.member_rid,G.cur_rid)||(!G.member_loaded&&!G.member_pending))members_request(1);
}
static const char *member_file_type(const RcAttachment *a)
{
    const char *ext=a&&a->title?strrchr(a->title,'.'):NULL;if(a&&a->image)return "IMG";
    if(!ext)return "FILE";
    if(!ar_strcasecmp(ext,".pdf"))return "PDF";
    if(!ar_strcasecmp(ext,".lha")||!ar_strcasecmp(ext,".zip")||!ar_strcasecmp(ext,".gz"))return "ARC";
    if(!ar_strcasecmp(ext,".mp3")||!ar_strcasecmp(ext,".wav")||!ar_strcasecmp(ext,".mod")||!ar_strcasecmp(ext,".8svx"))return "SND";
    if(!ar_strcasecmp(ext,".txt")||!ar_strcasecmp(ext,".md")||!ar_strcasecmp(ext,".c"))return "TXT";
    return "FILE";
}
static void members_result_rows(void)
{
    int i;side_clear(&G.member_view);
    for(i=0;i<G.member_results.count;i++){
        RcMsg *m=&G.member_results.items[i];SRow *row=side_add(&G.member_view);Buf text;int j;if(!row)break;
        row->kind=SR_ROOM;row->glyph=G.member_mode==3?'*':'>';buf_init(&text);
        if(G.member_mode==3&&m->file_count){char size[48],date[16];buf_printf(&text,"[%s] ",member_file_type(&m->files[0]));utf8_to_latin1(&text,m->files[0].title,0);view_file_size(size,sizeof(size),m->files[0].size);buf_printf(&text," (%s)",size);if(m->ts_ms){ms_format_date(m->ts_ms-G.tz_ms,date);buf_printf(&text," - %s",date);}}
        else{utf8_to_latin1(&text,m->username?m->username:"?",0);buf_puts(&text,": ");utf8_to_latin1(&text,m->text?m->text:"",0);}
        ar_strlcpy(row->label,buf_str(&text),sizeof(row->label));for(j=0;row->label[j];j++)if((unsigned char)row->label[j]<32)row->label[j]=' ';buf_free(&text);
    }
}
static void members_reply(NetMsg *m)
{
    char text[96];if(!G.win||!G.g[G_MEMBERPANEL]||!G.members_visible||m->server_slot!=G.active_server||m->server_generation!=G.servers[G.active_server].generation||m->a_before!=G.member_serial||strcmp(m->a_rid?m->a_rid:"",G.cur_rid)||m->a_verify!=G.member_mode)return;
    G.member_loaded=1;G.member_pending=0;G.member_deadline=0;
    if(m->rc!=RC_OK){members_info(m->http_status==403?"Not permitted by server":"Could not load this view");members_detail("The server did not return this information. Check connection, endpoint support and permissions, then choose Retry.");members_controls();return;}
    if(m->kind==NC_PROFILE||m->kind==NC_ROOM_INFO){if(m->kind==NC_PROFILE)members_profile_detail(m->members);else members_detail(m->members);members_info(m->kind==NC_PROFILE?"Member profile":"Room information");members_controls();return;}
    if(m->kind==NC_ROOM_CONTEXT){Buf context;int i;buf_init(&context);
        for(i=0;i<m->msgs.count;i++){RcMsg *entry=&m->msgs.items[i];char day[16],time[8];ms_format_date(entry->ts_ms-G.tz_ms,day);ms_format_hm(entry->ts_ms-G.tz_ms,time);buf_printf(&context,"%s%s %s %s\n%s\n\n",m->a_uid&&entry->id&&!strcmp(m->a_uid,entry->id)?">>> RESULT <<< ":"",day,time,entry->username?entry->username:"?",entry->text?entry->text:"");}
        members_detail(buf_str(&context));buf_free(&context);members_info("Surrounding conversation");return;
    }
    if(m->kind==NC_MEMBERS||m->kind==0)members_rows(m->members);
    else{rc_msglist_free(&G.member_results);G.member_results=m->msgs;rc_msglist_init(&m->msgs);members_result_rows();}
    G.member_total=m->a_interval;
    if(!G.member_view.n){members_info(G.member_mode==0?(G.member_online?"No online members":"No matching members"):G.member_mode==3?"No matching attachments":"No results");members_detail(G.member_mode==0&&G.member_online?"No online members were returned. Turn off Online only to show everyone, or choose Retry to refresh.":"Try a different search, or choose Retry to refresh this view.");}
    else{snprintf(text,sizeof(text),"%s %d-%d / %d",member_modes[G.member_mode],G.member_view.n?G.member_offset+1:0,G.member_offset+G.member_view.n,G.member_total);members_info(text);}
    if(G.g[G_MEMBERPREV])SetGadgetAttrs((struct Gadget *)G.g[G_MEMBERPREV],G.win,NULL,GA_Disabled,G.member_offset==0,TAG_END);
    if(G.g[G_MEMBERNEXT])SetGadgetAttrs((struct Gadget *)G.g[G_MEMBERNEXT],G.win,NULL,GA_Disabled,G.member_offset+G.member_view.n>=G.member_total,TAG_END);
    members_controls();mark_dirty(DIRTY_SIDE);
}
static void members_action(int action)
{
    NetMsg *m;RcMsg *hit;
    if(!members_current()||((G.member_selected<0||G.member_selected>=G.member_view.n)&&!(G.member_mode==0&&G.member_user[0])))return;
    if(G.member_mode==3){if(G.member_selected>=G.member_results.count)return;hit=&G.member_results.items[G.member_selected];if(!hit->file_count)return;
        if((action==0||action==2)&&hit->files[0].image)open_external_file(&hit->files[0]);else if(action==0||action==2||action==3)download_file(&hit->files[0]);return;}
    if(G.member_mode==0){
        if(!G.member_user[0])return;
        m=netmsg_new(action==1?NC_CREATE_ROOM:NC_PROFILE);if(!m)return;
        if(action==1){m->a_user=ar_strdup("d");m->a_text=ar_strdup("");m->a_pass=ar_strdup(G.member_user);if(!m->a_user||!m->a_text||!m->a_pass){netmsg_free(m);return;}send_cmd(m);return;}
        m->a_user=ar_strdup(G.member_user);
    }else if((G.member_mode==1||G.member_mode==2)&&G.member_selected<G.member_results.count){hit=&G.member_results.items[G.member_selected];m=netmsg_new(NC_ROOM_CONTEXT);if(!m)return;m->a_uid=ar_strdup(hit->id);m->sent_at=hit->ts_ms;if(!m->a_uid){netmsg_free(m);return;}}
    else return;
    m->a_rid=ar_strdup(G.cur_rid);m->a_before=++G.member_serial;m->a_verify=G.member_mode;
    if(!m->a_rid||(m->kind==NC_PROFILE&&!m->a_user)){netmsg_free(m);return;}G.member_pending=1;G.member_deadline=amiga_local_ms()+30000;members_detail("Loading details...");members_info("Loading details...");if(G.running_client)send_cmd(m);else{netmsg_free(m);G.member_pending=0;}
}
static void members_click(int x,int y)
{
    int i,row=side_hit(&G.member_view,y);Buf detail;(void)x;
    if(!members_current()||row<0||row>=G.member_view.n)return;
    G.member_serial++;G.member_pending=0;G.member_selected=row;for(i=0;i<G.member_view.n;i++)G.member_view.r[i].selected=i==row;
    G.member_user[0]=0;
    if(G.member_mode==0){ar_strlcpy(G.member_user,G.member_view.r[row].avatar_user,sizeof(G.member_user));members_controls();members_action(0);}
    else if(row<G.member_results.count){RcMsg *m=&G.member_results.items[row];buf_init(&detail);
        if(G.member_mode==3&&m->file_count){char size[48],date[16]="Not reported",time[8]="";view_file_size(size,sizeof(size),m->files[0].size);if(m->ts_ms){ms_format_date(m->ts_ms-G.tz_ms,date);ms_format_hm(m->ts_ms-G.tz_ms,time);}buf_printf(&detail,"%s\nType: %s  Size: %s\nShared by: %s\nDate: %s %s\n\nOpen views images; Save uses the transfer manager.\n",m->files[0].title?m->files[0].title:"Attachment",member_file_type(&m->files[0]),size,m->username?m->username:"not reported",date,time);}
        else buf_printf(&detail,"%s\n\n%s\n",m->username?m->username:"?",m->text?m->text:"");
        members_detail(buf_str(&detail));buf_free(&detail);members_controls();
    }
    mark_dirty(DIRTY_SIDE);
}
static void members_mode(int mode);
static void members_open(int mode);
static Object *members_build(void)
{
    Object *root,*actions;int i;
    int optional[]={G_MEMBERFILTER,G_MEMBERONLINE,G_MEMBERACTION,G_MEMBERDM,G_MEMBEROPEN,G_MEMBERSAVE,G_MEMBERLIST,G_MEMBERSCROLL,G_MEMBERPREV,G_MEMBERNEXT,G_MEMBERAVATAR};
    if(!G.member_online_set){G.member_online=1;G.member_online_set=1;}
    for(i=0;i<11;i++)G.g[optional[i]]=NULL;
    root=VLayoutObject,LAYOUT_SpaceOuter,TRUE,LAYOUT_Label,(ULONG)(G.member_profile_only?"Profile":member_modes[G.member_mode]),LAYOUT_BevelStyle,BVS_GROUP,End;
    if(!root)return NULL;
    if(!G.member_profile_only&&(G.member_mode==0||G.member_mode==1||G.member_mode==3)){
        SetAttrs(root,LAYOUT_AddChild,(ULONG)(G.g[G_MEMBERFILTER]=mk_string(G_MEMBERFILTER,G.member_filter,96,0)),CHILD_WeightedHeight,0,TAG_END);
    }
    if(G.member_mode==0&&!G.member_profile_only)SetAttrs(root,LAYOUT_AddChild,(ULONG)(G.g[G_MEMBERONLINE]=panel_check(G_MEMBERONLINE,"Online only",G.member_online)),CHILD_WeightedHeight,0,TAG_END);
    SetAttrs(root,LAYOUT_AddChild,(ULONG)(G.g[G_MEMBERINFO]=panel_button(G_MEMBERINFO,member_modes[G.member_mode])),CHILD_WeightedHeight,0,TAG_END);
    if(G.member_mode!=4&&!G.member_profile_only)SetAttrs(root,LAYOUT_AddChild,(ULONG)(HLayoutObject,LAYOUT_SpaceOuter,FALSE,LAYOUT_InnerSpacing,0,
        LAYOUT_AddChild,G.g[G_MEMBERLIST]=SpaceObject,GA_ID,G_MEMBERLIST,SPACE_MinWidth,40,SPACE_MinHeight,16,GA_ReadOnly,TRUE,SPACE_Transparent,TRUE,SPACE_RenderHook,(ULONG)&G.render_hook,End,
        LAYOUT_AddChild,G.g[G_MEMBERSCROLL]=ScrollerObject,GA_ID,G_MEMBERSCROLL,GA_RelVerify,TRUE,SCROLLER_Orientation,SORIENT_VERT,SCROLLER_Arrows,TRUE,End,CHILD_WeightedWidth,0,
    End),TAG_END);
    if(G.member_mode==0)SetAttrs(root,LAYOUT_AddChild,(ULONG)(VLayoutObject,LAYOUT_SpaceOuter,FALSE,LAYOUT_InnerSpacing,6,
        LAYOUT_AddChild,G.g[G_MEMBERAVATAR]=SpaceObject,SPACE_MinWidth,48,SPACE_MinHeight,56,GA_ReadOnly,TRUE,SPACE_Transparent,TRUE,SPACE_RenderHook,(ULONG)&G.render_hook,End,CHILD_WeightedHeight,0,
        LAYOUT_AddChild,G.g[G_MEMBERDETAIL]=TextEditorObject,GA_TEXTEDITOR_ReadOnly,TRUE,GA_TEXTEDITOR_FixedFont,FALSE,End,CHILD_MinHeight,64,
        End),CHILD_WeightedHeight,30,TAG_END);
    else SetAttrs(root,LAYOUT_AddChild,(ULONG)(G.g[G_MEMBERDETAIL]=TextEditorObject,GA_TEXTEDITOR_ReadOnly,TRUE,GA_TEXTEDITOR_FixedFont,FALSE,End),CHILD_MinHeight,64,CHILD_WeightedHeight,30,TAG_END);
    actions=HLayoutObject,LAYOUT_SpaceOuter,FALSE,End;
    if(G.member_mode==0){SetAttrs(actions,LAYOUT_AddChild,(ULONG)(G.g[G_MEMBERACTION]=panel_button(G_MEMBERACTION,G.member_profile_only?"Members":"Profile")),LAYOUT_AddChild,(ULONG)(G.g[G_MEMBERDM]=panel_button(G_MEMBERDM,"Direct message")),TAG_END);}
    else if(G.member_mode==3){SetAttrs(actions,LAYOUT_AddChild,(ULONG)(G.g[G_MEMBEROPEN]=panel_button(G_MEMBEROPEN,"Open")),LAYOUT_AddChild,(ULONG)(G.g[G_MEMBERSAVE]=panel_button(G_MEMBERSAVE,"Save")),TAG_END);}
    else if(G.member_mode!=4)SetAttrs(actions,LAYOUT_AddChild,(ULONG)(G.g[G_MEMBERACTION]=panel_button(G_MEMBERACTION,"View conversation")),TAG_END);
    if(G.member_mode!=4)SetAttrs(root,LAYOUT_AddChild,(ULONG)actions,CHILD_WeightedHeight,0,TAG_END);else DisposeObject(actions);
    if(G.member_mode==4||G.member_profile_only)SetAttrs(root,LAYOUT_AddChild,(ULONG)panel_button(G_MEMBERCLOSE,"Close"),CHILD_WeightedHeight,0,TAG_END);
    else SetAttrs(root,LAYOUT_AddChild,(ULONG)(HLayoutObject,LAYOUT_SpaceOuter,FALSE,
        LAYOUT_AddChild,G.g[G_MEMBERPREV]=panel_button(G_MEMBERPREV,"Prev"),
        LAYOUT_AddChild,G.g[G_MEMBERNEXT]=panel_button(G_MEMBERNEXT,"Next"),
        LAYOUT_AddChild,panel_button(G_MEMBERCLOSE,"Close"),End),CHILD_WeightedHeight,0,TAG_END);
    SetAttrs(root,LAYOUT_AddChild,(ULONG)(G.g[G_MEMBERRETRY]=panel_button(G_MEMBERRETRY,"Retry / refresh")),CHILD_WeightedHeight,0,TAG_END);
    return root;
}
static void members_attach(void)
{
    Object *panel=members_build();if(!panel)return;
    G.g[G_MEMBERPANEL]=panel;
    {int percent=atoi(prefs_extra(&G.prefs,"workspace.members_percent","28"));
     if(percent<20)percent=20;
     if(percent>45)percent=45;
     SetAttrs(G.g[G_CHATROW],LAYOUT_AddChild,(ULONG)panel,CHILD_MinWidth,240,CHILD_WeightedWidth,percent*100/(100-percent),TAG_END);}
    if(!RethinkLayout((struct Gadget *)G.g[0],G.win,NULL,TRUE)){
        SetAttrs(G.g[G_CHATROW],LAYOUT_RemoveChild,(ULONG)panel,TAG_END);G.g[G_MEMBERPANEL]=NULL;G.members_visible=0;
        RethinkLayout((struct Gadget *)G.g[0],G.win,NULL,TRUE);set_status("Enlarge the window to make room for this sidebar");
    }
}
static void members_toggle(void)
{
    if(G.g[G_MEMBERPANEL]){remember_window();window_cleanup_trace("QA inspector remove begin\n");SetAttrs(G.g[G_CHATROW],LAYOUT_RemoveChild,(ULONG)G.g[G_MEMBERPANEL],TAG_END);window_cleanup_trace("QA inspector removed\n");G.g[G_MEMBERPANEL]=NULL;G.members_visible=0;G.member_loaded=G.member_pending=0;G.member_serial++;rc_msglist_free(&G.member_results);}
    else{G.members_visible=1;G.member_mode=0;G.member_profile_only=0;members_attach();if(G.g[G_MEMBERPANEL])members_request(1);}
    window_cleanup_trace("QA inspector relayout\n");G.chat.width=0;RethinkLayout((struct Gadget *)G.g[0],G.win,NULL,TRUE);window_cleanup_trace("QA inspector refresh\n");RefreshGList((struct Gadget *)G.g[0],G.win,NULL,1);window_cleanup_trace("QA inspector done\n");mark_dirty(DIRTY_SIDE|DIRTY_CHAT|DIRTY_HEADER);
}

/* Header actions switch the inspector to a focused view. Clicking its active
 * icon closes it; controls belonging to other views are never crowded in. */
static void members_open(int mode)
{
    if(mode<0||mode>4||!G.win)return;
    if(G.g[G_MEMBERPANEL]&&G.member_mode==mode&&!G.member_profile_only){members_toggle();return;}
    if(G.g[G_MEMBERPANEL])members_toggle();
    G.member_mode=mode;G.member_profile_only=0;G.member_filter[0]=0;G.members_visible=1;members_attach();
    if(G.g[G_MEMBERPANEL])members_request(1);
    window_cleanup_trace("QA inspector relayout\n");G.chat.width=0;RethinkLayout((struct Gadget *)G.g[0],G.win,NULL,TRUE);window_cleanup_trace("QA inspector refresh\n");RefreshGList((struct Gadget *)G.g[0],G.win,NULL,1);window_cleanup_trace("QA inspector done\n");mark_dirty(DIRTY_SIDE|DIRTY_CHAT|DIRTY_HEADER);
}
static void members_mode(int mode){members_open(mode);}

static void members_profile(const char *user)
{
    char name[96];if(!user||!*user||!G.connected||G.offline_view||G.server_view)return;ar_strlcpy(name,user,sizeof(name));
    if(G.g[G_MEMBERPANEL])members_toggle();
    G.members_visible=1;G.member_mode=0;G.member_profile_only=1;members_attach();
    if(!G.g[G_MEMBERPANEL])return;
    G.member_slot=G.active_server;ar_strlcpy(G.member_rid,G.cur_rid,sizeof(G.member_rid));ar_strlcpy(G.member_user,name,sizeof(G.member_user));G.member_selected=-1;G.member_loaded=0;members_controls();members_action(0);mark_dirty(DIRTY_SIDE|DIRTY_CHAT);
}
static void members_retry(void)
{
    int i;if(!G.avatar_pending)for(i=0;i<G.avatar_count;i++)if((unsigned char)G.avatars[i].user[0]>2&&!G.avatars[i].bytes.len){G.avatars[i].attempted=0;G.avatars[i].failed=0;}
    if(G.member_user[0]&&G.member_mode==0)members_action(0);else members_request(0);
}

static void members_tick(void)
{
    if(!members_current()){G.member_deadline=0;return;}
    if(!G.members_visible || !G.member_pending || !G.member_deadline || amiga_local_ms()<G.member_deadline)return;
    G.member_pending=0;G.member_deadline=0;G.member_serial++;members_info("Details timed out; choose Retry");members_detail("The request did not complete. Your conversation is unchanged. Choose Retry to request these details again.");members_controls();mark_dirty(DIRTY_SIDE);
}
