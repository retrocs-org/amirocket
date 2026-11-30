static void qa_release03(void)
{
    Prefs *saved=ar_malloc(sizeof(Prefs));RcMsgList messages=G.msgs;char uid[64],rid[64],loading[64],key[512],other[512];int original_offline=G.offline_view,original_server=G.server_view;
    qa_trace("QA 0.3 private snapshots, room restoration, capabilities and resource soak\n");QA(saved!=NULL);QA(ar_malloc(0xffffffffUL)==NULL);QA(ar_strndup("x",(size_t)-1)==NULL);if(!saved)return;*saved=G.prefs;
    ar_strlcpy(uid,G.presence_user_id,sizeof(uid));ar_strlcpy(rid,G.cur_rid,sizeof(rid));ar_strlcpy(loading,G.loading_rid,sizeof(loading));
    strcpy(G.presence_user_id,"history-account");strcpy(G.cur_rid,"history-room");G.loading_rid[0]=0;G.server_view=G.offline_view=0;
    prefs_set(&G.prefs,"workspace.data_dir","RAM:AmiRocket03QA");{BPTR d=CreateDir("RAM:AmiRocket03QA");if(d)UnLock(d);}
    prefs_set(&G.prefs,"workspace.history","1");rc_msglist_init(&G.msgs);G.msgs.items=ar_calloc(2,sizeof(RcMsg));G.msgs.count=G.msgs.cap=2;qa_message(&G.msgs.items[0],1);qa_message(&G.msgs.items[1],2);
    history_clear();history_snapshot();QA(history_location() && image_file_size(history_path)>0);
    QA(conversation_key(G.active_server,G.cur_rid,key,sizeof(key)));
    prefs_set(&G.prefs,"workspace.history_days","invalid");QA(history_expiry_days()==30);prefs_set(&G.prefs,"workspace.history_days","0");QA(history_expiry_days()==0);prefs_set(&G.prefs,"workspace.history_days","30");
    QA(history_disk_usage()>0);QA(history_delete_key(key)==0);history_snapshot();
    {Buf expired;const char *previous=draft_path;char expired_key[512];ArDrafts *check;buf_init(&expired);history_encode_at(&G.msgs,"expired",amiga_local_ms()-31*86400000LL,&expired);snprintf(expired_key,sizeof(expired_key),"%s-expired",key);draft_path=history_path;QA(!draft_write_key(expired_key,buf_str(&expired),0));draft_path=previous;check=history_store();QA(check && drafts_get(check,key) && !drafts_get(check,expired_key));if(check){drafts_free(check);ar_free(check);}buf_free(&expired);}

    rc_msglist_free(&G.msgs);QA(history_load() && G.offline_view && G.msgs.count==2);
    QA(G.msgs.items[0].text && !strcmp(G.msgs.items[0].id,"qa-1"));
    rc_msglist_free(&G.msgs);strcpy(G.presence_user_id,"other-account");QA(conversation_key(G.active_server,G.cur_rid,other,sizeof(other)) && strcmp(key,other));QA(!history_load());
    strcpy(G.presence_user_id,"history-account");QA(history_load());
    {ReadingState *r=reading_state(1);QA(r!=NULL);if(r){strcpy(r->anchor,G.msgs.items[0].id);r->line=1;r->follow=0;QA(reading_restore() && G.anchor_line==1);r->follow=1;QA(!reading_restore());}}
    {char option[80];room_option_key(G.active_server,G.cur_rid,"mute",option);prefs_set(&G.prefs,option,"1");QA(room_alert_blocked(G.active_server,G.cur_rid));prefs_set(&G.prefs,option,"0");QA(!room_alert_blocked(G.active_server,G.cur_rid));}
    {NetMsg result={0};int slot=G.active_server;result.server_slot=slot;result.server_generation=G.servers[slot].generation;result.kind=NC_SEARCH;result.rc=RC_ERR_HTTP;result.http_status=403;capability_observe(&result);QA(capabilities[slot].observed[0]==403 && strstr(result.text,"permitted"));result.rc=RC_OK;capability_observe(&result);QA(capabilities[slot].observed[0]==200);}
    history_clear();rc_msglist_free(&G.msgs);QA(history_open_snapshot("missing-snapshot") && G.offline_view && !G.msgs.count);
    {NetMsg failure={0};failure.rc=RC_ERR_HTTP;failure.a_interval=G.room_serial;strcpy(failure.rid,G.cur_rid);on_room_opened(&failure);QA(G.offline_view && !G.msgs.count);}
    G.prefs=*saved;
    G.msgs=messages;ar_strlcpy(G.presence_user_id,uid,sizeof(uid));ar_strlcpy(G.cur_rid,rid,sizeof(rid));ar_strlcpy(G.loading_rid,loading,sizeof(loading));G.offline_view=original_offline;G.server_view=original_server;
    {ChatView cv;size_t before,after,blocks,peak;int i;chat_init(&cv);cv.code_font=G.code_font;chat_layout(&cv,G.win->RPort,600,&G.msgs,0,0,G.username,"");ar_mem_stats(&before,&blocks,&peak);
        for(i=0;i<100;i++){chat_layout(&cv,G.win->RPort,600,&G.msgs,0,0,G.username,"");}
        ar_mem_stats(&after,&blocks,&peak);QA(after==before);chat_free(&cv);printf("QA 0.3 layout soak: 100 cycles, native pool %lu -> %lu bytes\n",(ULONG)before,(ULONG)after);}
    {NetMsg event={0};TransferJob *j=&transfer_jobs[0];memset(j,0,sizeof(*j));j->state=2;j->serial=++transfers_serial;j->slot=G.active_server;j->generation=G.servers[j->slot].generation;j->kind=NC_DOWNLOAD;j->started=amiga_local_ms()-2000;
        event.kind=NE_TRANSFER;event.sent_at=j->serial;event.server_slot=j->slot;event.a_before=2048;event.a_interval=4096;QA(transfers_event(&event) && strstr(j->status,"KiB/s"));
        event.kind=NC_DOWNLOAD;event.rc=RC_OK;QA(transfers_event(&event) && j->state==3);transfers_open();QA(transfers_win!=NULL);transfers_close();memset(j,0,sizeof(*j));}
    {TransferJob *a=&transfer_jobs[0],*b=&transfer_jobs[1];memset(a,0,sizeof(*a));memset(b,0,sizeof(*b));a->state=2;a->slot=b->slot=G.active_server;a->generation=b->generation=G.servers[G.active_server].generation;a->serial=++transfers_serial;strcpy(a->path,"RAM:pending.bin");strcpy(b->path,a->path);b->state=4;b->kind=NC_DOWNLOAD;QA(!transfers_retry(b) && b->state==4);
        a->state=1;a->queued=netmsg_new(NC_DOWNLOAD);a->serial=200;b->state=1;b->serial=100;QA(transfers_next()==1);a->state=2;netmsg_free(a->queued);a->queued=NULL;
        b->queued=netmsg_new(NC_DOWNLOAD);b->state=1;strcpy(b->account,"replaced-account");QA(!transfers_identity(b));b->generation++;transfers_reconcile();QA(b->state==5 && !b->queued);transfers_shutdown();QA(a->state==5);memset(transfer_jobs,0,sizeof(transfer_jobs));}

    {int slot=G.active_server;ServerState state=G.servers[slot];NetMsg status={0};char health[128];int connected=G.connected,busy=G.busy;G.connected=1;G.busy=0;
      status.a_background=1;health_status(slot,&status);QA(strstr(server_health(slot,health,sizeof(health)),"Catching up")!=NULL);
      status.a_background=2;health_status(slot,&status);QA(strstr(server_health(slot,health,sizeof(health)),"Synchronized")!=NULL);
      status.rc=RC_ERR_NET;status.a_interval=5;health_status(slot,&status);QA(G.servers[slot].sync_phase==0 && strstr(server_health(slot,health,sizeof(health)),"retry")!=NULL);
      G.servers[slot]=state;G.connected=connected;G.busy=busy;
    }
    QA(editor_key(0x4c,IEQUALIFIER_CONTROL) && G.editor_action==EDITOR_PREVMSG);G.editor_action=0;
    QA(!editor_key(0x20,IEQUALIFIER_CONTROL));QA(editor_key(0x20,IEQUALIFIER_CONTROL|IEQUALIFIER_LALT) && G.editor_action==EDITOR_ATTACHMENT);G.editor_action=0;
    QA(editor_key(0x13,IEQUALIFIER_CONTROL|IEQUALIFIER_LALT) && G.editor_action==EDITOR_REACTIONS);G.editor_action=0;
    ar_free(saved);send_state_refresh();G.anchor_id[0]=0;G.chat.width=0;msgs_rebuild(1);
}
