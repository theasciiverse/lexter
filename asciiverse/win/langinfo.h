/* Asciiverse, Windows only: no <langinfo.h>. PDCurses is built with
   PDC_FORCE_UTF8, so the screen takes UTF-8 whatever the locale says, and
   nl_langinfo(CODESET) answers so. */
#ifndef AV_LANGINFO_H
#define AV_LANGINFO_H
#define CODESET 0
static inline const char *nl_langinfo(int item) { (void)item; return "UTF-8"; }
#endif
