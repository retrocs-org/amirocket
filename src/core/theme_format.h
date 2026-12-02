/* Portable, non-executable AmiRocket theme format and SDK. */
#ifndef AR_THEME_FORMAT_H
#define AR_THEME_FORMAT_H
#include "buf.h"
#define AR_THEME_COLORS 16
#define AR_THEME_FILE_MAX 4096
#define AR_THEME_CATALOG_MAX 48
typedef struct {char id[32],name[64];int system;unsigned long rgb[AR_THEME_COLORS];} ArThemeFile;
extern const char *ar_theme_color_keys[AR_THEME_COLORS];
int ar_theme_id_valid(const char *id);
int ar_theme_parse(ArThemeFile *out,const char *data,size_t length,char *error,size_t error_size);
int ar_theme_write(const ArThemeFile *theme,Buf *out);
#endif
