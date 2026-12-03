/* Modal preview owns a private datatype object. Worker/cache eviction cannot
 * invalidate its bitmap while the shared event pump continues to run. */
static struct { Object *canvas,*picture,*info;struct Window *win;struct BitMap *bitmap;
    int dirty,width,height,bound_w,bound_h,zoom,pan_x,pan_y;char path[100];struct Hook hook;
} image_preview;
static ULONG image_preview_hook(struct Hook *hook,Object *object,APTR message)
{(void)hook;(void)object;(void)message;image_preview.dirty=1;return 0;}
static int image_preview_scale(int available_w,int available_h)
{
    Object *pic;struct BitMapHeader *header=NULL;struct BitMap *bitmap=NULL;int w,h,limit=G.prefs.low_memory?512:1600;
    pic=NewDTObject((APTR)image_preview.path,DTA_SourceType,DTST_FILE,DTA_GroupID,GID_PICTURE,
        PDTA_DestMode,PMODE_V43,PDTA_FreeSourceBitMap,TRUE,PDTA_Remap,TRUE,PDTA_Screen,(ULONG)G.scr,TAG_END);
    if(!pic)return 0;
    GetDTAttrs(pic,PDTA_BitMapHeader,(ULONG)&header,TAG_END);
    if(!header || !header->bmh_Width || !header->bmh_Height){DisposeDTObject(pic);return 0;}
    w=header->bmh_Width;h=header->bmh_Height;
    if(image_preview.zoom){w=w*image_preview.zoom/100;h=h*image_preview.zoom/100;}
    else {if(w>available_w){h=h*available_w/w;w=available_w;}if(h>available_h){w=w*available_h/h;h=available_h;}}
    if(w>limit){h=h*limit/w;w=limit;}if(h>limit){w=w*limit/h;h=limit;}
    /* Keep a single scaled bitmap within the normal decoded-preview budget. */
    while((long)w*h>(G.prefs.low_memory?250000:1000000)){w=w*3/4;h=h*3/4;}
    if(w<1)w=1;
    if(h<1)h=1;
    if(!DoMethod(pic,PDTM_SCALE,w,h,0) || !DoDTMethod(pic,NULL,NULL,DTM_PROCLAYOUT,NULL,TRUE)){DisposeDTObject(pic);return 0;}
    GetDTAttrs(pic,PDTA_DestBitMap,(ULONG)&bitmap,TAG_END);
    if(!bitmap || GetBitMapAttr(bitmap,BMA_WIDTH)<(ULONG)w || GetBitMapAttr(bitmap,BMA_HEIGHT)<(ULONG)h){DisposeDTObject(pic);return 0;}
    if(image_preview.picture)DisposeDTObject(image_preview.picture);
    image_preview.picture=pic;image_preview.bitmap=bitmap;image_preview.width=w;image_preview.height=h;
    image_preview.bound_w=available_w;image_preview.bound_h=available_h;
    return 1;
}
static void image_preview_draw(void)
{
    struct IBox box;struct RastPort *rp;int w,h,sx,sy,dx,dy;
    if(!image_preview.win || !area_box(image_preview.canvas,&box))return;
    if(box.Width<1 || box.Height<1)return;
    if(box.Width!=image_preview.bound_w || box.Height!=image_preview.bound_h){
        if(!image_preview_scale(box.Width,box.Height)){
            image_preview.bound_w=box.Width;image_preview.bound_h=box.Height;
            if(image_preview.info)SetGadgetAttrs((struct Gadget *)image_preview.info,image_preview.win,NULL,GA_Text,(ULONG)"Could not render this preview. Try Open original.",TAG_END);
        }
        image_preview.dirty=1;
    }
    if(!image_preview.dirty)return;
    image_preview.dirty=0;rp=image_preview.win->RPort;
    SetAfPt(rp,NULL,0);SetDrMd(rp,JAM2);SetAPen(rp,G.pens.bg);RectFill(rp,box.Left,box.Top,box.Left+box.Width-1,box.Top+box.Height-1);
    if(!image_preview.bitmap)return;
    w=image_preview.width;h=image_preview.height;sx=sy=0;dx=box.Left;dy=box.Top;
    if(w>box.Width){int max=w-box.Width;sx=max/2+image_preview.pan_x;if(sx<0)sx=0;if(sx>max)sx=max;image_preview.pan_x=sx-max/2;w=box.Width;}
    else {dx+=(box.Width-w)/2;image_preview.pan_x=0;}
    if(h>box.Height){int max=h-box.Height;sy=max/2+image_preview.pan_y;if(sy<0)sy=0;if(sy>max)sy=max;image_preview.pan_y=sy-max/2;h=box.Height;}
    else {dy+=(box.Height-h)/2;image_preview.pan_y=0;}
    BltBitMapRastPort(image_preview.bitmap,sx,sy,rp,dx,dy,w,h,0xC0);
}
static void image_preview_window(int message,int file)
{
    Object *root,*obj,*info;struct Window *win;ULONG result;UWORD code;int i,done=0,external=0,slot=G.active_server,generation=G.servers[slot].generation;BPTR f;LONG wrote;
    char room[64],id[96],caption[160];const RcAttachment *a;const char *url;
    if(message<0 || message>=G.msgs.count || file<0 || file>=G.msgs.items[message].file_count)return;
    a=&G.msgs.items[message].files[file];url=rc_attachment_preview_url(a);
    for(i=0;i<8;i++)if(G.images[i].url && url && !strcmp(G.images[i].url,url) && G.images[i].bytes.len)break;
    if(i==8){open_external_image(message,file);return;}
    if(!picture_dimensions_ok((unsigned char *)G.images[i].bytes.data,G.images[i].bytes.len,G.prefs.low_memory?1024:2048,G.prefs.low_memory?250000:1000000)){
        request("Image preview","This image exceeds the preview budget. Use Open for the original.");return;}
    memset(&image_preview,0,sizeof(image_preview));
    ar_strlcpy(room,G.cur_rid,sizeof(room));ar_strlcpy(id,G.msgs.items[message].id,sizeof(id));
    snprintf(image_preview.path,sizeof(image_preview.path),"T:AmiRocket-preview-%lx.image",(unsigned long)FindTask(NULL));
    f=Open(image_preview.path,MODE_NEWFILE);if(!f){request("Image preview","Could not create a temporary preview file.");return;}
    wrote=Write(f,G.images[i].bytes.data,G.images[i].bytes.len);Close(f);
    if(wrote!=(LONG)G.images[i].bytes.len){DeleteFile(image_preview.path);request("Image preview","Could not write the preview file.");return;}
    image_preview.hook.h_Entry=(HOOKFUNC)HookEntry;image_preview.hook.h_SubEntry=(HOOKFUNC)image_preview_hook;
    root=VLayoutObject,LAYOUT_AddChild,image_preview.canvas=SpaceObject,SPACE_MinWidth,100,SPACE_MinHeight,80,GA_ReadOnly,TRUE,SPACE_Transparent,TRUE,SPACE_RenderHook,(ULONG)&image_preview.hook,End,
        LAYOUT_AddChild,info=ButtonObject,GA_ReadOnly,TRUE,BUTTON_BevelStyle,BVS_NONE,GA_Text,(ULONG)"Fit to window - arrow keys pan when zoomed",End,CHILD_WeightedHeight,0,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_AddChild,panel_button(985,"_Fit"),LAYOUT_AddChild,panel_button(986,"Zoom -"),LAYOUT_AddChild,panel_button(987,"Zoom +"),LAYOUT_AddChild,panel_button(988,"100%"),End,CHILD_WeightedHeight,0,
        LAYOUT_AddChild,HLayoutObject,LAYOUT_AddChild,panel_button(989,"Open _original"),LAYOUT_AddChild,panel_button(990,"_Close"),End,CHILD_WeightedHeight,0,End;
    obj=panel_window(root,"Image preview",640);if(obj)SetAttrs(obj,WA_Height,G.scr->Height>500?480:G.scr->Height-30,TAG_END);
    win=obj?RA_OpenWindow(obj):NULL;
    if(win){image_preview.win=win;image_preview.info=info;image_preview.dirty=1;G.panel_depth++;
#ifdef AR_WEBSITE_SCREENSHOTS
        image_preview_draw();website_polish_capture(win,"image-viewer");done=1;
#endif
        while(!done && !G.quit){
            while((result=RA_HandleInput(obj,&code))!=WMHI_LASTMSG){int kind=result&WMHI_CLASSMASK,action=result&WMHI_GADGETMASK;
                if(kind==WMHI_CLOSEWINDOW){done=1;break;}
                if(kind==WMHI_RAWKEY){int key=result&WMHI_KEYMASK;if(key==0x45){done=1;break;}if(key==0x4c)image_preview.pan_y-=32;if(key==0x4d)image_preview.pan_y+=32;if(key==0x4e)image_preview.pan_x+=32;if(key==0x4f)image_preview.pan_x-=32;image_preview.dirty=1;}
                if(kind!=WMHI_GADGETUP)continue;
                if(action==990){done=1;break;}if(action==989){external=done=1;break;}
                if(action>=985 && action<=988){int zoom=image_preview.zoom?image_preview.zoom:100;
                    if(action==985)zoom=0;
                    if(action==986)zoom=zoom>25?zoom/2:25;
                    if(action==987)zoom=zoom<200?zoom*2:200;
                    if(action==988)zoom=100;
                    image_preview.zoom=zoom;image_preview.bound_w=0;image_preview.pan_x=image_preview.pan_y=0;image_preview.dirty=1;
                    if(zoom)snprintf(caption,sizeof(caption),"Preview %d%% (memory bounded) - arrow keys pan",zoom);else strcpy(caption,"Fit to window - arrow keys pan when zoomed");
                    SetGadgetAttrs((struct Gadget *)info,win,NULL,GA_Text,(ULONG)caption,TAG_END);
                }
            }
            image_preview_draw();if(!done)panel_wait(obj);
        }
        G.panel_depth--;
    }
    if(obj)DisposeObject(obj);
    if(image_preview.picture)DisposeDTObject(image_preview.picture);
    DeleteFile(image_preview.path);memset(&image_preview,0,sizeof(image_preview));
    if(external && slot==G.active_server && generation==G.servers[slot].generation && !strcmp(room,G.cur_rid))
        for(i=0;i<G.msgs.count;i++)if(!strcmp(id,G.msgs.items[i].id) && file<G.msgs.items[i].file_count){open_external_image(i,file);break;}
}
