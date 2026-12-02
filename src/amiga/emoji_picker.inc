/* Bounded native popup: only the current 48 cells are drawn/decoded. */
#define PICKER_PAGE 48
static struct {
    Object *obj,*grid,*search,*info,*category,*previous,*next,*insert;
    struct Window *win;struct Hook render_hook,idcmp_hook;
    int indices[PICKER_PAGE],count,total,offset,selected,group,dirty,slot,generation,revision,loading,image_revision;
    char query[96],rid[64],caption[160],page[80];
} emoji_picker;
static int picker_reaction_mode;static char picker_reaction_id[96];
static const char *picker_categories[]={"All emoji","Smileys & Emotion","People & Body","Animals & Nature","Food & Drink","Travel & Places","Activities","Objects","Symbols","Flags","Workspace custom"};
static int emoji_picker_current(void)
{return emoji_picker.win&&emoji_picker.slot==G.active_server&&emoji_picker.generation==G.servers[G.active_server].generation&&!strcmp(emoji_picker.rid,G.cur_rid);}
static void emoji_picker_caption(void)
{
    const char *code=emoji_picker.selected>=0&&emoji_picker.selected<emoji_picker.count?emoji_insert_code(emoji_picker.indices[emoji_picker.selected]):NULL;
    snprintf(emoji_picker.caption,sizeof(emoji_picker.caption),code?":%s:":"No matching emoji",code?code:"");
    SetGadgetAttrs((struct Gadget *)emoji_picker.info,emoji_picker.win,NULL,GA_Text,(ULONG)emoji_picker.caption,TAG_END);
    SetGadgetAttrs((struct Gadget *)emoji_picker.insert,emoji_picker.win,NULL,GA_Disabled,!code||!emoji_picker_current(),TAG_END);
}
static void emoji_picker_refresh(int reset)
{
    emoji_picker.image_revision=G.image_revision;
    emoji_picker.revision=G.servers[G.active_server].custom_revision;emoji_picker.loading=G.servers[G.active_server].custom_loading;
    if(reset)emoji_picker.offset=0;
    emoji_picker.count=emoji_search(emoji_picker.query,emoji_picker.group,emoji_picker.offset,emoji_picker.indices,PICKER_PAGE,&emoji_picker.total);
    emoji_picker.selected=emoji_picker.count?0:-1;
    snprintf(emoji_picker.page,sizeof(emoji_picker.page),"%s: %d-%d / %d",picker_categories[emoji_picker.group],emoji_picker.count?emoji_picker.offset+1:0,emoji_picker.offset+emoji_picker.count,emoji_picker.total);
    SetGadgetAttrs((struct Gadget *)emoji_picker.category,emoji_picker.win,NULL,GA_Text,(ULONG)emoji_picker.page,TAG_END);
    SetGadgetAttrs((struct Gadget *)emoji_picker.previous,emoji_picker.win,NULL,GA_Disabled,!emoji_picker.offset,TAG_END);
    SetGadgetAttrs((struct Gadget *)emoji_picker.next,emoji_picker.win,NULL,GA_Disabled,emoji_picker.offset+emoji_picker.count>=emoji_picker.total,TAG_END);
    emoji_picker_caption();
    if(emoji_picker.group==10&&!emoji_picker.count){const char *info=emoji_picker.loading?"Loading workspace emoji...":G.servers[G.active_server].custom_error?"Custom emoji unavailable; try Refresh":G.prefs.low_memory?"Custom image downloads disabled in low-resource mode":"No workspace emoji; connect and choose Refresh";SetGadgetAttrs((struct Gadget *)emoji_picker.info,emoji_picker.win,NULL,GA_Text,(ULONG)info,TAG_END);}
    emoji_picker.dirty=1;
}
static void emoji_picker_draw(void)
{
    struct IBox box;struct RastPort *rp;struct TextFont *font;int cellw,cellh,i,size;
    if(!emoji_picker.win||!emoji_picker.dirty||!area_box(emoji_picker.grid,&box))return;
    rp=emoji_picker.win->RPort;font=rp->Font;if(G.chat_font)SetFont(rp,G.chat_font);size=16;
    cellw=box.Width/8;cellh=box.Height/6;if(cellw<1||cellh<1){SetFont(rp,font);return;}
    SetAPen(rp,G.pens.bg);RectFill(rp,box.Left,box.Top,box.Left+box.Width-1,box.Top+box.Height-1);
    for(i=0;i<emoji_picker.count;i++){
        int x=box.Left+(i%8)*cellw,y=box.Top+(i/8)*cellh,index=emoji_picker.indices[i];
        if(i==emoji_picker.selected){SetAPen(rp,G.pens.highlight);RectFill(rp,x+1,y+1,x+cellw-2,y+cellh-2);}
        if(index<CUSTOM_EMOJI_BASE||(G.prefs.show_emoji&&!G.prefs.low_memory))view_emoji_sized(rp,&G.pens,x+(cellw-size)/2,y+(cellh-size)/2,index,size);
        else{SetAPen(rp,G.pens.text);Move(rp,x+cellw/2,y+cellh/2+rp->TxBaseline/2);Text(rp,":",1);}
    }
    SetFont(rp,font);emoji_picker.dirty=0;
}
static int emoji_picker_hit(int mx,int my)
{
    struct IBox box;int column,row,index;
    if(!area_box(emoji_picker.grid,&box)||box.Width<8||box.Height<6||mx<box.Left||my<box.Top||mx>=box.Left+box.Width||my>=box.Top+box.Height)return -1;
    column=(mx-box.Left)/(box.Width/8);row=(my-box.Top)/(box.Height/6);if(column>=8||row>=6)return -1;
    index=row*8+column;return index<emoji_picker.count?index:-1;
}
static ULONG emoji_picker_render(struct Hook *hook,Object *obj,APTR message)
{(void)hook;(void)obj;(void)message;emoji_picker.dirty=1;return 0;}
static ULONG emoji_picker_idcmp(struct Hook *hook,APTR obj,struct IntuiMessage *message)
{
    (void)hook;(void)obj;
    if(message->Class==IDCMP_MOUSEBUTTONS&&message->Code==SELECTDOWN){int index=emoji_picker_hit(message->MouseX,message->MouseY);
        if(index>=0){emoji_picker.selected=index;emoji_picker_caption();emoji_picker.dirty=1;}}
    return 0;
}
static int emoji_picker_insert(void)
{
    const char *code;char token[192];int rc;
    if(!emoji_picker_current()||emoji_picker.selected<0||emoji_picker.selected>=emoji_picker.count)return 0;
    if(emoji_picker.revision!=G.servers[G.active_server].custom_revision){emoji_picker_refresh(1);return 0;}
    code=emoji_insert_code(emoji_picker.indices[emoji_picker.selected]);if(!code)return 0;
    if(picker_reaction_mode){NetMsg *m;if(!G.connected||G.offline_view||G.inline_reaction_pending)return 0;m=netmsg_new(NC_REACT);if(!m)return 0;m->a_rid=ar_strdup(emoji_picker.rid);m->a_uid=ar_strdup(picker_reaction_id);m->a_text=ar_strdup(code);m->a_verify=1;m->a_interval=-1;if(!m->a_rid||!m->a_uid||!m->a_text){netmsg_free(m);return 0;}G.inline_reaction_pending=1;send_cmd(m);return 1;}
    snprintf(token,sizeof(token),":%s:",code);rc=plugin_insert(NULL,token);
    if(rc<0){SetGadgetAttrs((struct Gadget *)emoji_picker.info,emoji_picker.win,NULL,GA_Text,(ULONG)"Message is full; emoji was not inserted",TAG_END);return 0;}
    return 1;
}
static Object *emoji_picker_build(void)
{
    Object *root,*obj;
    memset(&emoji_picker.render_hook,0,sizeof(struct Hook));emoji_picker.render_hook.h_Entry=(HOOKFUNC)HookEntry;emoji_picker.render_hook.h_SubEntry=(HOOKFUNC)emoji_picker_render;
    memset(&emoji_picker.idcmp_hook,0,sizeof(struct Hook));emoji_picker.idcmp_hook.h_Entry=(HOOKFUNC)HookEntry;emoji_picker.idcmp_hook.h_SubEntry=(HOOKFUNC)emoji_picker_idcmp;
    root=VLayoutObject,LAYOUT_SpaceOuter,TRUE,LAYOUT_VertSpacing,5,
        LAYOUT_AddChild,emoji_picker.search=mk_string(880,emoji_picker.query,95,0),CHILD_Label,panel_label("Search (Enter)"),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,HLayoutObject,
            LAYOUT_AddChild,panel_button(881,"< Group"),CHILD_WeightedWidth,0,
            LAYOUT_AddChild,emoji_picker.category=panel_button(882,"Smileys & Emotion"),
            LAYOUT_AddChild,panel_button(883,"Group >"),CHILD_WeightedWidth,0,
            LAYOUT_AddChild,panel_button(890,"Custom"),CHILD_WeightedWidth,0,
            LAYOUT_AddChild,panel_button(891,"Refresh"),CHILD_WeightedWidth,0,
        End,CHILD_WeightedHeight,0,
        LAYOUT_AddChild,emoji_picker.grid=SpaceObject,GA_ID,884,GA_ReadOnly,TRUE,SPACE_MinWidth,320,SPACE_MinHeight,168,SPACE_Transparent,TRUE,SPACE_RenderHook,(ULONG)&emoji_picker.render_hook,End,
        LAYOUT_AddChild,emoji_picker.info=panel_button(885,"Select an emoji"),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,panel_text("Click a face or use arrow keys; Insert adds it to your draft.\nSearch checks names and aliases. No message is sent."),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,HLayoutObject,
            LAYOUT_AddChild,emoji_picker.previous=panel_button(886,"Prev"),
            LAYOUT_AddChild,emoji_picker.next=panel_button(887,"Next"),
            LAYOUT_AddChild,emoji_picker.insert=panel_button(888,"Insert"),
            LAYOUT_AddChild,panel_button(889,"Cancel"),
        End,CHILD_WeightedHeight,0,
    End;
    obj=panel_window(root,"Choose emoji",520);
    if(obj)SetAttrs(obj,WA_IDCMP,IDCMP_CLOSEWINDOW|IDCMP_RAWKEY|IDCMP_GADGETUP|IDCMP_MOUSEBUTTONS|IDCMP_NEWSIZE|IDCMP_REFRESHWINDOW,
        WINDOW_IDCMPHook,(ULONG)&emoji_picker.idcmp_hook,WINDOW_IDCMPHookBits,IDCMP_MOUSEBUTTONS,TAG_END);
    return obj;
}
static void emoji_picker_open(void)
{
    ULONG result;UWORD code;int done=0;
    if(emoji_picker.win||!G.win)return;
    composer_capture();custom_emoji_ensure();emoji_picker.slot=G.active_server;emoji_picker.generation=G.servers[G.active_server].generation;ar_strlcpy(emoji_picker.rid,G.cur_rid,sizeof(emoji_picker.rid));
    emoji_picker.group=1;emoji_picker.query[0]=0;emoji_picker.obj=emoji_picker_build();emoji_picker.win=emoji_picker.obj?RA_OpenWindow(emoji_picker.obj):NULL;
    if(!emoji_picker.win){if(emoji_picker.obj)DisposeObject(emoji_picker.obj);return;}
    G.panel_depth++;emoji_picker_refresh(1);
    while(!done&&!G.quit){
        while((result=RA_HandleInput(emoji_picker.obj,&code))!=WMHI_LASTMSG){
            switch(result&WMHI_CLASSMASK){
            case WMHI_CLOSEWINDOW:done=1;break;
            case WMHI_RAWKEY:
                if(code==0x45)done=1;
                else if(code==0x44)done=emoji_picker_insert();
                else if(code>=0x4c&&code<=0x4f&&emoji_picker.count){int next=emoji_picker.selected+(code==0x4c?-8:code==0x4d?8:code==0x4e?1:-1);if(next>=0&&next<emoji_picker.count){emoji_picker.selected=next;emoji_picker_caption();emoji_picker.dirty=1;}}
                break;
            case WMHI_GADGETUP:switch(result&WMHI_GADGETMASK){
                case 880:ar_strlcpy(emoji_picker.query,str_of(emoji_picker.search),sizeof(emoji_picker.query));if(*emoji_picker.query)emoji_picker.group=0;emoji_picker_refresh(1);break;
                case 881:emoji_picker.group=(emoji_picker.group+10)%11;emoji_picker_refresh(1);break;
                case 883:emoji_picker.group=(emoji_picker.group+1)%11;emoji_picker_refresh(1);break;
                case 890:emoji_picker.group=10;emoji_picker.query[0]=0;SetGadgetAttrs((struct Gadget *)emoji_picker.search,emoji_picker.win,NULL,STRINGA_TextVal,(ULONG)"",TAG_END);emoji_picker_refresh(1);break;
                case 891:if(G.connected){G.servers[G.active_server].custom_attempted=0;custom_emoji_ensure();}emoji_picker_refresh(1);break;
                case 886:if(emoji_picker.offset>=PICKER_PAGE){emoji_picker.offset-=PICKER_PAGE;emoji_picker_refresh(0);}break;
                case 887:if(emoji_picker.offset+emoji_picker.count<emoji_picker.total){emoji_picker.offset+=PICKER_PAGE;emoji_picker_refresh(0);}break;
                case 888:done=emoji_picker_insert();break;
                case 889:done=1;break;
                }break;
            }
        }
        if(emoji_picker.image_revision!=G.image_revision){emoji_picker.image_revision=G.image_revision;emoji_picker.dirty=1;}
        if(emoji_picker_current()&&(emoji_picker.revision!=G.servers[G.active_server].custom_revision||emoji_picker.loading!=G.servers[G.active_server].custom_loading))emoji_picker_refresh(1);
        if(!emoji_picker_current()){SetGadgetAttrs((struct Gadget *)emoji_picker.info,emoji_picker.win,NULL,GA_Text,(ULONG)"Conversation changed; close and reopen",TAG_END);SetGadgetAttrs((struct Gadget *)emoji_picker.insert,emoji_picker.win,NULL,GA_Disabled,TRUE,TAG_END);}
        if(!done&&!G.quit){emoji_picker_draw();panel_wait(emoji_picker.obj);}
    }
    emoji_picker.win=NULL;DisposeObject(emoji_picker.obj);emoji_picker.obj=NULL;G.panel_depth--;
    if(G.win)ActivateLayoutGadget((struct Gadget *)G.g[0],G.win,NULL,(ULONG)G.g[G_INPUT]);
}

static void emoji_picker_reaction(void)
{
    if(!G.copy_chat||strcmp(G.copy_rid,G.cur_rid)||!G.connected||G.offline_view)return;
    ar_strlcpy(picker_reaction_id,G.copy_id,sizeof(picker_reaction_id));picker_reaction_mode=1;emoji_picker_open();picker_reaction_mode=0;
}
