/* Native button focus decoration; text and icons retain the selected theme. */
static int accessible_large_icons(void){return !strcmp(prefs_extra(&G.prefs,"workspace.access_large_icons","0"),"1");}
static int accessible_strong_focus(void){return !strcmp(prefs_extra(&G.prefs,"workspace.access_focus","0"),"1");}
static int accessible_button_size(void){return accessible_large_icons()?40:28;}
static struct Image *accessible_icon(struct Image *source)
{
    static struct {struct Image *source,image;UWORD bits[64];} icons[20];int i,x,y;
    if(!accessible_large_icons() || !source || source->Width!=16 || source->Height!=16 || source->Depth!=1)return source;
    for(i=0;i<20;i++)if(icons[i].source==source)return &icons[i].image;
    for(i=0;i<20 && icons[i].source;i++);
    if(i==20)return source;
    icons[i].source=source;icons[i].image=*source;icons[i].image.Width=icons[i].image.Height=32;icons[i].image.ImageData=icons[i].bits;
    for(y=0;y<32;y++)for(x=0;x<32;x++)if(source->ImageData[y/2]&(0x8000U>>(x/2)))icons[i].bits[y*2+x/16]|=0x8000U>>(x%16);
    return &icons[i].image;
}
static ULONG accessible_button_dispatch(struct IClass *cl,Object *object,Msg msg)
{
    ULONG result;int *active;
    if(msg->MethodID==OM_NEW){result=DoSuperMethodA(cl,object,msg);if(result)*(int *)INST_DATA(cl,(Object *)result)=0;return result;}
    active=(int *)INST_DATA(cl,object);
    if(msg->MethodID==GM_GOACTIVE)*active=1;
    if(msg->MethodID==GM_GOINACTIVE)*active=0;
    result=DoSuperMethodA(cl,object,msg);
    if(msg->MethodID==GM_RENDER && *active && accessible_strong_focus()){
        struct RastPort *rp=((struct gpRender *)msg)->gpr_RPort;struct Gadget *g=(struct Gadget *)object;int k;
        if(rp && g->Width>6 && g->Height>6){ULONG pen=GetAPen(rp);UBYTE mode=rp->DrawMode;SetDrMd(rp,JAM1);SetAPen(rp,G.pens.highlight);
            for(k=1;k<=2;k++){Move(rp,g->LeftEdge+k,g->TopEdge+k);Draw(rp,g->LeftEdge+g->Width-1-k,g->TopEdge+k);Draw(rp,g->LeftEdge+g->Width-1-k,g->TopEdge+g->Height-1-k);Draw(rp,g->LeftEdge+k,g->TopEdge+g->Height-1-k);Draw(rp,g->LeftEdge+k,g->TopEdge+k);}
            SetAPen(rp,pen);SetDrMd(rp,mode);}
    }
    if((msg->MethodID==GM_GOACTIVE || msg->MethodID==GM_GOINACTIVE) && accessible_strong_focus()){
        struct GadgetInfo *gi=((struct gpInput *)msg)->gpi_GInfo;struct RastPort *rp=gi?ObtainGIRPort(gi):NULL;
        if(rp){DoMethod(object,GM_RENDER,gi,rp,GREDRAW_REDRAW);ReleaseGIRPort(rp);}
    }
    return result;
}
