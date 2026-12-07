---
c: Copyright (C) Daniel Stenberg, <daniel@haxx.se>, et al.
SPDX-License-Identifier: curl
Title: CURLOPT_CONNECTEDDATA
Section: 3
Source: libcurl
See-also:
  - CURLOPT_CONNECTEDFUNCTION (3)
Protocol:
  - All
Added-in: 8.24.0
---

# NAME

CURLOPT_CONNECTEDDATA - pointer passed to the connected callback

# SYNOPSIS

~~~c
#include <curl/curl.h>

CURLcode curl_easy_setopt(CURL *handle, CURLOPT_CONNECTEDDATA, void *pointer);
~~~

# DESCRIPTION

Pass a *pointer* that is untouched by libcurl and passed as the first
argument in the connected callback set with CURLOPT_CONNECTEDFUNCTION(3).

# DEFAULT

NULL

# %PROTOCOLS%

# EXAMPLE

~~~c
struct priv {
  int rejected;
};

static int connected_cb(void *clientp, curl_socket_t fd)
{
  struct priv *p = clientp;
  (void)fd;
  if(!p->rejected) {
    /* reject the first socket that connects, accept the next */
    p->rejected = 1;
    return CURL_CONNECTED_REJECT;
  }
  return CURL_CONNECTED_OK;
}

int main(void)
{
  struct priv data = { 0 };
  CURL *curl = curl_easy_init();
  if(curl) {
    CURLcode result;
    curl_easy_setopt(curl, CURLOPT_URL, "https://example.com/");
    curl_easy_setopt(curl, CURLOPT_CONNECTEDFUNCTION, connected_cb);
    curl_easy_setopt(curl, CURLOPT_CONNECTEDDATA, &data);
    result = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
  }
}
~~~

# %AVAILABILITY%

# RETURN VALUE

curl_easy_setopt(3) returns a CURLcode indicating success or error.

CURLE_OK (0) means everything was OK, non-zero means an error occurred, see
libcurl-errors(3).
