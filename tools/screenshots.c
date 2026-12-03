/* Native website screenshot fixture. Sample data only; no network or saved settings. */
#define AR_GUI_QA 1
#define AR_WEBSITE_SCREENSHOTS 1
#include <intuition/classes.h>
struct Window;
static void website_polish_capture(struct Window *win,const char *name);
static void website_saved_capture(struct Window *win);
static void website_search_capture(struct Window *win,Object *query);
static void website_action_capture(struct Window *win,Object *emoji);
#include "../src/amiga/gui.c"
#include <proto/cybergraphics.h>
#include <cybergraphx/cybergraphics.h>
#include <dos/dostags.h>
struct Library *CyberGfxBase;
static int capture(struct Window *w,const char *path)
{
    int width=w->Width,height=w->Height;UBYTE *rgb=ar_malloc(width*height*3);BPTR f;char header[80];int n;
    if(!rgb)return 0;
    Delay(20);
    ReadPixelArray(rgb,0,0,width*3,&w->WScreen->RastPort,w->LeftEdge,w->TopEdge,width,height,RECTFMT_RGB);
    f=Open((STRPTR)path,MODE_NEWFILE);if(!f){ar_free(rgb);return 0;}
    n=sprintf(header,"P6\n%d %d\n255\n",width,height);
    Write(f,header,n);n=Write(f,rgb,width*height*3);Close(f);ar_free(rgb);
    return n==width*height*3;
}
static void website_polish_capture(struct Window *win,const char *name){char path[160];snprintf(path,sizeof(path),"Shots:%s.ppm",name);capture(win,path);}
static int saved_capture_ok;
static void website_saved_capture(struct Window *win){saved_capture_ok=capture(win,"Shots:saved-conversations.ppm");}
static int usage_capture_ok=1;
static void sample_message(RcMsg *m,const char *id,const char *user,const char *text,int minute)
{
    memset(m,0,sizeof(*m));m->id=ar_strdup(id);m->rid=ar_strdup("room0");m->username=ar_strdup(user);m->text=ar_strdup(text);m->ts_ms=1795008000000LL+minute*60000;m->updated_ms=m->ts_ms;
}
static void website_search_capture(struct Window *win,Object *query)
{
    NetMsg *reply=netmsg_new(NC_SEARCH),*context=netmsg_new(NC_CONTEXT);
    if(!reply || !context){usage_capture_ok=0;if(reply)netmsg_free(reply);if(context)netmsg_free(context);return;}
    SetWindowTitles(win,(CONST_STRPTR)-1,(CONST_STRPTR)"AmiRocket");
    SetGadgetAttrs((struct Gadget *)query,win,NULL,STRINGA_TextVal,(ULONG)"Saturday",TAG_END);
    reply->server_slot=G.search_slot;reply->server_generation=G.search_generation;reply->a_before=G.search_serial;reply->a_text=ar_strdup("Saturday");strcpy(reply->rid,G.search_room);reply->a_background=2;
    reply->msgs.items=ar_calloc(2,sizeof(RcMsg));reply->msgs.cap=reply->msgs.count=2;
    sample_message(&reply->msgs.items[0],"meetup-one","jamie","Saturday's meetup starts at 11. I will bring the A1200.",10);
    sample_message(&reply->msgs.items[1],"meetup-two","robin","I can bring a network adapter on Saturday. Does anyone need one?",12);
    on_search(reply);usage_capture_ok &= capture(win,"Shots:search-results.ppm");
    context->server_slot=G.search_slot;context->server_generation=G.search_generation;context->a_interval=G.search_serial;context->a_uid=ar_strdup("meetup-one");strcpy(context->rid,G.search_room);
    context->msgs.items=ar_calloc(4,sizeof(RcMsg));context->msgs.cap=context->msgs.count=4;
    sample_message(&context->msgs.items[0],"before-meetup","you","When should we set up the Amigas for the meetup?",9);
    sample_message(&context->msgs.items[1],"meetup-one","jamie","Saturday's meetup starts at 11. I will bring the A1200.",10);
    sample_message(&context->msgs.items[2],"after-meetup","you","Great, I will bring the network cable and a spare mouse.",11);
    sample_message(&context->msgs.items[3],"meetup-two","robin","I can bring a network adapter on Saturday. Does anyone need one?",12);
    on_search_context(context);usage_capture_ok &= capture(win,"Shots:search-context.ppm");
    netmsg_free(reply);netmsg_free(context);
}
static void website_action_capture(struct Window *win,Object *emoji)
{
    NetMsg *reply=netmsg_new(NC_THREAD);if(!reply){usage_capture_ok=0;return;}
    reply->server_slot=G.action_slot;reply->server_generation=G.action_generation;reply->a_before=G.action_serial;reply->a_background=2;strcpy(reply->rid,G.action_room);
    reply->msgs.items=ar_calloc(2,sizeof(RcMsg));reply->msgs.cap=reply->msgs.count=2;
    sample_message(&reply->msgs.items[0],"reply-one","jamie","I have the notification service running on Workbench.",15);
    sample_message(&reply->msgs.items[1],"reply-two","robin","Same here. The desktop alerts are appearing correctly.",16);
    on_message_action(reply);SetGadgetAttrs((struct Gadget *)G.action_editor,win,NULL,GA_TEXTEDITOR_Contents,(ULONG)"Great, let's compare our setups at the meetup.",TAG_END);
    SetGadgetAttrs((struct Gadget *)emoji,win,NULL,STRINGA_TextVal,(ULONG)"thumbsup",TAG_END);
    SetWindowTitles(win,(CONST_STRPTR)-1,(CONST_STRPTR)"AmiRocket");usage_capture_ok &= capture(win,"Shots:thread-actions.ppm");netmsg_free(reply);
}
static int attachment_capture(void)
{
    RcMsg *message=&G.msgs.items[3];RcAttachment *file;BPTR input;char bytes[4096];LONG n;
    ar_free(message->text);message->text=ar_strdup("Here is the new icon and the notes for Saturday's meetup.");message->files=ar_calloc(2,sizeof(RcAttachment));message->file_count=2;
    file=&message->files[0];file->title=ar_strdup("rocket-icon.png");file->url=ar_strdup("/file-upload/sample/rocket-icon.png");file->preview_url=ar_strdup("/file-upload/sample/rocket-icon-thumb.png");file->image=1;file->size=4096;
    file=&message->files[1];file->title=ar_strdup("meetup-notes.txt");file->url=ar_strdup("/file-upload/sample/meetup-notes.txt");file->size=1248;message->reactions=ar_strdup("thumbsup 2");
    G.images[0].url=ar_strdup(message->files[0].preview_url);buf_init(&G.images[0].bytes);
    input=Open("Samples:amirocket.png",MODE_OLDFILE);if(!input)return 0;while((n=Read(input,bytes,sizeof(bytes)))>0)buf_append(&G.images[0].bytes,bytes,n);Close(input);
    G.prefs.inline_images=G.prefs.preview_images=1;strcpy(G.prefs.cache_dir,"RAM:AmiRocket-website-cache");
    if(!image_decode(0))return 0;
    message->files[0].size=G.images[0].bytes.len;G.images[0].expanded=1;G.copy_chat=0;composer_set("",0);msgs_rebuild(1);redraw_dirty();return capture(G.win,"Shots:attachments.ppm");
}
static int features_capture(void)
{
    const char *catalogue="{\"emojis\":{\"update\":[{\"name\":\"party-test\",\"aliases\":[\"celebrate-test\"],\"extension\":\"gif\"},{\"name\":\"rocket-test\",\"extension\":\"png\"}]}}";
    int i,ok=1;G.connected=0;G.prefs.low_memory=0;G.prefs.show_avatars=1;
    custom_emoji_parse(&G.servers[G.active_server].custom_emoji,catalogue,strlen(catalogue));emoji_use_custom(&G.servers[G.active_server].custom_emoji);
    for(i=0;i<4;i++){
        char key[96],bytes[32768];BPTR file;LONG length;NetMsg reply;const char *path;
        if(i<2){const CustomEmoji *entry=emoji_custom_at(CUSTOM_EMOJI_BASE+i);snprintf(key,sizeof(key),"%c%d:%s:%s:%08lx",1,i,entry->name,entry->extension,2166136261UL);path=i?"AmiRocket:custom-emoji.png":"AmiRocket:custom-emoji.gif";}
        else{if(i==2)snprintf(key,sizeof(key),"%cs%d:%d",2,G.active_server,G.servers[G.active_server].generation);else snprintf(key,sizeof(key),"%cr%d:%d:%s",2,G.active_server,G.servers[G.active_server].generation,G.cur_rid);path="Samples:amirocket.png";}
        avatar_get(key,16);file=Open(path,MODE_OLDFILE);length=file?Read(file,bytes,sizeof(bytes)):-1;if(file)Close(file);
        memset(&reply,0,sizeof(reply));buf_init(&reply.avatar);if(length>0)buf_append(&reply.avatar,bytes,length);else ok=0;reply.a_user=key;reply.a_interval=G.avatar_generation;reply.rc=RC_OK;on_avatar(&reply);buf_free(&reply.avatar);
    }
    rc_msglist_free(&G.msgs);G.msgs.items=ar_calloc(3,sizeof(RcMsg));G.msgs.count=G.msgs.cap=3;
    sample_message(&G.msgs.items[0],"legacy-aliases","jamie","Legacy shortcodes: :metal: :beer: :kiss: :ok_woman:",30);
    sample_message(&G.msgs.items[1],"custom-emoji","robin","Workspace emoji: :party-test: :rocket-test:\nAn alias works too: :celebrate-test:",31);
    G.msgs.items[1].reactions=ar_strdup("party-test 2\nmetal 1");
    sample_message(&G.msgs.items[2],"member-panel","you","The members sidebar stays beside the conversation.\nSearch by username or choose Online only.",32);
    G.avatar_pending=1;G.connected=1;msgs_rebuild(1);rooms_rebuild();redraw_dirty();ok &= capture(G.win,"Shots:workspace-emoji-toolbar.ppm");
    G.copy_chat=1;ar_strlcpy(G.copy_id,G.msgs.items[0].id,sizeof(G.copy_id));ar_strlcpy(G.copy_rid,G.cur_rid,sizeof(G.copy_rid));mark_dirty(DIRTY_CHAT);redraw_dirty();ok &= capture(G.win,"Shots:message-action-strip.ppm");G.copy_chat=0;
    navigation_record(G.cur_rid);quick_popup();polish_diagnostics();
    G.connected=0;members_toggle();
    if(G.g[G_MEMBERPANEL]){
        NetMsg reply;memset(&reply,0,sizeof(reply));reply.rc=RC_OK;reply.server_slot=G.active_server;reply.server_generation=G.servers[G.active_server].generation;reply.a_before=G.member_serial;reply.a_rid=G.cur_rid;reply.a_interval=4;
        G.member_slot=G.active_server;ar_strlcpy(G.member_rid,G.cur_rid,sizeof(G.member_rid));
        reply.members="jamie\tJamie\tonline\nrobin\tRobin\taway\nsam\tSam\toffline\nyou\tYou\tonline\n";members_reply(&reply);
        G.connected=1;msgs_rebuild(1);redraw_dirty();ok &= capture(G.win,"Shots:members-sidebar.ppm");
        G.member_selected=0;G.member_view.r[0].selected=1;ar_strlcpy(G.member_user,"jamie",sizeof(G.member_user));reply.kind=NC_PROFILE;reply.members="Username: jamie\nName: Jamie\nPresence: online\nAbout: Amiga hardware and networking\nRole: user\nUTC offset: 1 hours\n";members_reply(&reply);redraw_dirty();ok &= capture(G.win,"Shots:member-profile.ppm");
        members_profile("jamie");reply.a_before=G.member_serial;reply.kind=NC_PROFILE;reply.a_verify=0;reply.members="Username: jamie\nName: Jamie\nPresence: online\nStatus: Restoring an A1200\nAbout: Amiga hardware and networking\nRole: user\nUTC offset: 1 hours\n";members_reply(&reply);redraw_dirty();ok &= capture(G.win,"Shots:author-profile.ppm");
        G.connected=0;members_open(1);G.connected=1;reply.a_before=G.member_serial;reply.a_verify=1;reply.kind=NC_ROOM_SEARCH;reply.a_interval=1;rc_msglist_init(&reply.msgs);reply.msgs.items=ar_calloc(1,sizeof(RcMsg));reply.msgs.count=reply.msgs.cap=1;sample_message(&reply.msgs.items[0],"search-demo","jamie","Bring your Amiga to the meetup on Saturday.",30);members_reply(&reply);redraw_dirty();ok &= capture(G.win,"Shots:channel-search.ppm");
        G.connected=0;members_open(3);G.connected=1;reply.a_before=G.member_serial;reply.a_verify=3;reply.kind=NC_ROOM_FILES;reply.msgs.items=ar_calloc(1,sizeof(RcMsg));reply.msgs.count=reply.msgs.cap=1;reply.msgs.items[0].id=ar_strdup("sample-file");reply.msgs.items[0].username=ar_strdup("robin");reply.msgs.items[0].files=ar_calloc(1,sizeof(RcAttachment));reply.msgs.items[0].file_count=1;reply.msgs.items[0].files[0].title=ar_strdup("meetup-notes.txt");reply.msgs.items[0].files[0].url=ar_strdup("/file-upload/sample/meetup-notes.txt");reply.msgs.items[0].files[0].size=1248;members_reply(&reply);redraw_dirty();ok &= capture(G.win,"Shots:channel-files.ppm");members_toggle();
    }else ok=0;
    G.connected=1;ar_strlcpy(G.presence_user_id,"sample-self",sizeof(G.presence_user_id));
    account_status.slot=G.active_server;account_status.generation=G.servers[G.active_server].generation;ar_strlcpy(account_status.uid,"sample-self",sizeof(account_status.uid));
    account_status.obj=account_status_build();account_status.win=account_status.obj?RA_OpenWindow(account_status.obj):NULL;
    if(account_status.win){account_status_select(0);ok &= capture(account_status.win,"Shots:account-status.ppm");account_status.win=NULL;DisposeObject(account_status.obj);account_status.obj=NULL;}else ok=0;
    emoji_picker.slot=G.active_server;emoji_picker.generation=G.servers[G.active_server].generation;ar_strlcpy(emoji_picker.rid,G.cur_rid,sizeof(emoji_picker.rid));emoji_picker.group=1;emoji_picker.query[0]=0;
    emoji_picker.obj=emoji_picker_build();emoji_picker.win=emoji_picker.obj?RA_OpenWindow(emoji_picker.obj):NULL;
    if(emoji_picker.win){emoji_picker_refresh(1);emoji_picker_draw();ok &= capture(emoji_picker.win,"Shots:emoji-picker.ppm");emoji_picker.group=0;ar_strlcpy(emoji_picker.query,"thermometer",sizeof(emoji_picker.query));SetGadgetAttrs((struct Gadget *)emoji_picker.search,emoji_picker.win,NULL,STRINGA_TextVal,(ULONG)"thermometer",TAG_END);emoji_picker_refresh(1);emoji_picker_draw();ok &= capture(emoji_picker.win,"Shots:emoji-search.ppm");emoji_picker.group=10;emoji_picker.query[0]=0;SetGadgetAttrs((struct Gadget *)emoji_picker.search,emoji_picker.win,NULL,STRINGA_TextVal,(ULONG)"",TAG_END);emoji_picker_refresh(1);emoji_picker_draw();ok &= capture(emoji_picker.win,"Shots:emoji-custom.ppm");emoji_picker.win=NULL;DisposeObject(emoji_picker.obj);emoji_picker.obj=NULL;}else ok=0;
    G.prefs.show_avatars=0;G.avatar_pending=0;return ok;
}

static int run(void)
{
    int i,ok=1;PrefsPanel panel;
    const char *names[]={"general","development","hardware","announcements","jamie","robin","jamie,robin,you"};
    const char *users[]={"jamie","robin","you","jamie"};
    const char *texts[]={"Workbench is up. Coffee is ready. Who is around?", "Right here on the Amiga. A familiar desktop, a new conversation.", "A small ARexx script for bringing the client to the front:\n```rexx\naddress AMIROCKET 'SHOW'\naddress AMIROCKET 'DOCKSTATUS'\n```", "Channels, private messages and multiple workspaces. All in one place."};
    puts("capture: start");fflush(stdout);
    if(ar_mem_init()<0)return 20;
    memset(&G,0,sizeof(G));G.dirty_sig=-1;
    if(open_libs()<0)return 20;
    CyberGfxBase=OpenLibrary("cybergraphics.library",0);if(!CyberGfxBase)return 20;
    puts("capture: libraries");fflush(stdout);
    prefs_config_override("RAM:AmiRocket-website.prefs");
    prefs_defaults(&G.prefs);G.prefs.win_width=980;G.prefs.win_height=650;G.prefs.win_left=20;G.prefs.win_top=38;
    strcpy(G.prefs.theme,"mocha");G.prefs.chat_font_size=13;
    strcpy(G.prefs.servers[0].url,"https://amiga.example.org");strcpy(G.prefs.servers[0].name,"amiga.example.org");
    strcpy(G.prefs.servers[1].url,"https://community.example.org");strcpy(G.prefs.servers[1].name,"community.example.org");
    servers_init();G.server_view=0;G.history_exhausted=1;G.avatar_pending=1;G.multi=1;G.connected=1;G.servers[0].connected=1;G.servers[0].expanded=1;G.servers[1].expanded=0;
    strcpy(G.presence_user_id,"sample-user");
    strcpy(G.username,"you");strcpy(G.cur_rid,"room0");G.room_serial=1;
    puts("capture: fonts");fflush(stdout);
    load_chat_font();side_init(&G.side);chat_init(&G.chat);rc_roomlist_init(&G.rooms);rc_msglist_init(&G.msgs);G.port=CreateMsgPort();
    G.rooms.items=ar_calloc(7,sizeof(RcRoom));G.rooms.count=G.rooms.cap=7;
    for(i=0;i<7;i++){char id[24];RcRoom *r=&G.rooms.items[i];sprintf(id,"room%d",i);r->rid=ar_strdup(id);r->name=ar_strdup(names[i]);r->type=i<4?'c':'d';r->open=1;r->favorite=i<3;r->unread=i==1?2:0;}
    G.msgs.items=ar_calloc(4,sizeof(RcMsg));G.msgs.count=G.msgs.cap=4;
    for(i=0;i<4;i++){char id[24];RcMsg *m=&G.msgs.items[i];sprintf(id,"sample%d",i);m->id=ar_strdup(id);m->rid=ar_strdup("room0");m->username=ar_strdup(users[i]);m->text=ar_strdup(texts[i]);m->ts_ms=1795008000000LL+i*120000;m->updated_ms=m->ts_ms;}
    G.msgs.items[0].reactions=ar_strdup("coffee 2");
    puts("capture: open window");fflush(stdout);
    if(open_main()<0)return 20;
    puts("capture: window opened");fflush(stdout);
    handle_main();rooms_rebuild();msgs_rebuild(1);update_title();redraw_dirty();
    SetWindowTitles(G.win,(CONST_STRPTR)-1,(CONST_STRPTR)"AmiRocket");
    puts("capture: mocha");fflush(stdout);
    ok &= capture(G.win,"Shots:chat-mocha.ppm");
    apply_theme(theme_find("nord"));handle_main();redraw_dirty();ok &= capture(G.win,"Shots:chat-nord.ppm");
    SetWindowTitles(G.win,(CONST_STRPTR)-1,(CONST_STRPTR)"AmiRocket");
    composer_set("That works for me.\nI will bring my Amiga and a network adapter.\nSee you on Saturday!",0);strcpy(G.copy_id,G.msgs.items[2].id);strcpy(G.copy_rid,G.cur_rid);G.copy_chat=1;draw_chat();
    ok &= capture(G.win,"Shots:writing-message.ppm");composer_set("",0);
    search_window();
    ar_free(G.msgs.items[2].text);G.msgs.items[2].text=ar_strdup("Let's test the notification service at Saturday's meetup.");
    strcpy(G.copy_id,G.msgs.items[2].id);G.copy_chat=1;message_actions();
    strcpy(G.topic,"Retro computing, meetups and everyday chat");mark_dirty(DIRTY_HEADER);
    ok &= attachment_capture();
    prefs_set(&G.prefs,"workspace.message_gap","2");G.chat.width=0;msgs_rebuild(1);redraw_dirty();ok &= capture(G.win,"Shots:attachments-compact.ppm");
    prefs_set(&G.prefs,"workspace.message_gap","5");G.chat.width=0;msgs_rebuild(1);redraw_dirty();
    image_preview_window(3,0);ok &= usage_capture_ok;
    composer_set("A draft stays intact\nwhen focus moves to another control.",3);ActivateLayoutGadget((struct Gadget *)G.g[0],G.win,NULL,(ULONG)G.g[G_INPUT]);Delay(3);handle_main();usability_actions();ok &= capture(G.win,"Shots:input-focused.ppm");
    ActivateLayoutGadget((struct Gadget *)G.g[0],G.win,NULL,(ULONG)G.g[G_FILTER]);Delay(3);handle_main();usability_actions();ok &= capture(G.win,"Shots:input-inactive.ppm");composer_set("",0);G.composer_repaint_pending=1;usability_actions();ok &= capture(G.win,"Shots:input-empty-inactive.ppm");
    rc_msglist_free(&G.msgs);G.msgs.items=ar_calloc(4,sizeof(RcMsg));G.msgs.count=G.msgs.cap=4;
    sample_message(&G.msgs.items[0],"emoji-faces","jamie","Standard emoji: 🫡 🫠 🥹 🫨 🫩 🫪",20);
    sample_message(&G.msgs.items[1],"emoji-tones","robin","Skin tones: 👍🏻 👍🏼 👍🏽 👍🏾 👍🏿",21);
    sample_message(&G.msgs.items[2],"emoji-flags","jamie","Flags and keycaps: 🇸🇪 🇫🇮 🇬🇧 🏴‍☠️ 1️⃣ #️⃣",22);
    sample_message(&G.msgs.items[3],"emoji-joined","you","Combined emoji: 👩‍💻 👨‍👩‍👧‍👦 🏳️‍🌈\nShortcodes: :saluting_face: :thumbsup::skin-tone-4:",23);
    G.msgs.items[3].reactions=ar_strdup("saluting_face 2\nflag-se 1\nthumbsup::skin-tone-4 3");
    msgs_rebuild(1);redraw_dirty();ok &= capture(G.win,"Shots:emoji-coverage.ppm");
    ok &= features_capture();

    rc_msglist_free(&G.msgs);G.msgs.items=ar_calloc(24,sizeof(RcMsg));G.msgs.count=G.msgs.cap=24;G.copy_chat=0;
    for(i=0;i<24;i++){char id[32];snprintf(id,sizeof(id),"reading-example-%d",i);sample_message(&G.msgs.items[i],id,i%2?"jamie":"robin","Message history stays in place.\nImages and older messages can arrive\nwhile you continue reading.",40+i);}
    ar_strlcpy(G.marker_room,G.cur_rid,sizeof(G.marker_room));ar_strlcpy(G.unread_anchor,G.msgs.items[12].id,sizeof(G.unread_anchor));G.boundary_unread=12;G.new_messages=12;G.read_boundary=G.msgs.items[12].ts_ms-1;
    if(G.rooms.count){G.rooms.items[0].unread=12;G.rooms.items[0].alert=1;G.rooms.items[0].mentions=2;}rooms_rebuild();msgs_rebuild(1);redraw_dirty();for(i=0;i<G.chat.n;i++)if(G.chat.v[i].kind==VL_UNREAD){scroll_chat(i>2?i-2:0);break;}redraw_dirty();ok &= capture(G.win,"Shots:reading-state.ppm");

    {TransferJob *job=&transfer_jobs[1],*complete=&transfer_jobs[5],*failed=&transfer_jobs[7];memset(transfer_jobs,0,sizeof(transfer_jobs));job->state=2;job->serial=1;job->kind=NC_DOWNLOAD;job->slot=0;job->generation=G.servers[0].generation;job->bytes=1024*1024;job->total=3*1024*1024;strcpy(job->path,"SYS:Downloads/example-archive.lha");strcpy(job->status,"Example transfer: 1024 / 3072 KiB (33%)");
      complete->state=3;complete->serial=2;strcpy(complete->path,"SYS:Downloads/meetup-notes.txt");strcpy(complete->status,"Completed: meetup-notes.txt");
      failed->state=4;failed->serial=3;failed->kind=NC_DOWNLOAD;strcpy(failed->path,"SYS:Downloads/photo.jpg");strcpy(failed->status,"Connection interrupted; select Retry download to try again");
      transfers_open();if(transfers_win){ok &= capture(transfers_win,"Shots:transfers.ppm");transfers_view=1;transfers_count=0;transfers_rows();ok &= capture(transfers_win,"Shots:transfers-completed.ppm");transfers_view=2;transfers_count=0;transfers_rows();ok &= capture(transfers_win,"Shots:transfers-failed.ppm");}else ok=0;transfers_close();memset(transfer_jobs,0,sizeof(transfer_jobs));}
    {BPTR drawer=CreateDir("RAM:AmiRocket-website-data");if(drawer)UnLock(drawer);prefs_set(&G.prefs,"workspace.data_dir","RAM:AmiRocket-website-data");prefs_set(&G.prefs,"workspace.history","1");history_snapshot();strcpy(G.cur_rid,"room1");history_snapshot();strcpy(G.cur_rid,"room0");saved_capture_ok=0;saved_conversations_once();ok &= saved_capture_ok;history_clear();}
    strcpy(G.prefs.notification_sound,"PROGDIR:Sounds/Notification.8svx");
    if(prefs_panel_build(&panel)){prefs_panel_select(&panel,0);SetWindowTitles(panel.win,(CONST_STRPTR)"AmiRocket Preferences - General",(CONST_STRPTR)"AmiRocket");ok &= capture(panel.win,"Shots:preferences.ppm");prefs_panel_select(&panel,2);SetWindowTitles(panel.win,(CONST_STRPTR)"AmiRocket Preferences - Plugins",(CONST_STRPTR)"AmiRocket");ok &= capture(panel.win,"Shots:plugins.ppm");prefs_panel_select(&panel,9);SetWindowTitles(panel.win,(CONST_STRPTR)"AmiRocket Preferences - Notifications",(CONST_STRPTR)"AmiRocket");ok &= capture(panel.win,"Shots:notifications.ppm");polish_layout_settings(&panel);prefs_panel_dispose(&panel);}else ok=0;
    theme_editor.obj=theme_editor_build(theme_find("classic"));theme_editor.win=theme_editor.obj?RA_OpenWindow(theme_editor.obj):NULL;
    if(theme_editor.win){theme_editor_rows();theme_editor_select(TC_BG);theme_editor_preview_draw();ok &= capture(theme_editor.win,"Shots:theme-editor.ppm");theme_editor_preview_release();SetAttrs(theme_editor.list,LISTBROWSER_Labels,~0UL,TAG_END);free_list(&theme_editor.nodes);theme_editor.win=NULL;DisposeObject(theme_editor.obj);theme_editor.obj=NULL;}else ok=0;
    {const char *ids[]={"classic","amirocket_dark","amber","contrast","kick13"};const char *paths[]={"Shots:theme-classic.ppm","Shots:theme-dark.ppm","Shots:theme-amber.ppm","Shots:theme-contrast.ppm","Shots:theme-classic-blue.ppm"};for(i=0;i<5;i++){apply_theme(theme_find(ids[i]));handle_main();redraw_dirty();ok &= capture(G.win,paths[i]);}}
    G.server_view=1;rooms_rebuild();msgs_rebuild(1);redraw_dirty();ok &= capture(G.win,"Shots:classic-selected-server.ppm");G.server_view=0;rooms_rebuild();msgs_rebuild(1);redraw_dirty();
    {ArDrafts *saved=G.drafts,*drafts=ar_calloc(1,sizeof(ArDrafts));char key[512];if(drafts){G.drafts=drafts;G.connected=1;G.server_view=G.offline_view=0;strcpy(G.presence_user_id,"sample-self");
      if(send_record_key(G.active_server,G.cur_rid,key)){drafts_set(drafts,key,"sample-delivery|sample-text",0);G.send_pending=1;send_state_refresh();redraw_dirty();ok &= capture(G.win,"Shots:delivery-sending.ppm");G.send_pending=0;send_state_refresh();redraw_dirty();ok &= capture(G.win,"Shots:delivery-unconfirmed.ppm");}
      G.drafts=saved;drafts_free(drafts);ar_free(drafts);send_state_refresh();set_status("Sent");redraw_dirty();ok &= capture(G.win,"Shots:delivery-sent.ppm");}}
    G.status[0]=0;G.status_until=0;
    prefs_set(&G.prefs,"workspace.access_large_icons","1");prefs_set(&G.prefs,"workspace.access_focus","1");apply_theme(theme_find(G.prefs.theme));handle_main();redraw_dirty();ActivateLayoutGadget((struct Gadget *)G.g[0],G.win,NULL,(ULONG)G.g[G_EMOJI]);ok &= capture(G.win,"Shots:accessible-toolbar.ppm");
    prefs_set(&G.prefs,"workspace.access_large_icons","0");prefs_set(&G.prefs,"workspace.access_focus","0");apply_theme(theme_find(G.prefs.theme));handle_main();redraw_dirty();
    composer_set("An unsent draft for review",0);quit_test_answer=-1;confirm_quit();quit_test_answer=1;composer_set("",0);
    ChangeWindowBox(G.win,G.win->LeftEdge,G.win->TopEdge,640,480);Delay(5);handle_main();G.narrow_pending=1;usability_actions();redraw_dirty();ok &= capture(G.win,"Shots:narrow-window.ppm");
    {NetMsg profile={0};G.connected=1;G.offline_view=G.server_view=0;members_profile("jamie");profile.kind=NC_PROFILE;profile.rc=RC_OK;profile.server_slot=G.active_server;profile.server_generation=G.servers[G.active_server].generation;profile.a_before=G.member_serial;profile.a_rid=G.cur_rid;
     profile.members="Username: jamie\nName: Jamie Long Display Name\nPresence: online\nAbout: Restoring classic Amiga computers and meeting friends.\nEmail (verified): jamie@example.org\nLast login: 2026-12-02 19:07 UTC\n";members_reply(&profile);redraw_dirty();ok &= capture(G.win,"Shots:profile-narrow.ppm");}
    images_reset();close_main();rc_msglist_free(&G.msgs);rc_roomlist_free(&G.rooms);chat_free(&G.chat);side_free(&G.side);side_free(&G.member_view);
    if(G.chat_font)CloseFont(G.chat_font);
    if(G.code_font)CloseFont(G.code_font);
    if(G.port)DeleteMsgPort(G.port);
    CloseLibrary(CyberGfxBase);close_libs();ar_mem_cleanup();printf("Native website screenshots: %s\n",ok?"captured":"failed");return ok?0:5;
}
static struct Task *parent;static BYTE sig;static int result;
static void entry(void){result=run();Forbid();Signal(parent,1UL<<sig);}
int main(void){struct Process *p;parent=FindTask(NULL);sig=AllocSignal(-1);if(sig<0)return 20;p=CreateNewProcTags(NP_Entry,(ULONG)entry,NP_StackSize,262144,NP_Name,(ULONG)"AmiRocket screenshot fixture",NP_Input,Input(),NP_Output,Output(),NP_CloseInput,FALSE,NP_CloseOutput,FALSE,TAG_END);if(!p)return 20;Wait(1UL<<sig);FreeSignal(sig);return result;}
