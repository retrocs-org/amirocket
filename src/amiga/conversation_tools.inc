/* Search_FromTop can leave a zero-length mark on some native editor states.
 * Select the literal match explicitly, preserving the original message text. */
static void search_mark_literal(const char *text,int offset)
{
    const char *p=text;int x=0,y=0,n=strlen(G.search_query),at=0;
    if(!n || !text || !G.search_preview)return;
    while(*p){
        if(at>=offset && !ar_strncasecmp(p,G.search_query,n)){
            SetGadgetAttrs((struct Gadget *)G.search_preview,G.search_win,NULL,GA_TEXTEDITOR_CursorX,x,GA_TEXTEDITOR_CursorY,y,TAG_END);
            DoGadgetMethod((struct Gadget *)G.search_preview,G.search_win,NULL,GM_TEXTEDITOR_MarkText,NULL,x,y,x+n,y);return;
        }
        if(*p=='\n'){x=0;y++;}else x++;
        p++;at++;
    }
}
static void search_select(int selected)
{
    Buf text; RcMsg *m;
    if(selected<0 || selected>=G.search_results.count || !G.search_preview) return;
    G.search_context=0;
    G.search_selected=selected; m=&G.search_results.items[selected]; buf_init(&text); utf8_to_latin1(&text,m->text?m->text:"",1);
    SetGadgetAttrs((struct Gadget *)G.search_preview,G.search_win,NULL,GA_TEXTEDITOR_Contents,(ULONG)buf_str(&text),TAG_END);
    SetGadgetAttrs((struct Gadget *)G.search_info,G.search_win,NULL,GA_Text,(ULONG)G.search_caption,TAG_END);
    search_mark_literal(buf_str(&text),0);buf_free(&text);
}
static void search_back_to_results(void)
{
    if(!G.search_context)return;
    G.search_serial++;G.search_busy=0;search_select(G.search_selected);
}
/* Context stays separate from live messages, drafts and the sync cursor. */
static void search_context_request(void)
{
    NetMsg *m;RcMsg *hit;
    if(G.search_busy || G.search_selected<0 || G.search_selected>=G.search_results.count)return;
    if(G.search_generation!=G.servers[G.search_slot].generation){request("Search","Server profile changed; reopen Search.");return;}
    hit=&G.search_results.items[G.search_selected];m=netmsg_new(NC_CONTEXT);if(!m)return;
    m->a_rid=ar_strdup(G.search_room);m->a_uid=ar_strdup(hit->id);m->a_before=hit->ts_ms;m->a_interval=++G.search_serial;
    if(!m->a_rid || !m->a_uid){netmsg_free(m);return;}
    G.search_context=2;G.search_busy=1;SetGadgetAttrs((struct Gadget *)G.search_info,G.search_win,NULL,GA_Text,(ULONG)"Loading surrounding conversation...",TAG_END);server_send(G.search_slot,m);
}
static void on_search_context(NetMsg *m)
{
    Buf text;int i,line=0,hit_line=0,hit_offset=0,found=0;
    if(!G.search_active || m->server_slot!=G.search_slot || m->server_generation!=G.search_generation || G.search_generation!=G.servers[G.search_slot].generation || m->a_interval!=G.search_serial || strcmp(m->rid,G.search_room))return;
    G.search_busy=0;
    if(m->rc!=RC_OK){G.search_context=0;SetGadgetAttrs((struct Gadget *)G.search_info,G.search_win,NULL,GA_Text,(ULONG)G.search_caption,TAG_END);request_utf8("Conversation context",m->text[0]?m->text:rc_strerror(m->rc));return;}
    buf_init(&text);
    for(i=0;i<m->msgs.count;i++){
        RcMsg *item=&m->msgs.items[i];char date[16],hm[8];const char *t=item->text?item->text:"";
        int hit=m->a_uid && !strcmp(item->id,m->a_uid);if(hit){hit_line=line;hit_offset=text.len;found=1;}
        ms_format_date(item->ts_ms-G.tz_ms,date);ms_format_hm(item->ts_ms-G.tz_ms,hm);
        buf_printf(&text,"%s%s %s  ",hit?">>> SEARCH RESULT <<< ":"",date,hm);utf8_to_latin1(&text,item->username?item->username:"?",0);buf_puts(&text,"\n");utf8_to_latin1(&text,t,1);buf_puts(&text,"\n\n");line+=3;while(*t)if(*t++=='\n')line++;
    }
    if(text.oom){buf_free(&text);request("Conversation context","Not enough memory; search results retained.");return;}
    G.search_context=1;SetGadgetAttrs((struct Gadget *)G.search_preview,G.search_win,NULL,GA_TEXTEDITOR_Contents,(ULONG)buf_str(&text),GA_TEXTEDITOR_CursorY,hit_line,GA_TEXTEDITOR_CursorX,0,TAG_END);
    SetGadgetAttrs((struct Gadget *)G.search_info,G.search_win,NULL,GA_Text,(ULONG)(found?"Conversation context - marked result; Back to results preserves your page":"Result unavailable / deleted; surrounding context shown. Back to results"),TAG_END);if(found)search_mark_literal(buf_str(&text),hit_offset);buf_free(&text);
}
static void on_search(NetMsg *m)
{
    int i; struct Node *node;
    if(!G.search_active || m->server_slot!=G.search_slot || m->server_generation!=G.search_generation || G.search_generation!=G.servers[G.search_slot].generation ||
       m->a_before!=G.search_serial || strcmp(m->rid,G.search_room)) return;
    G.search_busy=0;
    if(m->rc!=RC_OK) { SetGadgetAttrs((struct Gadget *)G.search_info,G.search_win,NULL,GA_Text,(ULONG)"Search failed - edit the query or try Search again",TAG_END);request_utf8("Search failed",m->text[0]?m->text:rc_strerror(m->rc)); return; }
    SetGadgetAttrs((struct Gadget *)G.search_list,G.search_win,NULL,LISTBROWSER_Labels,~0UL,TAG_END);
    free_list(&G.search_nodes); rc_msglist_free(&G.search_results); G.search_results=m->msgs; rc_msglist_init(&m->msgs);
    { Buf query; buf_init(&query); utf8_to_latin1(&query,m->a_text?m->a_text:"",0);
      if(!m->a_interval || strcmp(G.search_query,buf_str(&query))) G.search_back_count=0;
      else if(m->a_interval>G.search_offset) {
          if(G.search_back_count==64) { memmove(G.search_back,G.search_back+1,63*sizeof(int)); G.search_back_count=63; }
          G.search_back[G.search_back_count++]=G.search_offset;
      } else if(m->a_interval<G.search_offset && G.search_back_count) G.search_back_count--;
      ar_strlcpy(G.search_query,buf_str(&query),sizeof(G.search_query)); buf_free(&query);
    }
    G.search_total=m->a_background; G.search_offset=m->a_interval;
    if(!m->a_interval && G.search_results.count>0) G.search_step=G.search_results.count;
    for(i=0;i<G.search_results.count;i++) {
        Buf line; RcMsg *message=&G.search_results.items[i]; char date[16],hm[8];
        buf_init(&line); ms_format_date(message->ts_ms-G.tz_ms,date); ms_format_hm(message->ts_ms-G.tz_ms,hm);
        buf_printf(&line,"%s %s  ",date,hm); utf8_to_latin1(&line,message->username?message->username:"",0);
        node=AllocListBrowserNode(1,LBNA_Column,0,LBNCA_CopyText,TRUE,LBNCA_Text,(ULONG)buf_str(&line),TAG_END);
        if(node) AddTail(&G.search_nodes,node);
        buf_free(&line);
    }
    SetGadgetAttrs((struct Gadget *)G.search_list,G.search_win,NULL,LISTBROWSER_Labels,(ULONG)&G.search_nodes,LISTBROWSER_Selected,0,TAG_END);
    if(!G.search_results.count) ar_strlcpy(G.search_caption,G.search_offset?"No more results":"No matches",sizeof(G.search_caption));
    else if(G.search_total<0) snprintf(G.search_caption,sizeof(G.search_caption),"Results %d-%d",G.search_results.count?G.search_offset+1:0,G.search_offset+G.search_results.count);
    else snprintf(G.search_caption,sizeof(G.search_caption),"Results %d-%d of %d",G.search_results.count?G.search_offset+1:0,G.search_offset+G.search_results.count,G.search_total);
    SetGadgetAttrs((struct Gadget *)G.search_info,G.search_win,NULL,GA_Text,(ULONG)G.search_caption,TAG_END);
    SetGadgetAttrs((struct Gadget *)G.search_preview,G.search_win,NULL,GA_TEXTEDITOR_Contents,(ULONG)(G.search_offset?"No more matches. Use Previous to return to earlier results.":"No matching messages. Try fewer words or another search term."),TAG_END);
    if(G.search_results.count) search_select(0);
}
static void search_request(const char *query,int offset)
{
    NetMsg *m; Buf utf8;
    if(G.search_busy || !query || !*query || offset<0) return;
    buf_init(&utf8); latin1_to_utf8(&utf8,query);
    if(utf8.oom || utf8.len>256) { buf_free(&utf8); request("Search","Use a search query of at most 256 UTF-8 bytes."); return; }
    m=netmsg_new(NC_SEARCH); if(!m) { buf_free(&utf8); return; }
    m->a_text=buf_detach(&utf8); m->a_rid=ar_strdup(G.search_room); m->a_interval=offset; m->a_before=++G.search_serial;
    if(!m->a_text || !m->a_rid) { netmsg_free(m); return; }
    G.search_busy=1;
    SetGadgetAttrs((struct Gadget *)G.search_info,G.search_win,NULL,GA_Text,(ULONG)"Searching / waiting for server...",TAG_END);
    server_send(G.search_slot,m);
}
static void search_dispose(Object *obj)
{
    G.search_active=0;G.search_serial++;
    window_cleanup_trace("QA search detach labels\n");
    if(G.search_list)SetAttrs(G.search_list,LISTBROWSER_Labels,~0UL,TAG_END);
    window_cleanup_trace("QA search free labels\n");
    free_list(&G.search_nodes);
    window_cleanup_trace("QA search dispose objects\n");
    if(obj)DisposeObject(obj);
    G.search_list=G.search_preview=G.search_info=NULL;G.search_win=NULL;
    window_cleanup_trace("QA search free results\n");
    rc_msglist_free(&G.search_results);
    window_cleanup_trace("QA search cleanup complete\n");
}
static void search_window(void)
{
    Object *obj,*root,*query; struct Window *win; int done=0;
    if(G.server_view || !G.connected || !G.cur_rid[0]) { request("Search","Open a connected conversation first."); return; }
    NewList(&G.search_nodes); rc_msglist_init(&G.search_results);
    G.search_slot=G.active_server; G.search_generation=G.servers[G.active_server].generation;
    ar_strlcpy(G.search_room,G.cur_rid,sizeof(G.search_room)); G.search_query[0]=0; G.search_offset=G.search_total=G.search_busy=G.search_back_count=0; G.search_step=25;G.search_context=0;G.search_selected=-1;
    root=VLayoutObject,LAYOUT_SpaceOuter,TRUE,LAYOUT_VertSpacing,6,
        LAYOUT_AddChild,HLayoutObject,
            LAYOUT_AddChild,query=mk_string(750,"",256,0),
            LAYOUT_AddChild,panel_button(751,"Search"),CHILD_MinHeight,24,CHILD_WeightedWidth,0,
        End,CHILD_WeightedHeight,0,
        LAYOUT_AddChild,G.search_info=panel_button(756,"Enter a query, then Search (25 results per page)"),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,G.search_list=ListBrowserObject,GA_ID,752,GA_RelVerify,TRUE,LISTBROWSER_Labels,(ULONG)&G.search_nodes,End,CHILD_MinHeight,70,
        LAYOUT_AddChild,G.search_preview=TextEditorObject,GA_ID,757,GA_TEXTEDITOR_ReadOnly,TRUE,GA_TEXTEDITOR_Contents,(ULONG)"",End,CHILD_MinHeight,150,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_EvenSize,TRUE,
            LAYOUT_AddChild,panel_button(758,"_View conversation"),CHILD_MinHeight,24,LAYOUT_AddChild,panel_button(759,"_Back to results"),LAYOUT_AddChild,panel_button(760,"Next _match"),
        End,CHILD_WeightedHeight,0,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_EvenSize,TRUE,
            LAYOUT_AddChild,panel_button(753,"Previous"),CHILD_MinHeight,24,LAYOUT_AddChild,panel_button(754,"Next"),LAYOUT_AddChild,panel_button(755,"Close"),
        End,CHILD_WeightedHeight,0,
    End;
    obj=panel_window(root,"Search conversation",600); win=obj?RA_OpenWindow(obj):NULL;
    if(!win) { if(obj) DisposeObject(obj); else if(root) DisposeObject(root); return; }
    G.search_win=win; G.search_active=1; G.panel_depth++;
#ifdef AR_WEBSITE_SCREENSHOTS
    website_search_capture(win,query);done=1;
#endif
    while(!done && !G.quit) {
        ULONG r; UWORD code;
        while((r=RA_HandleInput(obj,&code))!=WMHI_LASTMSG) {
            int id=r&WMHI_GADGETMASK;
            if((r&WMHI_CLASSMASK)==WMHI_CLOSEWINDOW) {done=1;continue;}
            if((r&WMHI_CLASSMASK)==WMHI_RAWKEY && (r&WMHI_KEYMASK)==0x45){if(G.search_context)search_back_to_results();else done=1;continue;}
            if((r&WMHI_CLASSMASK)!=WMHI_GADGETUP) continue;
            if(id==755) done=1;
            else if(id==758)search_context_request();
            else if(id==759)search_back_to_results();
            else if(id==760 && G.search_query[0])DoGadgetMethod((struct Gadget *)G.search_preview,G.search_win,NULL,GM_TEXTEDITOR_Search,NULL,G.search_query,GF_TEXTEDITOR_Search_Next|GF_TEXTEDITOR_Search_Cyclic);
            else if(id==751 || id==750) search_request(str_of(query),0);
            else if(id==753 && G.search_offset>0) search_request(G.search_query,G.search_back_count?G.search_back[G.search_back_count-1]:(G.search_offset>G.search_step && G.search_step>0?G.search_offset-G.search_step:0));
            else if(id==754 && G.search_offset<1000000 && G.search_results.count>0 && (G.search_total<0 || G.search_offset+G.search_results.count<G.search_total)) search_request(G.search_query,G.search_offset+G.search_results.count);
            else if(id==752) { ULONG row=0; G.search_serial++;G.search_busy=0; GetAttr(LISTBROWSER_Selected,G.search_list,&row); search_select(row); }
        }
        if(!done) panel_wait(obj);
    }
    G.panel_depth--;search_dispose(obj);
}
static void upload_attachment(void)
{
    struct FileRequester *requester; NetMsg *m; char path[512];
    if(G.offline_view || !G.connected || G.server_view || !G.cur_rid[0]) { request("Upload","Open a connected conversation first."); return; }
    requester=AllocAslRequestTags(ASL_FileRequest,ASLFR_Window,(ULONG)G.win,ASLFR_TitleText,(ULONG)"Upload attachment (maximum 8 MiB)",ASLFR_DoSaveMode,FALSE,TAG_END);
    if(!requester) return;
    if(!AslRequestTags(requester,TAG_END)) { FreeAslRequest(requester); return; }
    ar_strlcpy(path,requester->fr_Drawer,sizeof(path));
    if(!requester->fr_File[0] || !AddPart(path,requester->fr_File,sizeof(path))) { FreeAslRequest(requester); return; }
    FreeAslRequest(requester);
    m=netmsg_new(NC_UPLOAD); if(!m) return;
    m->a_url=ar_strdup(G.cur_rid); m->a_text=ar_strdup(path);
    if(!m->a_url || !m->a_text) { netmsg_free(m); return; }
    transfers_enqueue(m);
}
static void clear_media_caches(void)
{
    char path[320],directory[280]; int i; BPTR lock;
    images_reset(); avatar_reset();
    ar_strlcpy(directory,G.prefs.cache_dir,sizeof(directory));if(!AddPart(directory,"Avatars",sizeof(directory)))return;
    if(prefs_lock()==0) {
        for(i=0;i<64;i++) { snprintf(path,sizeof(path),"%s/%02d.dat",directory,i); DeleteFile(path); }
        for(i=0;i<512;i++){snprintf(path,sizeof(path),"%s/e%04d.dat",directory,i);DeleteFile(path);}
        prefs_unlock();
    }
    lock=Lock(directory,ACCESS_READ); if(lock) UnLock(lock);
    msgs_rebuild(0); rooms_rebuild(); set_status("Memory caches cleared; disk avatar cache cleared where writable");
}

static void keyboard_attachment(void)
{
    Object *obj,*root,*list;struct Window *win;struct List nodes;int i,message=-1,done=0,slot=G.active_server,generation=G.servers[slot].generation;ULONG selected=0;char id[96],room[64];
    if(G.copy_chat && !strcmp(G.copy_rid,G.cur_rid))for(i=0;i<G.msgs.count;i++)if(!strcmp(G.copy_id,G.msgs.items[i].id)){message=i;break;}
    if(message<0 || !G.msgs.items[message].file_count){set_status("Select a message with attachments using Ctrl+Up/Down first");return;}
    ar_strlcpy(id,G.copy_id,sizeof(id));ar_strlcpy(room,G.cur_rid,sizeof(room));NewList(&nodes);
    for(i=0;i<G.msgs.items[message].file_count;i++){Buf title;struct Node *n;buf_init(&title);utf8_to_latin1(&title,G.msgs.items[message].files[i].title?G.msgs.items[message].files[i].title:"Attachment",0);n=AllocListBrowserNode(1,LBNA_Column,0,LBNCA_CopyText,TRUE,LBNCA_Text,(ULONG)buf_str(&title),TAG_END);if(n)AddTail(&nodes,n);buf_free(&title);}
    root=VLayoutObject,LAYOUT_SpaceOuter,TRUE,LAYOUT_AddChild,list=ListBrowserObject,GA_ID,860,GA_RelVerify,TRUE,LISTBROWSER_Labels,(ULONG)&nodes,LISTBROWSER_Selected,0,End,CHILD_MinHeight,90,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_AddChild,panel_button(861,"_Open"),CHILD_MinHeight,24,LAYOUT_AddChild,panel_button(862,"_Save"),LAYOUT_AddChild,panel_button(863,"_Close"),End,CHILD_WeightedHeight,0,End;
    obj=panel_window(root,"Selected message attachments",480);win=obj?RA_OpenWindow(obj):NULL;
    if(win){G.panel_depth++;ActivateLayoutGadget((struct Gadget *)root,win,NULL,(ULONG)list);
        while(!done && !G.quit){ULONG r;UWORD code;while((r=RA_HandleInput(obj,&code))!=WMHI_LASTMSG){int action=r&WMHI_GADGETMASK;if((r&WMHI_CLASSMASK)==WMHI_CLOSEWINDOW || ((r&WMHI_CLASSMASK)==WMHI_RAWKEY && (r&WMHI_KEYMASK)==0x45)){done=1;break;}if((r&WMHI_CLASSMASK)!=WMHI_GADGETUP)continue;if(action==863){done=1;break;}if(action==861 || action==862){GetAttr(LISTBROWSER_Selected,list,&selected);message=-1;if(slot==G.active_server && generation==G.servers[slot].generation && !strcmp(room,G.cur_rid))for(i=0;i<G.msgs.count;i++)if(!strcmp(id,G.msgs.items[i].id)){message=i;break;}if(message>=0 && selected<(ULONG)G.msgs.items[message].file_count){G.copy_file=selected;if(action==861 && G.msgs.items[message].files[selected].image)open_external_image(message,selected);else download_attachment(message,selected);done=1;}else {request("Attachments","Conversation changed; reopen the attachment list.");done=1;}}}if(!done)panel_wait(obj);}G.panel_depth--;}
    if(obj){SetAttrs(list,LISTBROWSER_Labels,~0UL,TAG_END);DisposeObject(obj);}else if(root)DisposeObject(root);free_list(&nodes);
}
