
//
// http-get.c
//
// Copyright (c) 2013 Stephen Mathieson
// MIT licensed
//

#include <curl/curl.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "http-get.h"

/**
 * HTTP GET write callback
 */

static size_t http_get_cb(void *contents, size_t size, size_t nmemb, void *userp) {
  size_t realsize = size * nmemb;
  http_get_response_t *res = userp;

  if (0 == res->data) {
    res->data = malloc(realsize + 1);
  } else {
    void *ptr = realloc(res->data, res->size + realsize + 1);

    if (NULL == ptr) {
      fprintf(stderr, "not enough memory!");
      return 0;
    }

    res->data = ptr;
  }

  memset(res->data + res->size, 0, realsize);
  memcpy(res->data + res->size, contents, realsize);
  res->size += realsize;
  res->data[res->size] = 0;

  return realsize;
}

static void http_get_configure(CURL *req, CURLSH *share) {
  if (share) {
    curl_easy_setopt(req, CURLOPT_SHARE, share);
  }

  curl_easy_setopt(req, CURLOPT_HTTPGET, 1);
  curl_easy_setopt(req, CURLOPT_FOLLOWLOCATION, 1);
  curl_easy_setopt(req, CURLOPT_NOSIGNAL, 1);
  curl_easy_setopt(req, CURLOPT_CONNECTTIMEOUT, HTTP_GET_CONNECT_TIMEOUT);
  curl_easy_setopt(req, CURLOPT_TIMEOUT, HTTP_GET_TIMEOUT);
}

http_get_response_t *http_get_shared(const char *url, CURLSH *share) {
  CURL *req = curl_easy_init();
  if (!req) return NULL;

  http_get_response_t *res = malloc(sizeof(http_get_response_t));
  if (!res) {
    curl_easy_cleanup(req);
    return NULL;
  }
  memset(res, 0, sizeof(http_get_response_t));

  curl_easy_setopt(req, CURLOPT_URL, url);
  http_get_configure(req, share);
  curl_easy_setopt(req, CURLOPT_WRITEFUNCTION, http_get_cb);
  curl_easy_setopt(req, CURLOPT_WRITEDATA, (void *) res);
  curl_easy_setopt(req, CURLOPT_USERAGENT, "http-get.c/"HTTP_GET_VERSION);

  res->code = curl_easy_perform(req);

  curl_easy_getinfo(req, CURLINFO_RESPONSE_CODE, &res->status);
  res->ok = (200 == res->status && CURLE_OK == res->code) ? 1 : 0;
  curl_easy_cleanup(req);

  return res;
}

/**
 * Perform an HTTP(S) GET on `url`
 */

http_get_response_t *http_get(const char *url) {
  return http_get_shared(url, NULL);
}

/**
 * HTTP GET file write callback
 */

static size_t http_get_file_cb(void *ptr, size_t size, size_t nmemb, void *stream) {
  fflush(stream);
  size_t n = fwrite(ptr, size, nmemb, stream);
  return n;
}

/**
 * Request `url` and save to `file`
 */

int http_get_file_shared(const char *url, const char *file, CURLSH *share) {
  CURL *req = curl_easy_init();
  if (!req) return -1;

  FILE *fp = fopen(file, "wb");
  if (!fp) {
    curl_easy_cleanup(req);
    return -1;
  }

  curl_easy_setopt(req, CURLOPT_URL, url);
  http_get_configure(req, share);
  curl_easy_setopt(req, CURLOPT_WRITEFUNCTION, http_get_file_cb);
  curl_easy_setopt(req, CURLOPT_WRITEDATA, fp);
  CURLcode res = curl_easy_perform(req);

  long status;
  curl_easy_getinfo(req, CURLINFO_RESPONSE_CODE, &status);

  curl_easy_cleanup(req);
  fclose(fp);

  if (CURLE_OPERATION_TIMEDOUT == res) return -2;
  return (200 == status && CURLE_OK == res) ? 0 : -1;
}

int http_get_file(const char *url, const char *file) {
  return http_get_file_shared(url, file, NULL);
}

/**
 * Free the given `res`
 */

void http_get_free(http_get_response_t *res) {
  if (NULL == res) return;
  if (NULL != res->data) free(res->data);
  res->data = NULL;
  res->size = 0;
  free(res);
}
