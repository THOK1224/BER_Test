#ifndef __re_snprintf__
#define __re_snprintf__
int re_snprintf (char *str, size_t count, const char *fmt, ...);
int re_vsnprintf (char *str, size_t count, const char *fmt, va_list arg);
#endif