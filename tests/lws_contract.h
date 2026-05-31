/*
 * libwebsockets API contract definitions for ttyd.
 *
 * Unit tests (test_api, test_session) link tests/libwebsocket_sub.c instead of
 * real libwebsockets. tests/test_lws_contract.c links the real library and
 * uses these typedefs to verify that every symbol ttyd depends on still exists
 * with the expected signature.
 *
 * When adding a new stub to libwebsocket_sub.c, add the matching typedef and
 * contract binding in test_lws_contract.c.
 */

#ifndef TTYD_TESTS_LWS_CONTRACT_H
#define TTYD_TESTS_LWS_CONTRACT_H

#include <libwebsockets.h>
#include <stddef.h>

/* --- HTTP header helpers (stubbed in libwebsocket_sub.c) --- */

typedef int (*ttyd_lws_hdr_copy_fn)(struct lws *wsi, char *dest, int len, enum lws_token_indexes h);
typedef int (*ttyd_lws_hdr_total_length_fn)(struct lws *wsi, enum lws_token_indexes h);
typedef int (*ttyd_lws_hdr_custom_length_fn)(struct lws *wsi, const char *name, int nlen);
typedef int (*ttyd_lws_hdr_copy_fragment_fn)(struct lws *wsi, char *dest, int len,
                                             enum lws_token_indexes h, int frag_idx);
typedef int (*ttyd_lws_hdr_custom_copy_fn)(struct lws *wsi, char *dst, int len, const char *name,
                                           int nlen);

typedef int (*ttyd_lws_add_http_header_status_fn)(struct lws *wsi, unsigned int code,
                                                  unsigned char **p, unsigned char *end);
typedef int (*ttyd_lws_add_http_header_by_token_fn)(struct lws *wsi, enum lws_token_indexes token,
                                                    const unsigned char *value, int len,
                                                    unsigned char **p, unsigned char *end);
typedef int (*ttyd_lws_add_http_header_content_length_fn)(struct lws *wsi, lws_filepos_t len,
                                                          unsigned char **p, unsigned char *end);
typedef int (*ttyd_lws_finalize_http_header_fn)(struct lws *wsi, unsigned char **p,
                                                unsigned char *end);
typedef int (*ttyd_lws_http_transaction_completed_fn)(struct lws *wsi);

/* --- I/O and callbacks (partially stubbed in libwebsocket_sub.c) --- */

typedef int (*ttyd_lws_write_fn)(struct lws *wsi, unsigned char *buf, size_t len,
                                 enum lws_write_protocol wp);
typedef int (*ttyd_lws_callback_on_writable_fn)(struct lws *wsi);
typedef void (*ttyd__lws_log_fn)(int filter, const char *format, ...);

/* --- Additional libwebsockets APIs used by src/ --- */

typedef int (*ttyd_lws_parse_uri_fn)(char *p, const char **prot, const char **ads, int *port,
                                     const char **path);
typedef const char *(*ttyd_lws_get_peer_simple_fn)(struct lws *wsi, char *name, size_t namelen);
typedef struct lws *(*ttyd_lws_get_network_wsi_fn)(struct lws *wsi);
typedef void (*ttyd_lws_close_reason_fn)(struct lws *wsi, enum lws_close_status status,
                                         unsigned char *buf, size_t len);
typedef size_t (*ttyd_lws_remaining_packet_payload_fn)(struct lws *wsi);
typedef int (*ttyd_lws_is_final_fragment_fn)(struct lws *wsi);
typedef void (*ttyd_lws_cancel_service_fn)(struct lws_context *context);

typedef struct lws_context *(*ttyd_lws_create_context_fn)(
    const struct lws_context_creation_info *info);
typedef void (*ttyd_lws_context_destroy_fn)(struct lws_context *context);
typedef struct lws_vhost *(*ttyd_lws_create_vhost_fn)(struct lws_context *context,
                                                      const struct lws_context_creation_info *info);
typedef int (*ttyd_lws_get_vhost_listen_port_fn)(struct lws_vhost *vhost);
typedef int (*ttyd_lws_service_fn)(struct lws_context *context, int timeout_ms);

typedef int (*ttyd_lws_b64_encode_string_fn)(const char *in, int in_len, char *out, int out_size);
typedef void (*ttyd_lws_set_log_level_fn)(int level, lws_log_emit_t log_emit_function);

typedef int (*ttyd_lws_return_http_status_fn)(struct lws *wsi, unsigned int code,
                                              const char *html_body);
typedef const char *(*ttyd_lws_get_mimetype_fn)(const char *file, const struct lws_http_mount *m);
typedef int (*ttyd_lws_serve_http_file_fn)(struct lws *wsi, const char *file,
                                           const char *content_type, const char *other_headers,
                                           int other_headers_len);
typedef int (*ttyd_lws_get_peer_write_allowance_fn)(struct lws *wsi);
typedef int (*ttyd_lws_send_pipe_choked_fn)(struct lws *wsi);

typedef int (*ttyd_lws_extension_callback_pm_deflate_fn)(
    struct lws_context *context, const struct lws_extension *ext, struct lws *wsi,
    enum lws_extension_callback_reasons reason, void *user, void *in, size_t len);

#define TTYD_LWS_BIND(fn, type) \
  do {                          \
    type _ttyd_lws_check = (fn); \
    (void)_ttyd_lws_check;      \
  } while (0)

#endif /* TTYD_TESTS_LWS_CONTRACT_H */
