static void qa_usability_message(RcMsg *m,const char *id,long long stamp)
{
    memset(m,0,sizeof(*m));m->id=ar_strdup(id);m->rid=ar_strdup(G.cur_rid);m->username=ar_strdup("qa-reader");m->text=ar_strdup("First line of the message\nSecond line\nThird line\nFourth line");m->ts_ms=m->updated_ms=stamp;
}
static void qa_usability(void)
{
    RcMsgList saved=G.msgs;int i,connected=G.connected,running=G.running_client,server=G.server_view,copy=G.copy_chat,unread=G.boundary_unread,new=G.new_messages,follow=G.chat.follow;ar_ms boundary=G.read_boundary;char marker[64],anchor[96],top_id[96],copyid[96],copyrid[64];int ru=0,ra=0,rm=0;const RcRoom *room=find_room(G.cur_rid);if(room){ru=room->unread;ra=room->alert;rm=room->mentions;}
    ar_strlcpy(copyid,G.copy_id,sizeof(copyid));ar_strlcpy(copyrid,G.copy_rid,sizeof(copyrid));
    qa_trace("QA reading anchors, incoming unread messages and keyboard actions\n");
    {ULONG width=0;GetAttr(GA_Width,G.g[G_SEND],&width);QA(width>=(ULONG)TextLength(&G.scr->RastPort,"Sending...",10)+16);QA(G.g[G_DIAGNOSTICS]==NULL);}

    ar_strlcpy(marker,G.marker_room,sizeof(marker));ar_strlcpy(anchor,G.unread_anchor,sizeof(anchor));G.connected=G.running_client=G.server_view=G.copy_chat=0;G.boundary_unread=G.new_messages=0;G.unread_anchor[0]=G.anchor_id[0]=0;
    void *reading_images=ar_malloc(sizeof(G.images));int inline_saved=G.prefs.inline_images,preview_saved=G.prefs.preview_width,low_saved=G.prefs.low_memory,image_generation=G.image_generation;QA(reading_images!=NULL);if(reading_images){memcpy(reading_images,G.images,sizeof(G.images));memset(G.images,0,sizeof(G.images));}G.prefs.inline_images=1;G.prefs.preview_width=160;G.prefs.low_memory=0;
    rc_msglist_init(&G.msgs);G.msgs.items=ar_calloc(40,sizeof(RcMsg));G.msgs.count=G.msgs.cap=40;
    for(i=0;i<40;i++){char id[32];snprintf(id,sizeof(id),"reading-%d",i);qa_usability_message(&G.msgs.items[i],id,1795008000000LL+i*60000);}
    if(reading_images){G.msgs.items[0].files=ar_calloc(1,sizeof(RcAttachment));G.msgs.items[0].file_count=1;G.msgs.items[0].files[0].title=ar_strdup("anchor-photo.png");G.msgs.items[0].files[0].url=ar_strdup("/qa-anchor.png");G.msgs.items[0].files[0].image=1;G.images[0].url=ar_strdup("/qa-anchor.png");G.images[0].loading=1;buf_init(&G.images[0].bytes);}
    msgs_rebuild(1);redraw_dirty();scroll_chat(10);QA(!G.chat.follow);ar_strlcpy(top_id,G.msgs.items[G.chat.v[G.chat.top].msg_index].id,sizeof(top_id));
    if(reading_images){NetMsg *image=netmsg_new(NC_IMAGE);BPTR f=Open("AmiRocket:preview-qa.png",MODE_OLDFILE);char data[2048];LONG n;QA(f!=0);image->a_interval=G.image_generation;image->a_url=ar_strdup("/qa-anchor.png");image->rc=RC_OK;if(f){while((n=Read(f,data,sizeof(data)))>0)buf_append(&image->avatar,data,n);Close(f);}on_image(image);netmsg_free(image);redraw_dirty();QA(G.images[0].expanded&&!G.chat.follow);QA(!strcmp(top_id,G.msgs.items[G.chat.v[G.chat.top].msg_index].id));}
    {NetMsg *event=netmsg_new(NC_POLL_NOW);event->server_slot=G.active_server;strcpy(event->rid,G.cur_rid);event->msgs.items=ar_calloc(1,sizeof(RcMsg));event->msgs.count=event->msgs.cap=1;qa_usability_message(event->msgs.items,"incoming-reader",1795008000000LL+50*60000);on_update(event);netmsg_free(event);}
    redraw_dirty();QA(G.new_messages==1&&!G.chat.follow);QA(!strcmp(top_id,G.msgs.items[G.chat.v[G.chat.top].msg_index].id));QA(!strcmp(G.unread_anchor,"incoming-reader"));QA(!conversation_visible());
    {RcMsgList older={0};older.items=ar_calloc(1,sizeof(RcMsg));older.count=older.cap=1;qa_usability_message(older.items,"older-reader",1795007000000LL);remember_anchor();rc_msglist_merge(&G.msgs,&older,MAX_MESSAGES);rc_msglist_free(&older);msgs_rebuild(0);redraw_dirty();QA(!strcmp(top_id,G.msgs.items[G.chat.v[G.chat.top].msg_index].id));}
    latest_messages();QA(G.chat.follow&&G.new_messages==0);keyboard_message(-1);QA(G.copy_chat&&!strcmp(G.copy_id,"incoming-reader"));QA(editor_key(0x45,0));input_events();QA(!G.copy_chat);QA(editor_key(0x71,IEQUALIFIER_CONTROL));input_events();QA(G.chat.follow);
    if(reading_images){images_reset();memcpy(G.images,reading_images,sizeof(G.images));ar_free(reading_images);G.image_generation=image_generation;}G.prefs.inline_images=inline_saved;G.prefs.preview_width=preview_saved;G.prefs.low_memory=low_saved;
    rc_msglist_free(&G.msgs);G.msgs=saved;G.connected=connected;G.running_client=running;G.server_view=server;G.copy_chat=copy;ar_strlcpy(G.copy_id,copyid,sizeof(G.copy_id));ar_strlcpy(G.copy_rid,copyrid,sizeof(G.copy_rid));for(i=0;i<G.rooms.count;i++)if(!strcmp(G.rooms.items[i].rid,G.cur_rid)){G.rooms.items[i].unread=ru;G.rooms.items[i].alert=ra;G.rooms.items[i].mentions=rm;}G.boundary_unread=unread;G.read_boundary=boundary;G.new_messages=new;ar_strlcpy(G.marker_room,marker,sizeof(marker));ar_strlcpy(G.unread_anchor,anchor,sizeof(anchor));G.anchor_id[0]=0;msgs_rebuild(follow);redraw_dirty();
    qa_trace("QA completed save recovery and close risk summary\n");
    {const char *old=draft_path;ArDrafts store={0},loaded={0};Buf b;BPTR f;int unsaved,active;draft_path="RAM:AmiRocket-usability.drafts";DeleteFile(draft_path);DeleteFile("RAM:AmiRocket-usability.drafts.bak");DeleteFile("RAM:AmiRocket-usability.drafts.new");
     drafts_set(&store,"test-room","old saved draft",0);buf_init(&b);drafts_encode(&store,&b);f=Open("RAM:AmiRocket-usability.drafts.bak",MODE_NEWFILE);QA(f!=0);if(f){Write(f,b.data,b.len);Close(f);}buf_clear(&b);drafts_set(&store,"test-room","new recovered draft",0);drafts_encode(&store,&b);f=Open("RAM:AmiRocket-usability.drafts.new",MODE_NEWFILE);QA(f!=0);if(f){Write(f,b.data,b.len);Close(f);}
     QA(!draft_read(&loaded));QA(drafts_get(&loaded,"test-room")&&!strcmp(drafts_get(&loaded,"test-room")->text,"new recovered draft"));drafts_free(&loaded);drafts_free(&store);buf_free(&b);DeleteFile("RAM:AmiRocket-usability.drafts.bak");DeleteFile("RAM:AmiRocket-usability.drafts.new");draft_path=old;
     {int overlong=G.composer_overlong;G.composer_overlong=1;quit_risks(&unsaved,&active);QA(unsaved);G.composer_overlong=overlong;}
     {ArDrafts records={0};ArDrafts *saved=G.drafts;char key[512],hook[4002];int warned=G.draft_warned,pending=G.send_pending;ar_strlcpy(key,G.draft_key,sizeof(key));ar_strlcpy(hook,G.hook_buf,sizeof(hook));G.drafts=&records;G.draft_key[0]=0;strcpy(G.hook_buf,"unbound text");quit_risks(&unsaved,&active);QA(unsaved);G.hook_buf[0]=0;drafts_set(&records,"send\nserver\nuser\nroom","unconfirmed",0);G.send_pending=0;quit_risks(&unsaved,&active);QA(active>=1);drafts_free(&records);G.drafts=saved;G.draft_warned=warned;G.send_pending=pending;ar_strlcpy(G.draft_key,key,sizeof(G.draft_key));ar_strlcpy(G.hook_buf,hook,sizeof(G.hook_buf));}}
    {ArDrafts *saved=G.drafts;char key[512],text[4002];int quitting=G.quit,cursor;composer_capture();cursor=G.hook_pos;ar_strlcpy(text,G.hook_buf,sizeof(text));ar_strlcpy(key,G.draft_key,sizeof(key));G.drafts=NULL;G.draft_key[0]=0;composer_set("Unsent close-warning check",0);G.quit=0;quit_test_answer=0;request_quit();QA(!G.quit);quit_test_answer=1;request_quit();QA(G.quit);G.quit=quitting;G.drafts=saved;ar_strlcpy(G.draft_key,key,sizeof(G.draft_key));composer_set(text,cursor);}
    qa_trace("QA persistent download history, filtering and clear without deleting files\n");
    {TransferJob *jobs=ar_malloc(sizeof(transfer_jobs));char uid[64];const char *override=transfers_history_override;BPTR f;QA(jobs!=NULL);ar_strlcpy(uid,G.presence_user_id,sizeof(uid));
     if(jobs){memcpy(jobs,transfer_jobs,sizeof(transfer_jobs));memset(transfer_jobs,0,sizeof(transfer_jobs));transfers_history_override="RAM:AmiRocket-usability.transfers";DeleteFile(transfers_history_override);DeleteFile("RAM:AmiRocket-usability.transfers.bak");strcpy(G.presence_user_id,"qa-history-user");
      f=Open("RAM:qa-history-photo.png",MODE_NEWFILE);if(f){Write(f,"test",4);Close(f);}transfer_jobs[0].state=3;transfer_jobs[0].kind=NC_DOWNLOAD;transfer_jobs[0].slot=G.active_server;transfer_jobs[0].generation=G.servers[G.active_server].generation;transfer_jobs[0].serial=201;transfer_jobs[0].finished=amiga_local_ms();strcpy(transfer_jobs[0].account,G.presence_user_id);strcpy(transfer_jobs[0].path,"RAM:qa-history-photo.png");strcpy(transfer_jobs[0].status,"Completed");transfer_history_save(&transfer_jobs[0]);
      memset(transfer_jobs,0,sizeof(transfer_jobs));transfer_history_load();QA(transfer_jobs[0].state==3&&!strcmp(transfer_jobs[0].path,"RAM:qa-history-photo.png"));QA(!transfer_jobs[0].url[0]);strcpy(transfers_filter,"photo");QA(transfers_matches(&transfer_jobs[0]));strcpy(transfers_filter,"missing");QA(!transfers_matches(&transfer_jobs[0]));transfers_filter[0]=0;transfer_history_clear();QA(transfer_jobs[0].state==0&&image_file_size("RAM:qa-history-photo.png")==4);transfer_history_load();QA(!transfer_jobs[0].state);
      DeleteFile("RAM:qa-history-photo.png");DeleteFile(transfers_history_override);DeleteFile("RAM:AmiRocket-usability.transfers.bak");transfers_history_override=override;memcpy(transfer_jobs,jobs,sizeof(transfer_jobs));ar_free(jobs);}ar_strlcpy(G.presence_user_id,uid,sizeof(uid));}
    qa_trace("QA preview sizes and compact controls\n");
    {void *images=ar_malloc(sizeof(G.images));int width=G.prefs.preview_width,low=G.prefs.low_memory;BPTR f;char data[2048];LONG n;
     QA(images!=NULL);if(images){memcpy(images,G.images,sizeof(G.images));memset(G.images,0,sizeof(G.images));buf_init(&G.images[0].bytes);f=Open("AmiRocket:preview-qa.png",MODE_OLDFILE);QA(f!=0);if(f){while((n=Read(f,data,sizeof(data)))>0)buf_append(&G.images[0].bytes,data,n);Close(f);}G.prefs.low_memory=0;G.prefs.preview_width=160;QA(image_decode(0)&&G.images[0].width==160&&G.images[0].height==80);G.prefs.preview_width=320;QA(image_decode(0)&&G.images[0].width<=320&&G.images[0].width>160);QA(abs(G.images[0].width-G.images[0].height*2)<=1);G.prefs.preview_width=640;QA(image_decode(0)&&G.images[0].width<=640);images_reset();memcpy(G.images,images,sizeof(G.images));ar_free(images);}G.prefs.preview_width=width;G.prefs.low_memory=low;}
    {Object *controls;Object *gadgets[G_COUNT];int narrow=G.narrow;memcpy(gadgets,G.g,sizeof(gadgets));G.narrow=1;controls=format_tools();QA(controls&&!G.g[G_BOLD]&&!G.g[G_LINK]);if(controls)DisposeObject(controls);controls=header_tools();QA(controls!=NULL);if(controls)DisposeObject(controls);G.narrow=narrow;memcpy(G.g,gadgets,sizeof(gadgets));}
    {char original[4002];int cursor;composer_capture();cursor=G.hook_pos;ar_strlcpy(original,G.hook_buf,sizeof(original));composer_set("Repaint preserves this draft\nand its second line.",5);ActivateLayoutGadget((struct Gadget *)G.g[0],G.win,NULL,(ULONG)G.g[G_INPUT]);ActivateLayoutGadget((struct Gadget *)G.g[0],G.win,NULL,(ULONG)G.g[G_FILTER]);G.composer_repaint_pending=1;usability_actions();composer_capture();QA(!strcmp(G.hook_buf,"Repaint preserves this draft\nand its second line."));QA(!G.composer_repaint_pending);QA(G.hook_pos==5);composer_set(original,cursor);}
    qa_trace("QA image caption expansion, cloud download and exact image targets\n");
    {ChatView cv;RcMsgList list={0};RcMsg msg={0};RcAttachment file={0};int width,row,x,seen,cloud,buttons;
     chat_init(&cv);cv.no_avatars=1;cv.inline_images=1;msg.id="qa-file";msg.username="qa";msg.text="";msg.files=&file;msg.file_count=1;file.title="photo.png";file.url="/qa/photo.png";file.image=1;list.items=&msg;list.count=1;
     cv.nimages=1;cv.images[0].msg_index=0;cv.images[0].file_index=0;cv.images[0].width=40;cv.images[0].height=20;cv.images[0].state=3;
     for(width=120;width<=500;width+=380){chat_layout(&cv,G.win->RPort,width,&list,0,0,"qa","");cv.top=0;cv.visible=cv.n;seen=cloud=buttons=0;
      for(row=0;row<cv.n;row++){
       if(cv.v[row].kind==VL_FILE_ACTION)buttons++;
       if(cv.v[row].kind==VL_FILE)for(x=0;x<width;x++){int action=chat_file_action(&cv,G.win->RPort,x,row*cv.line_h);if(action>=0){seen|=1<<action;if(action==2)cloud++;}}
       if(cv.v[row].kind==VL_IMAGE){QA(chat_file_action(&cv,G.win->RPort,15,row*cv.line_h)==1);QA(chat_file_action(&cv,G.win->RPort,56,row*cv.line_h)==-1);}
      }
      QA(seen==5 && cloud==24 && !buttons);
     }chat_free(&cv);}
    {char original[4002];int cursor;composer_capture();cursor=G.hook_pos;ar_strlcpy(original,G.hook_buf,sizeof(original));composer_set("",0);draw_header();composer_capture();QA(!G.hook_buf[0]);QA(G.g[G_COMPOSELABEL]==NULL);composer_set(original,cursor);}
    qa_trace("QA transparent file cards, centered slices and filename download targets\n");
    {ChatView cv;RcMsgList list={0};RcMsg msg={0};RcAttachment file={0};struct IBox area;struct TextFont *font=G.win->RPort->Font;int gap,width,row,x;
     chat_init(&cv);cv.no_avatars=1;msg.id="qa-outline";msg.username="qa";msg.text="";msg.files=&file;msg.file_count=1;file.title="archive.lha";file.url="/qa/archive.lha";file.size=1234;list.items=&msg;list.count=1;
     if(G.chat_font)SetFont(G.win->RPort,G.chat_font);
     QA(area_box(G.g[G_MSGS],&area));
     for(gap=2;gap<=10;gap+=4)for(width=120;width<=400 && width<=area.Width;width+=280){struct IBox box=area;int title=-1,type=-1,buttons=0;box.Width=width;view_density(gap,100);chat_layout(&cv,G.win->RPort,width,&list,0,0,"qa","");cv.follow=0;
      for(row=0;row<cv.n;row++){if(cv.v[row].kind==VL_FILE){if(!cv.v[row].hl)title=row;if(cv.v[row].hl==2)type=row;}if(cv.v[row].kind==VL_FILE_ACTION)buttons++;}
      QA(title>=0 && type==title+2 && cv.v[type].len==3 && !memcmp(cv.pool.data+cv.v[type].off,"LHA",3) && !buttons);
      if(title>=0){ULONG border;int solid=1;box.Height=cv.line_h*3;cv.follow=0;cv.top=title;chat_draw(&cv,G.win->RPort,&box,&G.pens);
       QA(ReadPixel(G.win->RPort,box.Left+box.Width-10,box.Top+cv.line_h+3)==ReadPixel(G.win->RPort,box.Left+1,box.Top+cv.line_h+3));
       border=ReadPixel(G.win->RPort,box.Left+11,box.Top);for(x=11;x<=box.Width-7;x++)if(ReadPixel(G.win->RPort,box.Left+x,box.Top)!=border)solid=0;QA(solid);
       QA(chat_file_action(&cv,G.win->RPort,20,cv.line_h)==2);
       /* A one-row viewport must not let the centered text spill above/below it. */
       {ULONG above=ReadPixel(G.win->RPort,box.Left+width-30,box.Top-1),below;box.Height=cv.line_h;below=ReadPixel(G.win->RPort,box.Left+width-30,box.Top+box.Height);cv.follow=0;cv.top=title+1;chat_draw(&cv,G.win->RPort,&box,&G.pens);
        QA(ReadPixel(G.win->RPort,box.Left+width-30,box.Top-1)==above && ReadPixel(G.win->RPort,box.Left+width-30,box.Top+box.Height)==below);}
      }
     }
     chat_free(&cv);SetFont(G.win->RPort,font);view_density(atoi(prefs_extra(&G.prefs,"workspace.message_gap","5")),atoi(prefs_extra(&G.prefs,"workspace.avatar_percent","100")));
    }
    qa_trace("QA accessible icon scaling and preference ownership\n");
    {Prefs *saved=ar_malloc(sizeof(Prefs));QA(saved!=NULL);if(saved){struct Image *image;int y,x,match=1;*saved=G.prefs;prefs_set(&G.prefs,"workspace.access_large_icons","1");image=accessible_icon(&tool_send_image);QA(image!=&tool_send_image && image->Width==32 && image->Height==32 && accessible_button_size()==40);
      for(y=0;y<32;y++)for(x=0;x<32;x++)if(!!(image->ImageData[y*2+x/16]&(0x8000U>>(x%16)))!=!!(tool_send_image.ImageData[y/2]&(0x8000U>>(x/2))))match=0;
      QA(match);
      QA(preference_display_changed(saved));QA(preferences_owned_extra("workspace.access_focus") && preferences_owned_extra("workspace.notifications_until"));
      G.prefs=*saved;ar_free(saved);QA(accessible_icon(&tool_send_image)==&tool_send_image);
    }}
    qa_trace("QA owned image viewer bitmap, fit, zoom and bounded scaling\n");
    {int low=G.prefs.low_memory;memset(&image_preview,0,sizeof(image_preview));strcpy(image_preview.path,"AmiRocket:preview-qa.png");G.prefs.low_memory=0;
     QA(image_preview_scale(180,120));QA(image_preview.width==180 && image_preview.height==90);
     image_preview.zoom=100;QA(image_preview_scale(180,120));QA(image_preview.width==800 && image_preview.height==400);
     image_preview.zoom=200;QA(image_preview_scale(180,120));QA((long)image_preview.width*image_preview.height<=1000000);QA(image_preview.width>800);
     G.prefs.low_memory=1;QA(image_preview_scale(180,120));QA((long)image_preview.width*image_preview.height<=250000 && image_preview.width<=512);
     if(image_preview.picture)DisposeDTObject(image_preview.picture);
     memset(&image_preview,0,sizeof(image_preview));G.prefs.low_memory=low;
    }
    G.chat.width=0;msgs_rebuild(follow);redraw_dirty();
}
