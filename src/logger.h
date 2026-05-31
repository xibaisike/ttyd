#ifndef TTYD_LOGGER_H
#define TTYD_LOGGER_H

#include <stdbool.h>
#include <stdio.h>

#if defined(__clang__) || (defined(__GNUC__) && !defined(_MSC_VER))
#define TTYD_PRINTF_FORMAT(fmt_index, args_index) \
  __attribute__((format(printf, fmt_index, args_index)))
#else
#define TTYD_PRINTF_FORMAT(fmt_index, args_index)
#endif

#if defined(_MSC_VER) && !defined(__clang__)
#define TTYD_LOG(level, tag, fmt, ...) \
  logger_log(level, tag, fmt, __VA_ARGS__)
#else
#define TTYD_LOG(level, tag, fmt, ...) \
  logger_log(level, tag, fmt, ##__VA_ARGS__)
#endif

#ifdef _WIN32
/* winnt.h defines LOG_* as event-log constants; undef before our enum. */
#ifdef LOG_DEBUG
#undef LOG_DEBUG
#endif
#ifdef LOG_ERROR
#undef LOG_ERROR
#endif
#ifdef LOG_WARNING
#undef LOG_WARNING
#endif
#ifdef LOG_INFORMATION
#undef LOG_INFORMATION
#endif
#ifdef LOG_AUDIT_SUCCESS
#undef LOG_AUDIT_SUCCESS
#endif
#ifdef LOG_AUDIT_FAILURE
#undef LOG_AUDIT_FAILURE
#endif
#endif

typedef enum {
  LOG_DEBUG = 0,
  LOG_INFO,
  LOG_NOTICE,
  LOG_WARN,
  LOG_ERROR,
} log_level_t;

typedef enum {
  LOG_OUTPUT_STDOUT = 0,
  LOG_OUTPUT_FILE,
} log_output_t;

void logger_init(void);
void logger_destroy(void);

void logger_set_level(log_level_t level);
log_level_t logger_get_level(void);

void logger_set_output(log_output_t output, const char *path);
log_output_t logger_get_output(void);

bool logger_is_enabled(log_level_t level);

void logger_log(log_level_t level, const char *tag, const char *fmt, ...)
    TTYD_PRINTF_FORMAT(3, 4);

#define log_debug(tag, fmt, ...) TTYD_LOG(LOG_DEBUG, tag, fmt, __VA_ARGS__)
#define log_info(tag, fmt, ...) TTYD_LOG(LOG_INFO, tag, fmt, __VA_ARGS__)
#define log_notice(tag, fmt, ...) TTYD_LOG(LOG_NOTICE, tag, fmt, __VA_ARGS__)
#define log_warn(tag, fmt, ...) TTYD_LOG(LOG_WARN, tag, fmt, __VA_ARGS__)
#define log_error(tag, fmt, ...) TTYD_LOG(LOG_ERROR, tag, fmt, __VA_ARGS__)

#endif  // TTYD_LOGGER_H