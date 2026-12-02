/* Native theme editing/import/export. Colours are data, never executable code. */
static const char *prefs_shared_dir(const Prefs *prefs)
{return prefs_extra(prefs,"workspace.data_dir",G.prefs_only?prefs_extra(prefs,"workspace.install_dir","PROGDIR:"):"PROGDIR:");}
static int prefs_pick_file(struct Window *win,int save,const char *title,const char *name,char path[512])
{
    struct FileRequester *fr=AllocAslRequestTags(ASL_FileRequest,ASLFR_Window,(ULONG)win,ASLFR_TitleText,(ULONG)title,ASLFR_DoSaveMode,save,ASLFR_InitialFile,(ULONG)(name?name:""),TAG_END);int ok=0;
    if(!fr)return 0;
    if(AslRequestTags(fr,TAG_END)){ar_strlcpy(path,fr->fr_Drawer,512);ok=fr->fr_File[0]&&AddPart(path,fr->fr_File,512);}
    FreeAslRequest(fr);if(save&&ok){BPTR lock=Lock(path,ACCESS_READ);if(lock){struct EasyStruct prompt={sizeof(prompt),0,"Replace file","Replace the selected file?","Replace|Cancel"};UnLock(lock);ok=EasyRequest(win,&prompt,NULL)==1;}}
    return ok;
}
static void prefs_theme_label(PrefsPanel *panel)
{SetGadgetAttrs((struct Gadget *)panel->theme_button,panel->win,NULL,GA_Text,(ULONG)theme_get(panel->theme)->name,TAG_END);}
static int prefs_theme_install(PrefsPanel *panel,const ArThemeFile *file)
{
    char error[192],path[512],name[48];BPTR lock;
    ar_strlcpy(path,prefs_shared_dir(panel->plugin_draft),sizeof(path));AddPart(path,"Themes",sizeof(path));snprintf(name,sizeof(name),"%s.artheme",file->id);if(!AddPart(path,name,sizeof(path)))return 0;
    lock=Lock(path,ACCESS_READ);if(lock){struct EasyStruct prompt={sizeof(prompt),0,"Replace custom theme","Replace the custom theme with this id?","Replace|Cancel"};UnLock(lock);if(EasyRequest(panel->win,&prompt,NULL)!=1)return 0;}
    if(theme_install_file(file,prefs_shared_dir(panel->plugin_draft),error,sizeof(error))<0){request("Theme",error);return 0;}
    {struct DateStamp now;char revision[80];DateStamp(&now);snprintf(revision,sizeof(revision),"%ld-%ld-%ld",now.ds_Days,now.ds_Minute,now.ds_Tick);prefs_set(panel->plugin_draft,"workspace.theme_revision",revision);}
    theme_catalog_load(prefs_shared_dir(panel->plugin_draft));panel->theme=theme_find(file->id);prefs_theme_label(panel);return 1;
}
static void prefs_theme_import(PrefsPanel *panel)
{
    char path[512],error[192];ArThemeFile file;
    if(!prefs_pick_file(panel->win,0,"Import AmiRocket .artheme file",NULL,path))return;
    if(theme_read_file(path,&file,error,sizeof(error))<0){request("Import theme",error);return;}
    prefs_theme_install(panel,&file);
}
static void prefs_theme_export(PrefsPanel *panel)
{
    char path[512],name[64],error[192];ArThemeFile file;theme_to_file(panel->theme,&file);snprintf(name,sizeof(name),"%s.artheme",file.id);
    if(prefs_pick_file(panel->win,1,"Export AmiRocket theme",name,path)&&theme_save_file(path,&file,error,sizeof(error))<0)request("Export theme",error);
}
static struct {ArThemeFile draft;Object *obj,*list,*color,*id,*name,*notice,*preview;struct Window *win;struct Hook preview_hook;struct List nodes;int selected,preview_ready;LONG preview_pens[5];} theme_editor;
static void theme_editor_preview_release(void)
{
    int i;if(theme_editor.preview_ready&&theme_editor.win)for(i=0;i<5;i++)if(theme_editor.preview_pens[i]>=0)ReleasePen(theme_editor.win->WScreen->ViewPort.ColorMap,theme_editor.preview_pens[i]);
    theme_editor.preview_ready=0;
}
static ULONG theme_editor_preview_hook(struct Hook *hook,Object *obj,APTR message)
{(void)hook;(void)obj;(void)message;return 0;}
static void theme_editor_preview_draw(void)
{
    struct IBox box;struct RastPort *rp;int i,split,swatch,baseline;const int roles[]={TC_BG,TC_TEXT,TC_FILL,TC_FILLTEXT};
    if(!theme_editor.win||!area_box(theme_editor.preview,&box))return;
    rp=theme_editor.win->RPort;
    if(!theme_editor.preview_ready){for(i=0;i<5;i++){ULONG color=theme_editor.draft.rgb[i==4?theme_editor.selected:roles[i]];theme_editor.preview_pens[i]=ObtainBestPen(theme_editor.win->WScreen->ViewPort.ColorMap,((color>>16)&255)*0x01010101UL,((color>>8)&255)*0x01010101UL,(color&255)*0x01010101UL,OBP_Precision,PRECISION_IMAGE,TAG_END);}theme_editor.preview_ready=1;}
    split=box.Left+box.Width/2;swatch=box.Left+box.Width-32;baseline=box.Top+(box.Height-rp->TxHeight)/2+rp->TxBaseline;
    SetAPen(rp,theme_editor.preview_pens[0]>=0?theme_editor.preview_pens[0]:G.pens.bg);RectFill(rp,box.Left,box.Top,split-1,box.Top+box.Height-1);
    SetAPen(rp,theme_editor.preview_pens[1]>=0?theme_editor.preview_pens[1]:G.pens.text);Move(rp,box.Left+6,baseline);Text(rp,"Message text",12);
    SetAPen(rp,theme_editor.preview_pens[2]>=0?theme_editor.preview_pens[2]:G.pens.accent);RectFill(rp,split,box.Top,swatch-1,box.Top+box.Height-1);
    SetAPen(rp,theme_editor.preview_pens[3]>=0?theme_editor.preview_pens[3]:G.pens.accent_text);Move(rp,split+6,baseline);Text(rp,"Selected",8);
    SetAPen(rp,theme_editor.preview_pens[4]>=0?theme_editor.preview_pens[4]:G.pens.bg);RectFill(rp,swatch,box.Top,box.Left+box.Width-1,box.Top+box.Height-1);
}
static void theme_editor_rows(void)
{
    int i;SetGadgetAttrs((struct Gadget *)theme_editor.list,theme_editor.win,NULL,LISTBROWSER_Labels,~0UL,TAG_END);free_list(&theme_editor.nodes);
    for(i=0;i<AR_THEME_COLORS;i++){char label[96];struct Node *node;snprintf(label,sizeof(label),"%-17s #%06lX",ar_theme_color_keys[i],theme_editor.draft.rgb[i]);node=AllocListBrowserNode(1,LBNA_Column,0,LBNCA_CopyText,TRUE,LBNCA_Text,(ULONG)label,TAG_END);if(node)AddTail(&theme_editor.nodes,node);}
    SetGadgetAttrs((struct Gadget *)theme_editor.list,theme_editor.win,NULL,LISTBROWSER_Labels,(ULONG)&theme_editor.nodes,LISTBROWSER_Selected,theme_editor.selected,TAG_END);
    RefreshGList((struct Gadget *)theme_editor.list,theme_editor.win,NULL,1);
}
static void theme_editor_select(int row)
{
    char color[16];if(row<0||row>=AR_THEME_COLORS)return;theme_editor.selected=row;theme_editor_preview_release();snprintf(color,sizeof(color),"%06lX",theme_editor.draft.rgb[row]);SetGadgetAttrs((struct Gadget *)theme_editor.color,theme_editor.win,NULL,STRINGA_TextVal,(ULONG)color,TAG_END);
}
static int theme_editor_color(void)
{
    const char *text=str_of(theme_editor.color);unsigned long value=0;int i;if(*text=='#')text++;
    if(strlen(text)!=6)return 0;
    for(i=0;i<6;i++){int digit=text[i];if(digit>='0'&&digit<='9')digit-='0';else if(digit>='A'&&digit<='F')digit=digit-'A'+10;else if(digit>='a'&&digit<='f')digit=digit-'a'+10;else return 0;value=(value<<4)|digit;}
    theme_editor.draft.rgb[theme_editor.selected]=value;theme_editor_preview_release();theme_editor_rows();return 1;
}
static Object *theme_editor_build(int index)
{
    Object *root;if(theme_get(index)->workbench)index=theme_find("classic");theme_to_file(index,&theme_editor.draft);theme_editor.draft.system=0;ar_strlcpy(theme_editor.draft.id,"my_theme",sizeof(theme_editor.draft.id));ar_strlcpy(theme_editor.draft.name,"My theme",sizeof(theme_editor.draft.name));theme_editor.selected=0;theme_editor.preview_ready=0;memset(&theme_editor.preview_hook,0,sizeof(struct Hook));theme_editor.preview_hook.h_Entry=(HOOKFUNC)HookEntry;theme_editor.preview_hook.h_SubEntry=(HOOKFUNC)theme_editor_preview_hook;NewList(&theme_editor.nodes);
    root=VLayoutObject,LAYOUT_SpaceOuter,TRUE,LAYOUT_VertSpacing,5,
        LAYOUT_AddChild,theme_editor.name=mk_string(900,theme_editor.draft.name,63,0),CHILD_Label,panel_label("Theme name"),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,theme_editor.id=mk_string(901,theme_editor.draft.id,31,0),CHILD_Label,panel_label("New id"),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,theme_editor.list=ListBrowserObject,GA_ID,902,GA_RelVerify,TRUE,LISTBROWSER_Labels,(ULONG)&theme_editor.nodes,End,CHILD_MinHeight,110,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_AddChild,theme_editor.color=mk_string(903,"000000",7,0),CHILD_Label,panel_label("RGB hex"),LAYOUT_AddChild,panel_button(904,"Set colour"),End,CHILD_WeightedHeight,0,
        LAYOUT_AddChild,theme_editor.preview=SpaceObject,SPACE_MinWidth,200,SPACE_MinHeight,28,GA_ReadOnly,TRUE,SPACE_Transparent,TRUE,SPACE_RenderHook,(ULONG)&theme_editor.preview_hook,End,CHILD_WeightedHeight,0,
        LAYOUT_AddChild,theme_editor.notice=panel_text("Select a colour role, change its RGB value, then Set colour.\nSave as new installs it; Use/Save in Preferences applies it."),CHILD_WeightedHeight,0,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_AddChild,panel_button(905,"Save as new"),LAYOUT_AddChild,panel_button(906,"Cancel"),End,CHILD_WeightedHeight,0,
    End;return panel_window(root,"Theme editor",520);
}
static void prefs_theme_edit(PrefsPanel *panel)
{
    int done=0;ULONG result,row;UWORD code;theme_editor.obj=theme_editor_build(panel->theme);theme_editor.win=theme_editor.obj?RA_OpenWindow(theme_editor.obj):NULL;
    if(!theme_editor.win){if(theme_editor.obj)DisposeObject(theme_editor.obj);return;}G.panel_depth++;theme_editor_rows();theme_editor_select(0);
    while(!done&&!G.quit){while((result=RA_HandleInput(theme_editor.obj,&code))!=WMHI_LASTMSG){int id=result&WMHI_GADGETMASK;
        if((result&WMHI_CLASSMASK)==WMHI_CLOSEWINDOW){done=1;continue;}if((result&WMHI_CLASSMASK)!=WMHI_GADGETUP)continue;
        if(id==902){GetAttr(LISTBROWSER_Selected,theme_editor.list,&row);theme_editor_select(row);}
        else if(id==903||id==904){if(!theme_editor_color())request("Theme colour","Enter six hexadecimal digits, for example 336699.");}
        else if(id==905){Buf text;ArThemeFile checked;char error[192];
            if(!theme_editor_color()){request("Theme colour","Enter six hexadecimal digits and try again.");continue;}
            ar_strlcpy(theme_editor.draft.id,str_of(theme_editor.id),sizeof(theme_editor.draft.id));ar_strlcpy(theme_editor.draft.name,str_of(theme_editor.name),sizeof(theme_editor.draft.name));buf_init(&text);
            if(ar_theme_write(&theme_editor.draft,&text)<0||ar_theme_parse(&checked,buf_str(&text),text.len,error,sizeof(error))<0)request("Theme","Use a unique lowercase id and a printable theme name.");
            else if(prefs_theme_install(panel,&checked))done=1;
            buf_free(&text);
        }else if(id==906)done=1;
    }if(!done&&!G.quit){theme_editor_preview_draw();panel_wait(theme_editor.obj);}}
    theme_editor_preview_release();SetAttrs(theme_editor.list,LISTBROWSER_Labels,~0UL,TAG_END);free_list(&theme_editor.nodes);theme_editor.win=NULL;DisposeObject(theme_editor.obj);theme_editor.obj=NULL;G.panel_depth--;
}
