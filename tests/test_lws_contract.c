/*
 * libwebsockets API contract tests for ttyd.
 *
 * test_api and test_session link libwebsocket_sub.c stubs instead of real
 * libwebsockets, so signature or ABI drift is invisible to those tests. This
 * binary links the real library and verifies every API ttyd uses.
 */

#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <cmocka.h>

#include <libwebsockets.h>
#include "lws_contract.h"

/* ==================================================================
 * Compile-time signature checks (via function pointer assignment)
 * ================================================================== */

static void bind_all_lws_apis(void) {
  /* Stubs mirrored in libwebsocket_sub.c */
  TTYD_LWS_BIND(lws_hdr_copy, ttyd_lws_hdr_copy_fn);
  TTYD_LWS_BIND(lws_hdr_total_length, ttyd_lws_hdr_total_length_fn);
  TTYD_LWS_BIND(lws_hdr_custom_length, ttyd_lws_hdr_custom_length_fn);
  TTYD_LWS_BIND(lws_add_http_header_status, ttyd_lws_add_http_header_status_fn);
  TTYD_LWS_BIND(lws_add_http_header_by_token, ttyd_lws_add_http_header_by_token_fn);
  TTYD_LWS_BIND(lws_add_http_header_content_length, ttyd_lws_add_http_header_content_length_fn);
  TTYD_LWS_BIND(lws_finalize_http_header, ttyd_lws_finalize_http_header_fn);
  TTYD_LWS_BIND(lws_write, ttyd_lws_write_fn);
  TTYD_LWS_BIND(lws_http_transaction_completed, ttyd_lws_http_transaction_completed_fn);
  TTYD_LWS_BIND(lws_callback_on_writable, ttyd_lws_callback_on_writable_fn);
  TTYD_LWS_BIND(_lws_log, ttyd__lws_log_fn);

  /* Additional APIs used by src/ */
  TTYD_LWS_BIND(lws_hdr_copy_fragment, ttyd_lws_hdr_copy_fragment_fn);
  TTYD_LWS_BIND(lws_hdr_custom_copy, ttyd_lws_hdr_custom_copy_fn);
  TTYD_LWS_BIND(lws_parse_uri, ttyd_lws_parse_uri_fn);
  TTYD_LWS_BIND(lws_get_peer_simple, ttyd_lws_get_peer_simple_fn);
  TTYD_LWS_BIND(lws_get_network_wsi, ttyd_lws_get_network_wsi_fn);
  TTYD_LWS_BIND(lws_close_reason, ttyd_lws_close_reason_fn);
  TTYD_LWS_BIND(lws_remaining_packet_payload, ttyd_lws_remaining_packet_payload_fn);
  TTYD_LWS_BIND(lws_is_final_fragment, ttyd_lws_is_final_fragment_fn);
  TTYD_LWS_BIND(lws_cancel_service, ttyd_lws_cancel_service_fn);
  TTYD_LWS_BIND(lws_create_context, ttyd_lws_create_context_fn);
  TTYD_LWS_BIND(lws_context_destroy, ttyd_lws_context_destroy_fn);
  TTYD_LWS_BIND(lws_create_vhost, ttyd_lws_create_vhost_fn);
  TTYD_LWS_BIND(lws_get_vhost_listen_port, ttyd_lws_get_vhost_listen_port_fn);
  TTYD_LWS_BIND(lws_service, ttyd_lws_service_fn);
  TTYD_LWS_BIND(lws_b64_encode_string, ttyd_lws_b64_encode_string_fn);
  TTYD_LWS_BIND(lws_set_log_level, ttyd_lws_set_log_level_fn);
  TTYD_LWS_BIND(lws_return_http_status, ttyd_lws_return_http_status_fn);
  TTYD_LWS_BIND(lws_get_mimetype, ttyd_lws_get_mimetype_fn);
  TTYD_LWS_BIND(lws_serve_http_file, ttyd_lws_serve_http_file_fn);
  TTYD_LWS_BIND(lws_get_peer_write_allowance, ttyd_lws_get_peer_write_allowance_fn);
  TTYD_LWS_BIND(lws_send_pipe_choked, ttyd_lws_send_pipe_choked_fn);
  TTYD_LWS_BIND(lws_extension_callback_pm_deflate, ttyd_lws_extension_callback_pm_deflate_fn);
}

/* lws_write_http is a macro; verify the underlying lws_write binding above. */

/* ==================================================================
 * Tests
 * ================================================================== */

static void test_lws_api_signatures_link(void **state) {
  (void)state;
  bind_all_lws_apis();
}

static void test_lws_build_requirements(void **state) {
  (void)state;

#ifndef LWS_WITH_LIBUV
  fail_msg("libwebsockets must be built with LWS_WITH_LIBUV (ttyd uses libuv event loop)");
#endif
}

static void test_lws_close_status_values(void **state) {
  (void)state;

  assert_int_equal(LWS_CLOSE_STATUS_NOSTATUS, 0);
  assert_int_equal(LWS_CLOSE_STATUS_NORMAL, 1000);
  assert_int_equal(LWS_CLOSE_STATUS_POLICY_VIOLATION, 1008);
  assert_int_equal(LWS_CLOSE_STATUS_UNEXPECTED_CONDITION, 1011);
}

static void test_lws_write_protocol_values(void **state) {
  (void)state;

  assert_int_equal(LWS_WRITE_BINARY, 1);
  assert_int_equal(LWS_WRITE_HTTP, 3);
  assert_int_equal(LWS_WRITE_HTTP_HEADERS, 8);
}

static void test_lws_pre_padding(void **state) {
  (void)state;

  /* ttyd allocates LWS_PRE bytes before every outbound payload buffer */
  assert_true(LWS_PRE >= 16);
}

static void test_lws_server_options(void **state) {
  (void)state;

  assert_true(!!(LWS_SERVER_OPTION_LIBUV & LWS_SERVER_OPTION_LIBUV));
  assert_true(!!(LWS_SERVER_OPTION_VALIDATE_UTF8 & LWS_SERVER_OPTION_VALIDATE_UTF8));
  assert_true(!!(LWS_SERVER_OPTION_DISABLE_IPV6 & LWS_SERVER_OPTION_DISABLE_IPV6));
  assert_true(!!(LWS_SERVER_OPTION_EXPLICIT_VHOSTS & LWS_SERVER_OPTION_EXPLICIT_VHOSTS));
}

static void test_lws_token_indexes_used_by_ttyd(void **state) {
  (void)state;

  /* Compile-time: every token referenced in src/ must exist in this build. */
  enum lws_token_indexes tokens[] = {
      WSI_TOKEN_GET_URI,
      WSI_TOKEN_POST_URI,
      WSI_TOKEN_HOST,
      WSI_TOKEN_ORIGIN,
      WSI_TOKEN_HTTP_AUTHORIZATION,
      WSI_TOKEN_HTTP_URI_ARGS,
      WSI_TOKEN_HTTP_ACCEPT_ENCODING,
      WSI_TOKEN_HTTP_CONTENT_TYPE,
      WSI_TOKEN_HTTP_CONTENT_ENCODING,
      WSI_TOKEN_HTTP_LOCATION,
      WSI_TOKEN_HTTP_WWW_AUTHENTICATE,
      WSI_TOKEN_HTTP_PROXY_AUTHENTICATE,
#if defined(LWS_WITH_HTTP_UNCOMMON_HEADERS) || defined(LWS_HTTP_HEADERS_ALL)
      WSI_TOKEN_PATCH_URI,
      WSI_TOKEN_PUT_URI,
      WSI_TOKEN_DELETE_URI,
#endif
#if defined(LWS_ROLE_H2) || defined(LWS_HTTP_HEADERS_ALL)
      WSI_TOKEN_HTTP_COLON_METHOD,
      WSI_TOKEN_HTTP_COLON_PATH,
#endif
  };

  (void)tokens;
}

static void test_lws_callback_reasons_used_by_ttyd(void **state) {
  (void)state;

  enum lws_callback_reasons reasons[] = {
      LWS_CALLBACK_HTTP,
      LWS_CALLBACK_HTTP_WRITEABLE,
      LWS_CALLBACK_HTTP_BODY,
      LWS_CALLBACK_HTTP_BODY_COMPLETION,
      LWS_CALLBACK_HTTP_FILE_COMPLETION,
      LWS_CALLBACK_FILTER_PROTOCOL_CONNECTION,
      LWS_CALLBACK_ESTABLISHED,
      LWS_CALLBACK_SERVER_WRITEABLE,
      LWS_CALLBACK_RECEIVE,
      LWS_CALLBACK_CLOSED,
      LWS_CALLBACK_OPENSSL_PERFORM_CLIENT_CERT_VERIFICATION,
  };

  (void)reasons;
}

static void test_lws_context_creation_info_fields(void **state) {
  (void)state;

  struct lws_context_creation_info info;
  memset(&info, 0, sizeof(info));

  /* Fields assigned in src/server.c must remain accessible. */
  info.port = CONTEXT_PORT_NO_LISTEN;
  info.iface = NULL;
  info.protocols = NULL;
  info.gid = -1;
  info.uid = -1;
  info.max_http_header_pool = 16;
  info.options = LWS_SERVER_OPTION_LIBUV;
  info.max_http_header_data = 65535;
#ifndef LWS_WITHOUT_EXTENSIONS
  info.extensions = NULL;
#endif

  assert_int_equal(info.port, CONTEXT_PORT_NO_LISTEN);
}

static void test_lws_parse_uri_smoke(void **state) {
  (void)state;

  char uri[] = "http://example.com:8080/path";
  const char *prot = NULL;
  const char *address = NULL;
  const char *path = NULL;
  int port = 0;

  assert_int_equal(lws_parse_uri(uri, &prot, &address, &port, &path), 0);
  assert_string_equal(prot, "http");
  assert_string_equal(address, "example.com");
  assert_int_equal(port, 8080);
  assert_string_equal(path, "path");
}

static void test_lws_b64_encode_string_smoke(void **state) {
  (void)state;

  char out[32];
  int n = lws_b64_encode_string("test", 4, out, (int)sizeof(out));

  assert_true(n > 0);
  assert_string_equal(out, "dGVzdA==");
}

static void test_lws_context_create_destroy_smoke(void **state) {
  (void)state;

  struct lws_context_creation_info info;
  memset(&info, 0, sizeof(info));
  info.port = CONTEXT_PORT_NO_LISTEN;
  info.options = LWS_SERVER_OPTION_LIBUV;

  struct lws_context *ctx = lws_create_context(&info);
  assert_non_null(ctx);
  lws_context_destroy(ctx);
}

static void test_lws_get_mimetype_smoke(void **state) {
  (void)state;

  const char *mime = lws_get_mimetype("index.html", NULL);
  assert_non_null(mime);
  assert_string_equal(mime, "text/html");
}

int main(void) {
  const struct CMUnitTest tests[] = {
      cmocka_unit_test(test_lws_api_signatures_link),
      cmocka_unit_test(test_lws_build_requirements),
      cmocka_unit_test(test_lws_close_status_values),
      cmocka_unit_test(test_lws_write_protocol_values),
      cmocka_unit_test(test_lws_pre_padding),
      cmocka_unit_test(test_lws_server_options),
      cmocka_unit_test(test_lws_token_indexes_used_by_ttyd),
      cmocka_unit_test(test_lws_callback_reasons_used_by_ttyd),
      cmocka_unit_test(test_lws_context_creation_info_fields),
      cmocka_unit_test(test_lws_parse_uri_smoke),
      cmocka_unit_test(test_lws_b64_encode_string_smoke),
      cmocka_unit_test(test_lws_context_create_destroy_smoke),
      cmocka_unit_test(test_lws_get_mimetype_smoke),
  };

  return cmocka_run_group_tests_name("libwebsockets contract", tests, NULL, NULL);
}
