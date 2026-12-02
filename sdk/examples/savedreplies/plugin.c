#include "amirocket_plugin.h"
static void copy(char *out,const char *text,int limit){int n=0;while(text[n]&&n<limit-1){out[n]=text[n];n++;}out[n]=0;}
static void action(const ArPluginHost *h)
{
    const char *names[]={"Acknowledged","Thanks","Busy","Follow up"};const char *texts[]={"Got it, thank you!","Thanks for your help!","I am busy right now; I will reply later.","I will check this and get back to you."};
    char list[300],name[64],text[256],key[8];int i,n=0,j;long pick;
    if(h->size<sizeof(*h)||!h->choose){h->status(h->context,"Saved Replies needs the updated AmiRocket host.");return;}
    for(i=0;i<4;i++){copy(key,"name1",8);key[4]='1'+i;if(h->config_get(h->context,key,name,sizeof(name))<0)copy(name,names[i],64);for(j=0;name[j]&&n<297;j++)list[n++]=name[j]=='\n'?' ':name[j];list[n++]='\n';}list[n]=0;
    pick=h->choose(h->context,"Saved replies",list);if(pick<0||pick>3)return;copy(key,"text1",8);key[4]='1'+pick;if(h->config_get(h->context,key,text,sizeof(text))<0)copy(text,texts[pick],256);
    if(h->insert_text(h->context,text)<0)h->status(h->context,"The reply did not fit in the draft.");
}
static const ArPlugin plugin={AR_PLUGIN_ABI,sizeof(ArPlugin),"savedreplies","Saved Replies","Choose saved reply",0,0,action,0};
const ArPlugin *ar_plugin_entry(void){return &plugin;}
