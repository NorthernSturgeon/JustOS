#ifndef __LOG_H__
#define __LOG_H__

#include "jklib/console.h"

#define LOGLEVEL_DEBUG 5
#define LOGLEVEL_INFO  4
#define LOGLEVEL_WARN  3
#define LOGLEVEL_ERROR 2
#define LOGLEVEL_FATAL 1

#ifndef LOGLEVEL
#define LOGLEVEL LOGLEVEL_WARN
#endif

#define log_debug(...)
#define log_info(...)
#define log_warn(...)
#define log_error(...)
#define log_fatal(...)

#if LOGLEVEL >= LOGLEVEL_FATAL
#undef  log_fatal
#define log_fatal(...) do{ printf(__VA_ARGS__); for(;;);} while(0)
#endif

#if LOGLEVEL >= LOGLEVEL_ERROR
#undef  log_error
#define log_error(...) do{ printf(__VA_ARGS__); for(;;);} while(0)
#endif

#if LOGLEVEL >= LOGLEVEL_WARN
#undef  log_warn
#define log_warn(...)  printf(__VA_ARGS__)
#endif

#if LOGLEVEL >= LOGLEVEL_INFO
#undef  log_info
#define log_info(...)  printf(__VA_ARGS__)
#endif

#if LOGLEVEL >= LOGLEVEL_DEBUG
#undef  log_debug
#define log_debug(...) printf(__VA_ARGS__)
#endif

#endif