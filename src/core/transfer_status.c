#include "transfer_status.h"
#include "rc_api.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
void transfer_failure_text(int rc,int http,int local,const char *detail,int upload,char *out,int size)
{
    const char *s;char lower[256];int i;
    for(i=0;detail && detail[i] && i<255;i++)lower[i]=(char)tolower((unsigned char)detail[i]);
    lower[i]=0;
    if(local==AR_TRANSFER_ACCOUNT)s="Account changed. Reopen the attachment from the intended account.";
    else if(local==AR_TRANSFER_CANCELLED)s=upload?"Upload cancelled.":"Cancelled. Original destination preserved; check temporary files if cleanup was blocked.";
    else if(local==AR_TRANSFER_DISK_FULL)s="Disk full. Free space at the destination, then retry the download.";
    else if(local==AR_TRANSFER_PERMISSION)s="Destination denied or write-protected. Check permissions and disk protection.";
    else if(local==AR_TRANSFER_SAVE)s="Could not save safely. Check the destination and any retained backup.";
    else if(http==403)s="Server denied access. Check room/file permissions for this account.";
    else if(rc==RC_ERR_AUTH || http==401)s="Login expired or unavailable. Reconnect this account before retrying.";
    else if(http==404)s="Attachment or endpoint not found. Reopen the message and check the file still exists.";
    else if(http==429 || http==503)s="Server/proxy busy. Wait for the cooldown before retrying.";
    else if(http==408 || http==504 || strstr(lower,"timeout") || strstr(lower,"timed out"))s="Network timeout. Check the connection and proxy before retrying.";
    else if(rc==RC_ERR_NET)s="Connection interrupted. Check the connection before retrying.";
    else if(rc==RC_ERR_NOMEM)s="Not enough memory. Reduce media/cache use before retrying.";
    else s="Transfer failed. Inspect the retained destination and Diagnostics before retrying.";
    snprintf(out,size,"%s%s",s,upload?" Upload delivery may be unconfirmed; check the room before uploading again.":"");
}
