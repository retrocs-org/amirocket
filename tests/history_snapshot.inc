#include "../src/core/history.h"
static void test_history_snapshots(void)
{
    RcMsg items[20]={{0}};RcMsgList source={0},restored;RcAttachment file={0};Buf data;char large[1602];int i;
    source.items=items;source.count=20;source.cap=20;
    for(i=0;i<20;i++){items[i].id="message-id";items[i].username="alice";items[i].text="\t  echo \"hej\"\nsecond line\n";items[i].ts_ms=100+i;items[i].files=&file;items[i].file_count=1;}
    buf_init(&data);rc_msglist_init(&restored);
    CHECK(!history_encode(&source,"private room",&data) && data.len<AR_HISTORY_BYTES);
    CHECK(!history_decode(data.data,data.len,"room-id",&restored) && restored.count==12);
    CHECK(restored.items[0].ts_ms==108 && !strcmp(restored.items[0].text,items[0].text));
    CHECK(!restored.items[0].files && !restored.items[0].file_count && !strcmp(restored.items[0].rid,"room-id"));
    {RcMsg *old=restored.items;
      CHECK(history_decode("not json",8,"room-id",&restored)<0 && restored.items==old);
      CHECK(history_decode(data.data,AR_HISTORY_BYTES+1,"room-id",&restored)<0 && restored.items==old);
      CHECK(history_decode("{\"messages\":[[\"id\",\"alice\",null,0]]}",strlen("{\"messages\":[[\"id\",\"alice\",null,0]]}"),"room-id",&restored)<0 && restored.items==old);
    }
    rc_msglist_free(&restored);
    {const char *legacy="[[\"id\",\"alice\",\"text\",42]]";CHECK(!history_decode(legacy,strlen(legacy),"room-id",&restored) && restored.count==1);}
    rc_msglist_free(&restored);buf_clear(&data);
    memset(large,'x',sizeof(large)-1);large[sizeof(large)-1]=0;source.count=1;items[0].text=large;
    CHECK(!history_encode(&source,"room",&data) && !history_decode(data.data,data.len,"room-id",&restored) && !restored.count);
    buf_clear(&data);source.count=1;items[0].text="recent";
    CHECK(!history_encode_at(&source,"room",10000000000LL,&data));
    CHECK(history_saved_at(data.data,data.len)==10000000000LL);
    CHECK(!history_expired(data.data,data.len,10000000000LL+29*86400000LL,30));
    CHECK(history_expired(data.data,data.len,10000000000LL+30*86400000LL,30));
    CHECK(!history_expired(data.data,data.len,10000000000LL+90*86400000LL,0));
    CHECK(!history_expired(data.data,data.len,1,30));
    CHECK(history_expired("[]",2,10000000000LL,30));
    buf_free(&data);rc_msglist_free(&restored);
}
