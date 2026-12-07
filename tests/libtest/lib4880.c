/***************************************************************************
 *                                  _   _ ____  _
 *  Project                     ___| | | |  _ \| |
 *                             / __| | | | |_) | |
 *                            | (__| |_| |  _ <| |___
 *                             \___|\___/|_| \_\_____|
 *
 * Copyright (C) Daniel Stenberg, <daniel@haxx.se>, et al.
 *
 * This software is licensed as described in the file COPYING, which
 * you should have received as part of this distribution. The terms
 * are also available at https://curl.se/docs/copyright.html.
 *
 * You may opt to use, copy, modify, merge, publish, distribute and/or sell
 * copies of the Software, and permit persons to whom the Software is
 * furnished to do so, under the terms of the COPYING file.
 *
 * This software is distributed on an "AS IS" basis, WITHOUT WARRANTY OF ANY
 * KIND, either express or implied.
 *
 * SPDX-License-Identifier: curl
 *
 ***************************************************************************/
#include "first.h"

struct t4880_ctx {
  int calls;
  int reject_first;
  int reject_all;
};

static int t4880_connected(void *clientp, curl_socket_t fd)
{
  struct t4880_ctx *ctx = (struct t4880_ctx *)clientp;
  int reject;

  (void)fd;
  ctx->calls++;
  reject = ctx->reject_all || (ctx->reject_first && ctx->calls == 1);
  curl_mprintf("connected callback #%d: %s\n", ctx->calls,
               reject ? "reject" : "accept");
  return reject ? CURL_CONNECTED_REJECT : CURL_CONNECTED_OK;
}

/* argv[2] is the mode: "accept", "reject-first" or "reject-all", argv[3] is
 * the port of the HTTP server and argv[4] the test number. The host name
 * resolves to the same address twice, so there is a second address to try
 * after a rejection. */
static CURLcode test_lib4880(const char *URL)
{
  CURLcode result = CURLE_OK;
  CURL *curl = NULL;
  struct curl_slist *resolve = NULL;
  struct curl_slist *tmp;
  struct t4880_ctx ctx;
  char dnsentry[256];
  char target_url[256];

  (void)URL;
  memset(&ctx, 0, sizeof(ctx));
  ctx.reject_first = !strcmp(libtest_arg2, "reject-first");
  ctx.reject_all = !strcmp(libtest_arg2, "reject-all");

  curl_msnprintf(dnsentry, sizeof(dnsentry),
                 "connected.example.com:%s:127.0.0.1,127.0.0.1",
                 libtest_arg3);
  curl_msnprintf(target_url, sizeof(target_url),
                 "http://connected.example.com:%s/%s",
                 libtest_arg3, libtest_arg4);

  global_init(CURL_GLOBAL_ALL);
  easy_init(curl);

  tmp = curl_slist_append(resolve, dnsentry);
  if(!tmp) {
    curl_mfprintf(stderr, "curl_slist_append() failed\n");
    result = TEST_ERR_MAJOR_BAD;
    goto test_cleanup;
  }
  resolve = tmp;

  easy_setopt(curl, CURLOPT_URL, target_url);
  easy_setopt(curl, CURLOPT_RESOLVE, resolve);
  easy_setopt(curl, CURLOPT_CONNECTEDFUNCTION, t4880_connected);
  easy_setopt(curl, CURLOPT_CONNECTEDDATA, &ctx);
  easy_setopt(curl, CURLOPT_WRITEDATA, stdout);

  result = curl_easy_perform(curl);
  curl_mprintf("result: %d\n", (int)result);

test_cleanup:

  curl_easy_cleanup(curl);
  curl_slist_free_all(resolve);
  curl_global_cleanup();

  return result;
}
