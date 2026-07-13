
//
// http-get.h
//
// Copyright (c) 2013 Stephen Mathieson
// MIT licensed
//


#ifndef HTTP_GET_H
#define HTTP_GET_H 1

#include <stdlib.h>
#include <curl/curl.h>

#define HTTP_GET_VERSION "0.4.0"
#define HTTP_GET_TIMEOUT 30L
#define HTTP_GET_CONNECT_TIMEOUT 10L

typedef struct {
  char *data;
  size_t size;
  long status;
  int ok;
  CURLcode code;
} http_get_response_t;

http_get_response_t *http_get(const char *);
http_get_response_t *http_get_shared(const char *, void *);

int http_get_file(const char *, const char *);
int http_get_file_shared(const char *, const char *, void *);

void http_get_free(http_get_response_t *);

#endif
