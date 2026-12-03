static long qa_choose_reply(void *ctx,const char *title,const char *items)
{(void)ctx;QA(title&&items&&strstr(items,"Thanks"));return 1;}
static void qa_polish(void)
{
    Prefs *saved=ar_malloc(sizeof(Prefs));ArDrafts *old=G.drafts,*drafts=ar_calloc(1,sizeof(ArDrafts));char original[4002],copyid[96],copyrid[64],meta[192],key[512];int cursor,selected=G.copy_chat,connected=G.connected,running=G.running_client;
    qa_trace("QA status, draft indicators, history, density and new plugins\n");
    QA(saved&&drafts);if(!saved||!drafts){if(saved)ar_free(saved);if(drafts)ar_free(drafts);return;}*saved=G.prefs;composer_capture();ar_strlcpy(original,G.hook_buf,sizeof(original));cursor=G.hook_pos;ar_strlcpy(copyid,G.copy_id,sizeof(copyid));ar_strlcpy(copyrid,G.copy_rid,sizeof(copyrid));
    G.connected=G.running_client=0;G.drafts=drafts;composer_set("unsent room draft",4);QA(draft_has(G.active_server,G.cur_rid));
    snprintf(key,sizeof(key),"%s\n%s\nother-draft",G.multi?G.prefs.servers[G.active_server].url:G.prefs.server,G.presence_user_id[0]?G.presence_user_id:G.prefs.servers[G.active_server].user_id);
    QA(!drafts_set(drafts,key,"another draft",3));QA(draft_has(G.active_server,"other-draft"));QA(!draft_has(G.active_server,"unwritten-room"));
    qa_trace("QA polish draft indicators\n");view_density(2,65);QA(view_avatar_size(18)==20);view_density(5,100);QA(view_avatar_size(18)==32);
    if(G.msgs.count){const RcMsg *m=&G.msgs.items[0];G.copy_chat=1;ar_strlcpy(G.copy_id,m->id,sizeof(G.copy_id));ar_strlcpy(G.copy_rid,G.cur_rid,sizeof(G.copy_rid));
        QA(plugin_selection_info(NULL,meta,sizeof(meta))==0&&strchr(meta,'('));QA(plugin_selection(NULL,meta,3)<0);
        composer_set("",0);polish_quote();composer_capture();QA(!strncmp(G.hook_buf,"> ",2)&&strchr(G.hook_buf,'('));
        qa_trace("QA polish native quote\n");{ArPluginHost host={AR_PLUGIN_ABI,sizeof(ArPluginHost),NULL,plugin_get,plugin_set,plugin_insert,plugin_selection,plugin_time,plugin_status,qa_choose_reply,plugin_selection_info};
         G.prefs.extra_count=0;
         prefs_set(&G.prefs,"plugin.savedreplies.path","AmiRocket:Plugins/savedreplies.arp");prefs_set(&G.prefs,"plugin.savedreplies.enabled","1");plugins_init(&host);plugins_sync(&G.prefs);QA(plugins_count()==1);composer_set("",0);plugins_action(0);composer_capture();QA(strstr(G.hook_buf,"Thanks for your help")!=NULL);
         qa_trace("QA polish saved replies plugin\n");prefs_set(&G.prefs,"plugin.savedreplies.enabled","0");prefs_set(&G.prefs,"plugin.quoteselection.path","AmiRocket:Plugins/quoteselection.arp");prefs_set(&G.prefs,"plugin.quoteselection.enabled","1");plugins_sync(&G.prefs);QA(plugins_count()==1);composer_set("",0);plugins_action(0);composer_capture();QA(!strncmp(G.hook_buf,"> ",2)&&strchr(G.hook_buf,'('));
         qa_trace("QA polish quote selection plugin\n");G.copy_chat=0;composer_set("keep me",2);plugins_action(0);composer_capture();QA(!strcmp(G.hook_buf,"keep me"));
        }
    }
    {NetMsg profile={0};G.connected=1;members_profile("qa-author");QA(G.member_profile_only&&G.g[G_MEMBERPANEL]&&!G.g[G_MEMBERLIST]&&!G.g[G_MEMBERFILTER]);
     profile.kind=NC_PROFILE;profile.rc=RC_OK;profile.server_slot=G.active_server;profile.server_generation=G.servers[G.active_server].generation;profile.a_before=G.member_serial;profile.a_rid=G.cur_rid;profile.members="Username: qa-author\nPresence: online\nStatus: Testing profiles\n";members_reply(&profile);QA(G.member_loaded&&!G.member_pending);
     {ULONG width=0,total=0;GetAttr(GA_Width,G.g[G_MEMBERPANEL],&width);GetAttr(GA_Width,G.g[G_CHATROW],&total);QA(width>=240 && total>width);remember_window();QA(atoi(prefs_extra(&G.prefs,"workspace.members_percent","0"))>=20);}

     {struct IBox avatar;ULONG top=0,width=0;STRPTR text;GetAttr(GA_Top,G.g[G_MEMBERDETAIL],&top);GetAttr(GA_Width,G.g[G_MEMBERDETAIL],&width);QA(area_box(G.g[G_MEMBERAVATAR],&avatar)&&top>=(ULONG)(avatar.Top+avatar.Height)&&width>=(ULONG)(avatar.Width-8));
      text=(STRPTR)DoGadgetMethod((struct Gadget *)G.g[G_MEMBERDETAIL],G.win,NULL,GM_TEXTEDITOR_ExportText,NULL);QA(text&&strstr(text,"Username: qa-author\n\nPresence: online"));if(text)FreeVec(text);}
     G.member_pending=1;G.member_deadline=amiga_local_ms()-1;members_tick();QA(!G.member_pending && strstr(G.member_caption,"timed out"));G.connected=0;members_open(0);QA(!G.member_profile_only&&G.g[G_MEMBERLIST]);members_toggle();G.connected=0;}
    {PrefsPanel panel={0};panel.plugin_draft=&G.prefs;layout_test_close=1;polish_layout_settings(&panel);QA(layout_test_avatar==atoi(prefs_extra(&G.prefs,"workspace.avatar_percent","100")));}
    {int before=nav_count;navigation_record(G.cur_rid);navigation_record(G.cur_rid);QA(nav_count<=32&&nav_count<=before+1);QA(!navigation_open(G.active_server,G.servers[G.active_server].generation+1,G.cur_rid));}
    {RcAttachment a={0};a.title="archive.lha";QA(!strcmp(member_file_type(&a),"ARC"));a.title="notes.txt";QA(!strcmp(member_file_type(&a),"TXT"));a.image=1;QA(!strcmp(member_file_type(&a),"IMG"));}
    {TransferJob *saved_jobs=ar_malloc(sizeof(transfer_jobs));QA(saved_jobs!=NULL);
     if(saved_jobs){TransferJob *a,*b,*c;memcpy(saved_jobs,transfer_jobs,sizeof(transfer_jobs));memset(transfer_jobs,0,sizeof(transfer_jobs));
      transfers_open();QA(transfers_win&&transfers_count==0&&transfers_selected()==NULL);
      a=&transfer_jobs[1];b=&transfer_jobs[5];c=&transfer_jobs[7];a->state=b->state=2;c->state=4;a->serial=101;b->serial=105;c->serial=107;
      strcpy(a->path,"RAM:first.png");strcpy(b->path,"RAM:second.png");strcpy(c->path,"RAM:failed.png");strcpy(a->status,"First active");strcpy(b->status,"Second active");
      transfers_rows();QA(transfers_count==2&&transfers_map[0]==1&&transfers_map[1]==5);
      SetGadgetAttrs((struct Gadget *)transfers_list,transfers_win,NULL,LISTBROWSER_Selected,1,TAG_END);QA(transfers_selected()==b);
      a->state=3;transfers_rows();QA(transfers_count==1&&transfers_map[0]==5&&transfers_selected()==b);
      transfers_view=1;transfers_count=0;transfers_rows();QA(transfers_count==1&&transfers_selected()==a);
      transfers_view=2;transfers_count=0;transfers_rows();QA(transfers_count==1&&transfers_selected()==c);
      c->serial++;QA(transfers_selected()==NULL);transfers_rows();QA(transfers_selected()==c);
      c->state=5;transfers_rows();QA(transfers_count==1&&transfers_selected()==c);
      transfers_close();memcpy(transfer_jobs,saved_jobs,sizeof(transfer_jobs));ar_free(saved_jobs);}}
    qa_trace("QA polish cleanup\n");plugins_stop();qa_trace("QA polish plugins stopped\n");G.prefs=*saved;plugins_start_host();qa_trace("QA polish host restored\n");G.drafts=old;drafts_free(drafts);ar_free(drafts);ar_free(saved);qa_trace("QA polish data freed\n");G.copy_chat=selected;ar_strlcpy(G.copy_id,copyid,sizeof(G.copy_id));ar_strlcpy(G.copy_rid,copyrid,sizeof(G.copy_rid));G.message_pending=0;G.connected=connected;G.running_client=running;composer_set(original,cursor);G.chat.width=0;handle_main();input_events();if(G.dirty)redraw_dirty();Delay(2);handle_main();qa_trace("QA polish finished\n");
}
