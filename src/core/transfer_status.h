#ifndef AR_TRANSFER_STATUS_H
#define AR_TRANSFER_STATUS_H
/* Local failure categories; no server reply or credentials are returned. */
enum { AR_TRANSFER_NONE, AR_TRANSFER_DISK_FULL, AR_TRANSFER_PERMISSION,
       AR_TRANSFER_SAVE, AR_TRANSFER_CANCELLED, AR_TRANSFER_ACCOUNT };
void transfer_failure_text(int rc,int http_status,int local_error,const char *detail,int upload,char *out,int size);
#endif
