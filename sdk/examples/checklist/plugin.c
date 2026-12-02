#include "amirocket_plugin.h"
static void checklist(const ArPluginHost *host)
{char text[256];if(host->config_get(host->context,"text",text,sizeof(text))<0)host->insert_text(host->context,"- [ ] First task\n- [ ] Second task\n");else host->insert_text(host->context,text);}
static const ArPlugin plugin={AR_PLUGIN_ABI,sizeof(ArPlugin),"checklist","Checklist","Insert checklist",0,0,checklist,0};
const ArPlugin *ar_plugin_entry(void){return &plugin;}
