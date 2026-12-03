static void qa_custom_emoji_and_members(void)
{
    int connected=G.connected,running=G.running_client,low=G.prefs.low_memory,enabled=G.prefs.show_emoji,i;
    CustomEmojiList old=G.servers[G.active_server].custom_emoji;
    const char *catalogue="{\"emojis\":{\"update\":[{\"name\":\"sonic-party\",\"extension\":\"gif\",\"aliases\":[\"party-sonic\"]},{\"name\":\"rocket-test\",\"extension\":\"png\",\"aliases\":[]}]}}";
    qa_trace("QA custom emoji PNG/GIF, legacy aliases and workspace markers\n");
    G.connected=G.running_client=0;G.prefs.low_memory=0;G.prefs.show_emoji=1;avatar_reset();
    for(i=0;i<80;i++){char key[32];snprintf(key,sizeof(key),"%ccache-test-%d",1,i);avatar_get(key,16);}
    avatar_get("user-after-many-emoji",16);QA(G.avatar_count==81 && !strcmp(G.avatars[80].user,"user-after-many-emoji"));avatar_reset();
    for(i=0;i<64;i++){char user[32];snprintf(user,sizeof(user),"avatar-user-%d",i);avatar_get(user,16);}
    QA(G.avatar_count==64);avatar_get("new-visible-user",16);QA(G.avatar_count==64&&!strcmp(G.avatars[0].user,"new-visible-user"));
    avatar_get("new-visible-user",32);QA(G.avatar_count==64&&!strcmp(G.avatars[1].user,"new-visible-user")&&G.avatars[1].size==32);avatar_reset();
    memset(&G.servers[G.active_server].custom_emoji,0,sizeof(CustomEmojiList));
    QA(custom_emoji_parse(&G.servers[G.active_server].custom_emoji,catalogue,strlen(catalogue))==0);
    emoji_use_custom(&G.servers[G.active_server].custom_emoji);
    QA(emoji_resolve_code("metal",5)==emoji_by_cp(0x1f918));
    QA(emoji_resolve_code("party-sonic",11)==CUSTOM_EMOJI_BASE);
    for(i=0;i<2;i++){
        char key[96],bytes[4096];BPTR file;LONG length;NetMsg reply;struct BitMap *bitmap;
        const CustomEmoji *entry=emoji_custom_at(CUSTOM_EMOJI_BASE+i);
        snprintf(key,sizeof(key),"%c%d:%s:%s:%08lx",1,i,entry->name,entry->extension,2166136261UL);
        avatar_get(key,16);file=Open(i?"AmiRocket:custom-emoji.png":"AmiRocket:custom-emoji.gif",MODE_OLDFILE);length=file?Read(file,bytes,sizeof(bytes)):-1;if(file)Close(file);QA(length>0);
        memset(&reply,0,sizeof(reply));buf_init(&reply.avatar);if(length>0)buf_append(&reply.avatar,bytes,length);reply.a_user=key;reply.a_interval=G.avatar_generation;reply.rc=RC_OK;on_avatar(&reply);buf_free(&reply.avatar);
        bitmap=avatar_get(key,16);QA(bitmap!=NULL);
        if(bitmap){ULONG before,after;
            SetAPen(G.win->RPort,G.pens.bg);RectFill(G.win->RPort,4,50,23,69);WaitBlit();before=ReadPixel(G.win->RPort,4,50);
            custom_emoji_draw(G.win->RPort,&G.pens,4,50,CUSTOM_EMOJI_BASE+i,16);WaitBlit();after=ReadPixel(G.win->RPort,4,50);
            printf("Custom %s transparent corner: %lu -> %lu\n",entry->extension,before,after);QA(after==before);
        }

    }
    { Buf encoded;buf_init(&encoded);utf8_to_latin1_ex(&encoded,":sonic-party:",0,1);QA(encoded.len==3 && emoji_mark_index(encoded.data,encoded.len)==CUSTOM_EMOJI_BASE);buf_free(&encoded); }
    qa_trace("QA emoji picker: search, paging, mouse hit and draft insertion\n");
    emoji_picker.slot=G.active_server;emoji_picker.generation=G.servers[G.active_server].generation;ar_strlcpy(emoji_picker.rid,G.cur_rid,sizeof(emoji_picker.rid));emoji_picker.group=0;ar_strlcpy(emoji_picker.query,"thermometer_face",sizeof(emoji_picker.query));
    emoji_picker.obj=emoji_picker_build();emoji_picker.win=emoji_picker.obj?RA_OpenWindow(emoji_picker.obj):NULL;QA(emoji_picker.win!=NULL);
    if(emoji_picker.win){struct IBox box;int first;
        emoji_picker_refresh(1);emoji_picker_draw();QA(emoji_picker.count==1 && emoji_picker.indices[0]==emoji_by_cp(0x1f912));
        QA(area_box(emoji_picker.grid,&box));QA(emoji_picker_hit(box.Left+2,box.Top+2)==0);QA(emoji_picker_hit(box.Left-1,box.Top)==-1);
        composer_set("before after",7);QA(emoji_picker_insert());composer_capture();QA(!strcmp(G.hook_buf,"before :thermometer_face:after"));
        emoji_picker.group=10;ar_strlcpy(emoji_picker.query,"party-sonic",sizeof(emoji_picker.query));emoji_picker_refresh(1);QA(emoji_picker.count==1 && emoji_picker.indices[0]==CUSTOM_EMOJI_BASE);
        composer_set("custom ",7);QA(emoji_picker_insert());composer_capture();QA(!strcmp(G.hook_buf,"custom :sonic-party:"));
        emoji_picker.group=0;emoji_picker.query[0]=0;emoji_picker_refresh(1);QA(emoji_picker.count==PICKER_PAGE && emoji_picker.total==emoji_count+2);first=emoji_picker.indices[0];
        emoji_picker.offset=PICKER_PAGE;emoji_picker_refresh(0);QA(emoji_picker.count==PICKER_PAGE && emoji_picker.indices[0]!=first);
        ar_strlcpy(emoji_picker.query,"no_such_emoji_zzzz",sizeof(emoji_picker.query));emoji_picker_refresh(1);QA(emoji_picker.count==0 && !emoji_picker_insert());
        emoji_picker.group=1;emoji_picker.query[0]=0;emoji_picker_refresh(1);
        G.servers[G.active_server].custom_revision++;QA(!emoji_picker_insert());QA(emoji_picker.revision==G.servers[G.active_server].custom_revision);
        composer_set("keep my draft",4);emoji_picker.generation++;QA(!emoji_picker_insert());composer_capture();QA(!strcmp(G.hook_buf,"keep my draft")&&G.hook_pos==4);
        emoji_picker.win=NULL;DisposeObject(emoji_picker.obj);emoji_picker.obj=NULL;
    }
    avatar_reset();custom_emoji_free(&G.servers[G.active_server].custom_emoji);G.servers[G.active_server].custom_emoji=old;emoji_use_custom(&G.servers[G.active_server].custom_emoji);
    qa_trace("QA members sidebar, stale replies and composer preservation\n");
    composer_set("member panel draft",7);qa_trace("QA members opening\n");members_toggle();qa_trace("QA members opened\n");QA(G.members_visible && G.g[G_MEMBERPANEL]);
    QA(G.member_online && G.g[G_MEMBERDM] && !G.g[G_MEMBEROPEN] && !G.g[G_MEMBERSAVE]);
    if(G.g[G_MEMBERPANEL]){
        NetMsg reply;memset(&reply,0,sizeof(reply));reply.rc=RC_OK;reply.server_slot=G.active_server;reply.server_generation=G.servers[G.active_server].generation;reply.a_before=G.member_serial;reply.a_rid=G.cur_rid;reply.a_interval=2;
        ar_strlcpy(G.member_rid,G.cur_rid,sizeof(G.member_rid));G.member_slot=G.active_server;
        reply.members="alice\tAlice\tonline\nbob\tBob\toffline\n";members_reply(&reply);qa_trace("QA members loaded\n");
        QA(G.member_view.n==2 && G.member_total==2 && G.member_view.r[0].presence==1 && G.member_view.r[1].presence==0);
        reply.a_before--;reply.members="wrong\tWrong\tonline\n";members_reply(&reply);QA(G.member_view.n==2);
        {STRPTR exported;NetMsg detail;memset(&detail,0,sizeof(detail));detail.kind=NC_PROFILE;detail.rc=RC_OK;detail.server_slot=G.active_server;detail.server_generation=G.servers[G.active_server].generation;detail.a_before=G.member_serial;detail.a_rid=G.cur_rid;detail.members="Username: alice\nPresence: online\nAbout: Retro computers\n";
         members_reply(&detail);exported=(STRPTR)DoGadgetMethod((struct Gadget *)G.g[G_MEMBERDETAIL],G.win,NULL,GM_TEXTEDITOR_ExportText,NULL);QA(exported&&strstr((char *)exported,"Retro computers"));if(exported)FreeVec(exported);
         G.member_mode=1;detail.kind=NC_ROOM_SEARCH;detail.a_verify=1;detail.a_interval=1;rc_msglist_init(&detail.msgs);detail.msgs.items=ar_calloc(1,sizeof(RcMsg));detail.msgs.count=detail.msgs.cap=1;detail.msgs.items[0].id=ar_strdup("inspector-search");detail.msgs.items[0].username=ar_strdup("alice");detail.msgs.items[0].text=ar_strdup("Search result from server");members_reply(&detail);QA(G.member_results.count==1&&G.member_view.n==1&&strstr(G.member_view.r[0].label,"Search result"));
         detail.a_verify=0;detail.members="wrong\tWrong\tonline\n";members_reply(&detail);QA(G.member_results.count==1&&G.member_view.n==1);
         G.member_mode=3;detail.a_verify=3;detail.kind=NC_ROOM_FILES;detail.a_interval=1;detail.msgs.items=ar_calloc(1,sizeof(RcMsg));detail.msgs.count=detail.msgs.cap=1;detail.msgs.items[0].id=ar_strdup("inspector-file");detail.msgs.items[0].files=ar_calloc(1,sizeof(RcAttachment));detail.msgs.items[0].file_count=1;detail.msgs.items[0].files[0].title=ar_strdup("server-image.png");detail.msgs.items[0].files[0].url=ar_strdup("/file-upload/f1/server-image.png");detail.msgs.items[0].files[0].image=1;members_reply(&detail);QA(G.member_results.count==1&&strstr(G.member_view.r[0].label,"server-image.png"));
        }
        qa_trace("QA members clearing offline\n");members_ensure();qa_trace("QA members cleared\n");QA(G.member_view.n==0 && !G.member_loaded && !G.member_pending && G.member_results.count==0);
        qa_trace("QA members closing\n");members_toggle();qa_trace("QA members closed\n");QA(!G.members_visible && !G.g[G_MEMBERPANEL]);composer_capture();QA(!strcmp(G.hook_buf,"member panel draft") && G.hook_pos==7);
    }
    {int mode;for(mode=1;mode<=4;mode++){
        printf("QA inspector view %d opening\n",mode);
        members_open(mode);QA(G.members_visible&&G.member_mode==mode&&!G.g[G_MEMBERDM]&&!G.g[G_MEMBERONLINE]);
        QA((G.g[G_MEMBERFILTER]!=NULL)==(mode==1||mode==3));QA((G.g[G_MEMBERLIST]!=NULL)==(mode!=4));
        QA((G.g[G_MEMBEROPEN]!=NULL)==(mode==3));QA((G.g[G_MEMBERSAVE]!=NULL)==(mode==3));
        printf("QA inspector view %d closing\n",mode);members_open(mode);QA(!G.members_visible);
    }}
    qa_trace("QA account status choices, stale replies and confirmation\n");
    {NetMsg reply;char uid[64];ULONG selected=1;int j;
        ar_strlcpy(uid,G.presence_user_id,sizeof(uid));ar_strlcpy(G.presence_user_id,"qa-self",sizeof(G.presence_user_id));G.connected=1;
        account_status.slot=G.active_server;account_status.generation=G.servers[G.active_server].generation;ar_strlcpy(account_status.uid,"qa-self",sizeof(account_status.uid));account_status.serial++;account_status.selected=-1;account_status.confirmed=0;
        account_status.obj=account_status_build();account_status.win=account_status.obj?RA_OpenWindow(account_status.obj):NULL;QA(account_status.win!=NULL);
        if(account_status.win){
            GetAttr(GA_Selected,account_status.change,&selected);QA(!selected);
            memset(&reply,0,sizeof(reply));reply.kind=NC_USER_STATUS_GET;reply.rc=RC_OK;reply.server_slot=G.active_server;reply.server_generation=account_status.generation;reply.a_before=account_status.serial;reply.a_pass="away";
            account_status_reply(&reply);QA(account_status.selected==1);
            for(j=0;j<4;j++){GetAttr(GA_Selected,account_status.choice[j],&selected);QA((selected!=0)==(j==1));}
            reply.a_before--;reply.a_pass="busy";account_status_reply(&reply);QA(account_status.selected==1);
            account_status.busy=1;account_status.request_kind=NC_USER_STATUS_GET;account_status.deadline=amiga_local_ms()-1;account_status_tick();QA(!account_status.busy);reply.a_before++;reply.a_pass="busy";account_status_reply(&reply);QA(account_status.selected==1);reply.a_before=account_status.serial;reply.a_pass="online";account_status_reply(&reply);QA(account_status.selected==0);
            reply.rc=RC_ERR_SERVER;account_status_reply(&reply);QA(account_status.selected==0&&!account_status.confirmed);
            ar_strlcpy(G.presence_user_id,"another-user",sizeof(G.presence_user_id));reply.rc=RC_OK;account_status_reply(&reply);QA(account_status.selected==0);
            account_status.win=NULL;DisposeObject(account_status.obj);account_status.obj=NULL;account_status.serial++;
        }
        ar_strlcpy(G.presence_user_id,uid,sizeof(G.presence_user_id));
    }
    qa_theme_packages();
    G.connected=connected;G.running_client=running;G.prefs.low_memory=low;G.prefs.show_emoji=enabled;
    {ULONG text=0;QA(GetAttr(GA_Text,G.g[G_SEND],&text) && text && !strcmp((char *)text,"Send"));}
}
