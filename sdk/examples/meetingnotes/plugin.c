#include "amirocket_plugin.h"
static void meetingnotes(const ArPluginHost *host)
{char text[256],time[32];const char *p;int n=0;host->local_time(host->context,time,sizeof(time));
 p="Meeting notes - ";while(*p)text[n++]=*p++;p=time;while(*p&&n<100)text[n++]=*p++;
 p="\n\nAttendees:\n\nTopics:\n\nDecisions:\n\nActions:\n- [ ] ";while(*p)text[n++]=*p++;text[n]=0;host->insert_text(host->context,text);}
static const ArPlugin plugin={AR_PLUGIN_ABI,sizeof(ArPlugin),"meetingnotes","Meeting notes","Insert meeting notes",0,0,meetingnotes,0};
const ArPlugin *ar_plugin_entry(void){return &plugin;}
