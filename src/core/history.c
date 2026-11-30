#include "history.h"
#include "json.h"
#include "mem.h"
#include <string.h>

int history_encode_at(const RcMsgList *messages,const char *name,ar_ms now,Buf *out)
{
    Buf data;int i,count=0;if(!messages || !name || strlen(name)>256)return -1;
    buf_init(&data);buf_puts(&data,"{\"name\":");json_put_string(&data,name);buf_printf(&data,",\"saved_at\":%lld,\"messages\":[",now);
    for(i=messages->count>AR_HISTORY_MESSAGES?messages->count-AR_HISTORY_MESSAGES:0;i<messages->count;i++){
        const RcMsg *m=&messages->items[i];Buf row;
        if(!m->id || !m->username || !m->text || strlen(m->text)>AR_HISTORY_TEXT)continue;
        buf_init(&row);if(count)buf_putc(&row,',');buf_putc(&row,'[');json_put_string(&row,m->id);buf_putc(&row,',');json_put_string(&row,m->username);buf_putc(&row,',');json_put_string(&row,m->text);buf_printf(&row,",%lld]",m->ts_ms);
        if(!row.oom && data.len+row.len+2<AR_HISTORY_BYTES){buf_append(&data,row.data,row.len);count++;}
        if(row.oom){buf_free(&row);buf_free(&data);return -1;}buf_free(&row);
    }
    buf_puts(&data,"]}");if(data.oom || data.len>AR_HISTORY_BYTES){buf_free(&data);return -1;}
    {int rc=buf_append(out,data.data,data.len);buf_free(&data);return rc;}
}
int history_decode(const char *data,size_t length,const char *rid,RcMsgList *out)
{
    JDoc doc;RcMsgList result;int array,n,i,ok=0;
    if(!data || !rid || !*rid || strlen(rid)>63 || length>AR_HISTORY_BYTES || memchr(data,0,length) || json_parse(&doc,data,length))return -1;
    rc_msglist_init(&result);array=json_type(&doc,0)==JT_ARRAY?0:json_get(&doc,0,"messages");n=json_size(&doc,array);
    if(json_type(&doc,array)!=JT_ARRAY || n<0 || n>AR_HISTORY_MESSAGES)goto done;
    if(n){result.items=ar_calloc(n,sizeof(RcMsg));if(!result.items)goto done;result.cap=n;}
    for(i=0;i<n;i++){
        int a=json_at(&doc,array,i);RcMsg *m=&result.items[result.count];
        if(json_type(&doc,a)!=JT_ARRAY || json_size(&doc,a)!=4)goto done;
        m->id=json_strdup(&doc,json_at(&doc,a,0));m->username=json_strdup(&doc,json_at(&doc,a,1));m->text=json_strdup(&doc,json_at(&doc,a,2));m->rid=ar_strdup(rid);
        m->ts_ms=json_ll(&doc,json_at(&doc,a,3),-1);m->updated_ms=m->ts_ms;
        result.count++; /* include partially allocated strings in error cleanup */
        if(!m->id || !*m->id || strlen(m->id)>95 || !m->username || strlen(m->username)>95 || !m->text || strlen(m->text)>AR_HISTORY_TEXT || !m->rid || m->ts_ms<0)goto done;
    }
    rc_msglist_free(out);*out=result;rc_msglist_init(&result);ok=1;
done:rc_msglist_free(&result);json_free(&doc);return ok?0:-1;
}

int history_encode(const RcMsgList *messages,const char *name,Buf *out){return history_encode_at(messages,name,0,out);}
ar_ms history_saved_at(const char *data,size_t length)
{
    JDoc doc;ar_ms saved=0;if(!data || length>AR_HISTORY_BYTES || json_parse(&doc,data,length))return 0;
    saved=json_ll(&doc,json_get(&doc,0,"saved_at"),0);json_free(&doc);return saved>0?saved:0;
}
int history_expired(const char *data,size_t length,ar_ms now,int days)
{
    ar_ms saved;if(days<=0 || now<=0)return 0;saved=history_saved_at(data,length);
    return !saved || (now>=saved && now-saved>=(ar_ms)days*86400000LL);
}
