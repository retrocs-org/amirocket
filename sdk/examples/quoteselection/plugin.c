#include "amirocket_plugin.h"
static void action(const ArPluginHost *h)
{
    char text[4001],meta[160],quote[8192];int n=0,i,j;
    if(h->size<sizeof(*h)||!h->selection_info||h->selection_info(h->context,meta,sizeof(meta))<0){h->status(h->context,"Select a chat message to quote first.");return;}
    if(h->get_selection(h->context,text,sizeof(text))<0){h->status(h->context,"The selected message is too long to quote.");return;}
    quote[n++]='>';quote[n++]=' ';for(i=0;meta[i]&&n<180;i++)quote[n++]=meta[i];quote[n++]=':';quote[n++]='\n';quote[n++]='>';quote[n++]=' ';
    for(j=0;text[j]&&n<8187;j++){quote[n++]=text[j];if(text[j]=='\n'){quote[n++]='>';quote[n++]=' ';}}if(text[j]){h->status(h->context,"The quote is too long for the draft.");return;}quote[n++]='\n';quote[n]=0;
    if(h->insert_text(h->context,quote)<0)h->status(h->context,"The quote did not fit in the draft.");
}
static const ArPlugin plugin={AR_PLUGIN_ABI,sizeof(ArPlugin),"quoteselection","Quote Selection","Quote selected message",0,0,action,0};
const ArPlugin *ar_plugin_entry(void){return &plugin;}
