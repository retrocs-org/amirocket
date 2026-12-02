/* Main-task UX actions. No sends or file deletion on window close. */
static int quit_risks(int *unsaved,int *active)
{
    int i,drafts=0,sends=0;*unsaved=G.composer_overlong || G.draft_warned;*active=0;
    if(!G.draft_key[0] && strspn(G.hook_buf," \t\r\n")!=strlen(G.hook_buf)){drafts++;*unsaved=1;}
    if(G.drafts)for(i=0;i<AR_DRAFT_COUNT;i++){ArDraft *d=&G.drafts->entries[i];if(d->key && d->text && d->text[0]){if(strncmp(d->key,"send\n",5))drafts++;else sends++;if(d->dirty)*unsaved=1;}}
    *active=sends?sends:G.send_pending!=0;
    for(i=0;i<TRANSFER_JOBS;i++)if(transfer_jobs[i].state==1 || transfer_jobs[i].state==2)(*active)++;
    return drafts;
}
#ifdef AR_GUI_QA
static int quit_test_answer=1;
#endif
static int confirm_quit(void)
{
    int i,unsaved,active,drafts,done=0,answer=0;char text[400];Object *root,*obj,*stay;struct Window *win;ULONG result;UWORD code;
    if(G.prefs_only)return 1;
    composer_capture();draft_checkpoint();
    if(G.drafts)for(i=0;i<AR_DRAFT_COUNT;i++){ArDraft *d=&G.drafts->entries[i];if(d->key && d->dirty && !draft_write_key(d->key,d->text,d->cursor))d->dirty=0;}
    drafts=quit_risks(&unsaved,&active);if(!drafts && !active && !unsaved)return 1;
    snprintf(text,sizeof(text),"%d unsent draft(s); %d pending send/transfer(s).\n%s\nPending transfers will be cancelled if you quit.",drafts,active,unsaved?"Some text could not be saved.\nStay to copy it before closing.":"Saved drafts will be restored next time.\nUnconfirmed sends are never retried automatically.");
#ifdef AR_GUI_QA
    if(quit_test_answer>=0)return quit_test_answer;
#endif
    root=VLayoutObject,LAYOUT_SpaceOuter,TRUE,LAYOUT_AddChild,panel_text(text),LAYOUT_AddChild,HLayoutObject,LAYOUT_AddChild,stay=panel_button(980,"Stay"),LAYOUT_AddChild,panel_button(981,"Quit"),End,CHILD_WeightedHeight,0,End;
    obj=panel_window(root,"Close AmiRocket",500);win=obj?RA_OpenWindow(obj):NULL;
    if(!win){if(obj)DisposeObject(obj);return 0;}G.panel_depth++;ActivateLayoutGadget((struct Gadget *)root,win,NULL,(ULONG)stay);
#ifdef AR_WEBSITE_SCREENSHOTS
    website_polish_capture(win,"close-warning");done=1;
#endif
    while(!done && !G.quit){while((result=RA_HandleInput(obj,&code))!=WMHI_LASTMSG){int kind=result&WMHI_CLASSMASK,id=result&WMHI_GADGETMASK;
        if(kind==WMHI_CLOSEWINDOW || (kind==WMHI_RAWKEY && ((result&WMHI_KEYMASK)==0x45 || (result&WMHI_KEYMASK)==0x44)))done=1;
        if(kind==WMHI_GADGETUP && (id==980 || id==981)){answer=id==981;done=1;}}
        if(!done)panel_wait(obj);}
    DisposeObject(obj);G.panel_depth--;return answer;
}
static int quit_in_progress;
static void request_quit(void){if(quit_in_progress)return;quit_in_progress=1;if(confirm_quit())G.quit=1;quit_in_progress=0;}
static void usability_actions(void)
{
    if(G.composer_repaint_pending && !G.panel_depth && G.win && G.g[G_INPUT]){G.composer_repaint_pending=0;SetAfPt(G.win->RPort,NULL,0);SetDrMd(G.win->RPort,JAM2);RefreshGList((struct Gadget *)G.g[G_INPUT],G.win,NULL,1);}
    if(G.narrow_pending && !G.panel_depth && G.win){G.narrow_pending=0;remember_window();apply_theme(theme_find(G.prefs.theme));}
}
static void compact_format_menu(void)
{
    long choice=plugin_choose(NULL,"Formatting","Bold\nItalic\nStrike through\nInline code\nCode block\nInsert link");
    if(choice==0)toolbar_format("*","*","text");else if(choice==1)toolbar_format("_","_","text");else if(choice==2)toolbar_format("~","~","text");else if(choice==3)toolbar_format("`","`","code");else if(choice==4)toolbar_format("```\n","\n```","code");else if(choice==5)toolbar_format("[","](https://)","label");
}
static void compact_room_menu(void)
{
    long choice=plugin_choose(NULL,"Conversation tools","Room information\nYour mentions\nAttachments\nPrevious conversation\nNext conversation\nConnection diagnostics");
    if(choice==0)members_open(4);else if(choice==1)members_open(2);else if(choice==2)members_open(3);else if(choice==3)navigation_go(-1);else if(choice==4)navigation_go(1);else if(choice==5)polish_diagnostics();
}
