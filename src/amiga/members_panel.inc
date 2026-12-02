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
{if(G.win&&G.g[G_MEMBERINFO])SetGadgetAttrs((struct Gadget *)G.g[G_MEMBERINFO],G.win,NULL,GA_Text,(ULONG)text,TAG_END);}
static void members_request(int reset)
{
    NetMsg *m;if(!G.members_visible)return;
    if(!G.connected||!G.cur_rid[0]||G.offline_view||G.server_view){
        G.member_serial++;G.member_loaded=G.member_pending=0;members_rows("");G.member_total=0;
        G.member_slot=G.active_server;ar_strlcpy(G.member_rid,G.cur_rid,sizeof(G.member_rid));
        members_info("Connect and select a room");mark_dirty(DIRTY_SIDE);return;
    }
    if(reset)G.member_offset=0;
    G.member_serial++;ar_strlcpy(G.member_rid,G.cur_rid,sizeof(G.member_rid));G.member_slot=G.active_server;
    G.member_loaded=0;G.member_pending=1;
    members_rows("");members_info("Loading members...");m=netmsg_new(NC_MEMBERS);if(!m){G.member_loaded=1;G.member_pending=0;members_info("Not enough memory");return;}
    m->a_rid=ar_strdup(G.cur_rid);m->a_text=ar_strdup(G.member_filter);m->a_before=G.member_serial;m->a_interval=G.member_offset;m->a_background=G.member_online;
    if(!m->a_rid||!m->a_text){netmsg_free(m);G.member_loaded=1;G.member_pending=0;members_info("Not enough memory");return;}send_cmd(m);mark_dirty(DIRTY_CHAT|DIRTY_SIDE);
}
static void members_ensure(void)
{
    if(!G.members_visible)return;
    if(!G.connected||!G.cur_rid[0]||G.offline_view||G.server_view){if(G.member_view.n||G.member_loaded||G.member_pending)members_request(1);return;}
    if(G.member_slot!=G.active_server||strcmp(G.member_rid,G.cur_rid)||(!G.member_loaded&&!G.member_pending))members_request(1);
}
static void members_reply(NetMsg *m)
{
    char text[96];if(!G.members_visible||m->server_slot!=G.active_server||m->server_generation!=G.servers[G.active_server].generation||m->a_before!=G.member_serial||strcmp(m->a_rid?m->a_rid:"",G.cur_rid))return;
    G.member_loaded=1;G.member_pending=0;
    if(m->rc!=RC_OK){members_info(m->rc==RC_ERR_AUTH?"Members unavailable: access denied":"Could not load members");return;}
    members_rows(m->members);G.member_total=m->a_interval;
    snprintf(text,sizeof(text),"Members %d-%d / %d",G.member_view.n?G.member_offset+1:0,G.member_offset+G.member_view.n,G.member_total);members_info(text);
    SetGadgetAttrs((struct Gadget *)G.g[G_MEMBERPREV],G.win,NULL,GA_Disabled,G.member_offset==0,TAG_END);
    SetGadgetAttrs((struct Gadget *)G.g[G_MEMBERNEXT],G.win,NULL,GA_Disabled,G.member_offset+G.member_view.n>=G.member_total,TAG_END);
    mark_dirty(DIRTY_SIDE);
}
static Object *members_build(void)
{
    return VLayoutObject,LAYOUT_SpaceOuter,TRUE,LAYOUT_Label,(ULONG)"Members",LAYOUT_BevelStyle,BVS_GROUP,
        LAYOUT_AddChild,G.g[G_MEMBERFILTER]=mk_string(G_MEMBERFILTER,G.member_filter,96,0),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,G.g[G_MEMBERONLINE]=panel_check(G_MEMBERONLINE,"Online only",G.member_online),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,G.g[G_MEMBERINFO]=panel_button(G_MEMBERINFO,"Members"),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_SpaceOuter,FALSE,LAYOUT_InnerSpacing,0,
            LAYOUT_AddChild,G.g[G_MEMBERLIST]=SpaceObject,GA_ID,G_MEMBERLIST,SPACE_MinWidth,40,SPACE_MinHeight,16,GA_ReadOnly,TRUE,SPACE_Transparent,TRUE,SPACE_RenderHook,(ULONG)&G.render_hook,End,
            LAYOUT_AddChild,G.g[G_MEMBERSCROLL]=ScrollerObject,GA_ID,G_MEMBERSCROLL,GA_RelVerify,TRUE,SCROLLER_Orientation,SORIENT_VERT,SCROLLER_Arrows,TRUE,End,CHILD_WeightedWidth,0,
        End,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_SpaceOuter,FALSE,
            LAYOUT_AddChild,G.g[G_MEMBERPREV]=panel_button(G_MEMBERPREV,"Prev"),
            LAYOUT_AddChild,G.g[G_MEMBERNEXT]=panel_button(G_MEMBERNEXT,"Next"),
            LAYOUT_AddChild,panel_button(G_MEMBERCLOSE,"Close"),
        End,CHILD_WeightedHeight,0,
    End;
}
static void members_attach(void)
{
    Object *panel=members_build();if(!panel)return;
    G.g[G_MEMBERPANEL]=panel;
    SetAttrs(G.g[G_CHATROW],LAYOUT_AddChild,(ULONG)panel,CHILD_MinWidth,180,CHILD_MaxWidth,240,CHILD_WeightedWidth,0,TAG_END);
    if(!RethinkLayout((struct Gadget *)G.g[0],G.win,NULL,TRUE)){
        SetAttrs(G.g[G_CHATROW],LAYOUT_RemoveChild,(ULONG)panel,TAG_END);G.g[G_MEMBERPANEL]=NULL;G.members_visible=0;
        RethinkLayout((struct Gadget *)G.g[0],G.win,NULL,TRUE);request("Members","Enlarge the window to make room for the members sidebar.");
    }
}
static void members_toggle(void)
{
    if(G.g[G_MEMBERPANEL]){SetAttrs(G.g[G_CHATROW],LAYOUT_RemoveChild,(ULONG)G.g[G_MEMBERPANEL],TAG_END);G.g[G_MEMBERPANEL]=NULL;G.members_visible=0;G.member_loaded=G.member_pending=0;G.member_serial++;}
    else{G.members_visible=1;members_attach();if(G.g[G_MEMBERPANEL])members_request(1);}
    G.chat.width=0;RethinkLayout((struct Gadget *)G.g[0],G.win,NULL,TRUE);RefreshGList((struct Gadget *)G.g[0],G.win,NULL,1);mark_dirty(DIRTY_SIDE|DIRTY_CHAT|DIRTY_HEADER);
}
