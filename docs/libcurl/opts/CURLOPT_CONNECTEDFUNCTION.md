---
c: Copyright (C) Daniel Stenberg, <daniel@haxx.se>, et al.
SPDX-License-Identifier: curl
Title: CURLOPT_CONNECTEDFUNCTION
Section: 3
Source: libcurl
See-also:
  - CURLOPT_CONNECTEDDATA (3)
  - CURLOPT_HAPPY_EYEBALLS_TIMEOUT_MS (3)
  - CURLOPT_OPENSOCKETFUNCTION (3)
  - CURLOPT_PREREQFUNCTION (3)
  - CURLOPT_SOCKOPTFUNCTION (3)
Protocol:
  - All
Added-in: 8.24.0
---

# NAME

CURLOPT_CONNECTEDFUNCTION - user callback called when a TCP connect to one
address has succeeded, which can reject that socket

# SYNOPSIS

~~~c
#include <curl/curl.h>

/* These are the return codes for the connected callback. */
#define CURL_CONNECTED_OK 0
#define CURL_CONNECTED_REJECT 1 /* close this socket, try the next address */

int connected_callback(void *clientp, curl_socket_t curlfd);

CURLcode curl_easy_setopt(CURL *handle, CURLOPT_CONNECTEDFUNCTION,
                          connected_callback);
~~~

# DESCRIPTION

Pass a pointer to your callback function, which should match the prototype
shown above.

When a host name resolves to more than one address, libcurl tries them one
after the other, or several at once, see CURLOPT_HAPPY_EYEBALLS_TIMEOUT_MS(3).
This callback gets called each time the TCP connect to one of those addresses
has completed. It runs before any TLS handshake, proxy handshake or request
data is sent on the socket. *curlfd* is the connected socket. Applications can
inspect it, for example with getsockopt() or getpeername(), to decide if they
want to use it.

The callback function must return *CURL_CONNECTED_OK* to accept the socket,
or *CURL_CONNECTED_REJECT* to reject it. libcurl then closes the socket (using
CURLOPT_CLOSESOCKETFUNCTION(3) if set) and treats this address like one that
failed to connect: it continues with the next address if there is one. If no
address is left, the transfer fails with *CURLE_COULDNT_CONNECT*. Returning
*CURL_CONNECTED_REJECT* never makes libcurl fail a transfer as long as another
address works. Any return value other than *CURL_CONNECTED_OK* is treated as a
rejection.

The callback may be called several times for one transfer, once for each
address that connects. When libcurl tries several addresses at once, more than
one socket can connect before libcurl picks one, so the callback can also be
called for sockets that libcurl ends up not using. The callback must not close
the socket and must not keep the descriptor after it returns. It should return
quickly, since libcurl waits for it.

The callback is not called when:

- a connection is reused from the connection pool.

- the socket was already connected by the application, see
CURL_SOCKOPT_ALREADY_CONNECTED in CURLOPT_SOCKOPTFUNCTION(3).

- TCP Fast Open is enabled with CURLOPT_TCP_FASTOPEN(3), since the connect is
then not complete when libcurl moves on.

- the transport is not TCP: HTTP/3 (QUIC), UDP and Unix domain sockets.

The callback is also called for the TCP data connections libcurl opens for other
protocols, such as FTP passive mode.

When a proxy is used, the callback is called for the socket connected to the
proxy, not for a connection to the origin server. For an HTTP proxy that
tunnels, the tunnel is only set up after the callback returned.

The *clientp* pointer contains whatever user-defined value set using the
CURLOPT_CONNECTEDDATA(3) function.

# DEFAULT

NULL, which means that no callback is called.

# %PROTOCOLS%

# EXAMPLE

~~~c
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>

/* reject sockets that negotiated a TCP maximum segment size below 1400 */
static int connected_cb(void *clientp, curl_socket_t fd)
{
  int mss = 0;
  socklen_t len = sizeof(mss);
  (void)clientp;
  if(!getsockopt(fd, IPPROTO_TCP, TCP_MAXSEG, &mss, &len) && mss < 1400)
    return CURL_CONNECTED_REJECT;
  return CURL_CONNECTED_OK;
}

int main(void)
{
  CURL *curl = curl_easy_init();
  if(curl) {
    CURLcode result;
    curl_easy_setopt(curl, CURLOPT_URL, "https://example.com/");
    curl_easy_setopt(curl, CURLOPT_CONNECTEDFUNCTION, connected_cb);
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
