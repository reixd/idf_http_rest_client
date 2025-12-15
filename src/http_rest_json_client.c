/*
 * @file http_rest_json_client.c
 * @author Michael Heijmans
 *
 * MIT License
 *
 * Copyright (c) 2023 Michael Heijmans
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include "http_rest_json_client.h"

static const char *TAG = "http_rest_json_client";

// Returns true if Content-Type indicates JSON (application/json or */*+json)
static bool is_json_content_type(const char *content_type) {
  if (!content_type || !*content_type) return false;

  // Trim leading spaces
  while (*content_type == ' ' || *content_type == '\t') content_type++;

  if (strncasecmp(content_type, "application/json", 16) == 0) return true;

  // Match suffix +json (RFC 6839), e.g. "application/problem+json"
  const char *plus = strrchr(content_type, '+');
  if (plus && strncasecmp(plus, "+json", 5) == 0) return true;

  return false;
}

esp_err_t http_rest_client_get_json(char *url, http_rest_recv_json_t *http_rest_recv_json)
{
  esp_err_t ret = ESP_OK;
  http_rest_recv_buffer_t http_rest_recv_buffer;

  // Initialize output
  if (http_rest_recv_json) {
    http_rest_recv_json->json = NULL;
    http_rest_recv_json->status_code = 0;
  }

  ret = http_rest_client_get(url, &http_rest_recv_buffer);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "HTTP GET request failed: %s", esp_err_to_name(ret));
    if (http_rest_recv_json) http_rest_recv_json->status_code = 0; // no HTTP response
    return ret;
  }

  if (http_rest_recv_json) http_rest_recv_json->status_code = http_rest_recv_buffer.status_code;

  // Non-2xx considered error
  if (http_rest_recv_buffer.status_code >= 300) {
    ESP_LOGE(TAG, "HTTP GET failed with status code %d", http_rest_recv_buffer.status_code);
    ret = ESP_FAIL;
    goto cleanup;
  }

  // 204 No Content is valid success
  if (http_rest_recv_buffer.status_code == 204) {
    ret = ESP_OK;
    goto cleanup;
  }

  // Check Content-Type before parsing
  if (!is_json_content_type(http_rest_recv_buffer.content_type)) {
    ESP_LOGE(TAG, "Unexpected Content-Type for JSON GET: '%s'", http_rest_recv_buffer.content_type);
    ret = ESP_FAIL;
    goto cleanup;
  }

  ESP_LOGD(TAG, "Parsing JSON");
  cJSON *json = cJSON_Parse((char *) http_rest_recv_buffer.buffer);
  if (json == NULL) {
    const char *error_ptr = cJSON_GetErrorPtr();
    if (error_ptr != NULL) ESP_LOGE(TAG, "JSON parse error before: %s", error_ptr);
    ret = ESP_FAIL;
    goto cleanup;
  }

  if (http_rest_recv_json) http_rest_recv_json->json = json;
  ESP_LOGD(TAG, "JSON parsed");

cleanup:
  http_rest_client_cleanup(&http_rest_recv_buffer);
  return ret;
}

esp_err_t http_rest_client_get_json_with_auth(char *url, http_rest_recv_json_t *http_rest_recv_json, char *authString)
{
  esp_err_t ret = ESP_OK;
  http_rest_recv_buffer_t http_rest_recv_buffer;

  // Initialize output
  if (http_rest_recv_json) {
    http_rest_recv_json->json = NULL;
    http_rest_recv_json->status_code = 0;
  }

  ret = http_rest_client_get_with_auth(url, &http_rest_recv_buffer, authString);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "HTTP GET (auth) request failed: %s", esp_err_to_name(ret));
    if (http_rest_recv_json) http_rest_recv_json->status_code = 0;
    return ret;
  }

  if (http_rest_recv_json) http_rest_recv_json->status_code = http_rest_recv_buffer.status_code;

  if (http_rest_recv_buffer.status_code >= 300) {
    ESP_LOGE(TAG, "HTTP GET (auth) failed with status code %d", http_rest_recv_buffer.status_code);
    ret = ESP_FAIL;
    goto cleanup;
  }

  if (http_rest_recv_buffer.status_code == 204) {
    ret = ESP_OK;
    goto cleanup;
  }

  if (!is_json_content_type(http_rest_recv_buffer.content_type)) {
    ESP_LOGE(TAG, "Unexpected Content-Type for JSON GET (auth): '%s'", http_rest_recv_buffer.content_type);
    ret = ESP_FAIL;
    goto cleanup;
  }

  ESP_LOGD(TAG, "Parsing JSON");
  cJSON *json = cJSON_Parse((char *) http_rest_recv_buffer.buffer);
  if (json == NULL) {
    const char *error_ptr = cJSON_GetErrorPtr();
    if (error_ptr != NULL) ESP_LOGE(TAG, "JSON parse error before: %s", error_ptr);
    ret = ESP_FAIL;
    goto cleanup;
  }

  if (http_rest_recv_json) http_rest_recv_json->json = json;
  ESP_LOGD(TAG, "JSON parsed");

cleanup:
  http_rest_client_cleanup(&http_rest_recv_buffer);
  return ret;
}

esp_err_t http_rest_client_delete_json(char *url, http_rest_recv_json_t *http_rest_recv_json)
{
  esp_err_t ret = ESP_OK;
  http_rest_recv_buffer_t http_rest_recv_buffer;

  // Initialize output
  if (http_rest_recv_json) {
    http_rest_recv_json->json = NULL;
    http_rest_recv_json->status_code = 0;
  }

  ret = http_rest_client_delete(url, &http_rest_recv_buffer);
  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "HTTP DELETE request failed: %s", esp_err_to_name(ret));
    if (http_rest_recv_json) http_rest_recv_json->status_code = 0;
    return ret;
  }

  if (http_rest_recv_json) http_rest_recv_json->status_code = http_rest_recv_buffer.status_code;

  if (http_rest_recv_buffer.status_code >= 300) {
    ESP_LOGE(TAG, "HTTP DELETE failed with status code %d", http_rest_recv_buffer.status_code);
    ret = ESP_FAIL;
    goto cleanup;
  }

  // 204 No Content is a valid success
  if (http_rest_recv_buffer.status_code == 204) {
    ret = ESP_OK;
    goto cleanup;
  }

  if (!is_json_content_type(http_rest_recv_buffer.content_type)) {
    ESP_LOGE(TAG, "Unexpected Content-Type for JSON DELETE: '%s'", http_rest_recv_buffer.content_type);
    ret = ESP_FAIL;
    goto cleanup;
  }

  ESP_LOGD(TAG, "Parsing JSON");
  cJSON *json = cJSON_Parse((char *) http_rest_recv_buffer.buffer);
  if (json == NULL) {
    const char *error_ptr = cJSON_GetErrorPtr();
    if (error_ptr != NULL) ESP_LOGE(TAG, "JSON parse error before: %s", error_ptr);
    ret = ESP_FAIL;
    goto cleanup;
  }

  if (http_rest_recv_json) http_rest_recv_json->json = json;
  ESP_LOGD(TAG, "JSON parsed");

cleanup:
  http_rest_client_cleanup(&http_rest_recv_buffer);
  return ret;
}

esp_err_t http_rest_client_post_json(char *url, cJSON *body_json, http_rest_recv_json_t *http_rest_recv_json)
{
  esp_err_t ret = ESP_OK;

  // Initialize output
  if (http_rest_recv_json) {
    http_rest_recv_json->json = NULL;
    http_rest_recv_json->status_code = 0;
  }

  char *body_data = cJSON_Print(body_json);
  http_rest_recv_buffer_t http_rest_recv_buffer;

  ret = http_rest_client_post(url, body_data, &http_rest_recv_buffer);
  free(body_data);

  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "HTTP POST request failed: %s", esp_err_to_name(ret));
    if (http_rest_recv_json) http_rest_recv_json->status_code = 0;
    return ret;
  }

  if (http_rest_recv_json) http_rest_recv_json->status_code = http_rest_recv_buffer.status_code;

  if (http_rest_recv_buffer.status_code >= 300) {
    ESP_LOGE(TAG, "HTTP POST failed with status code %d", http_rest_recv_buffer.status_code);
    ret = ESP_FAIL;
    goto cleanup;
  }

  // 204 No Content is valid success
  if (http_rest_recv_buffer.status_code == 204) {
    ret = ESP_OK;
    goto cleanup;
  }

  if (!is_json_content_type(http_rest_recv_buffer.content_type)) {
    ESP_LOGE(TAG, "Unexpected Content-Type for JSON POST: '%s'", http_rest_recv_buffer.content_type);
    ret = ESP_FAIL;
    goto cleanup;
  }

  ESP_LOGD(TAG, "Parsing JSON");
  cJSON *json = cJSON_Parse((char *) http_rest_recv_buffer.buffer);
  if (json == NULL) {
    const char *error_ptr = cJSON_GetErrorPtr();
    if (error_ptr != NULL) ESP_LOGE(TAG, "JSON parse error before: %s", error_ptr);
    ret = ESP_FAIL;
    goto cleanup;
  }

  if (http_rest_recv_json) http_rest_recv_json->json = json;
  ESP_LOGD(TAG, "JSON parsed");

cleanup:
  http_rest_client_cleanup(&http_rest_recv_buffer);
  return ret;
}

esp_err_t http_rest_client_put_json(char *url, cJSON *body_json, http_rest_recv_json_t *http_rest_recv_json)
{
  esp_err_t ret = ESP_OK;

  // Initialize output
  if (http_rest_recv_json) {
    http_rest_recv_json->json = NULL;
    http_rest_recv_json->status_code = 0;
  }

  char *body_data = cJSON_Print(body_json);
  http_rest_recv_buffer_t http_rest_recv_buffer;

  ret = http_rest_client_put(url, body_data, &http_rest_recv_buffer);
  free(body_data);

  if (ret != ESP_OK) {
    ESP_LOGE(TAG, "HTTP PUT request failed: %s", esp_err_to_name(ret));
    if (http_rest_recv_json) http_rest_recv_json->status_code = 0;
    return ret;
  }

  if (http_rest_recv_json) http_rest_recv_json->status_code = http_rest_recv_buffer.status_code;

  if (http_rest_recv_buffer.status_code >= 300) {
    ESP_LOGE(TAG, "HTTP PUT failed with status code %d", http_rest_recv_buffer.status_code);
    ret = ESP_FAIL;
    goto cleanup;
  }

  if (!is_json_content_type(http_rest_recv_buffer.content_type)) {
    ESP_LOGE(TAG, "Unexpected Content-Type for JSON PUT: '%s'", http_rest_recv_buffer.content_type);
    ret = ESP_FAIL;
    goto cleanup;
  }

  ESP_LOGD(TAG, "Parsing JSON");
  cJSON *json = cJSON_Parse((char *) http_rest_recv_buffer.buffer);
  if (json == NULL) {
    const char *error_ptr = cJSON_GetErrorPtr();
    if (error_ptr != NULL) ESP_LOGE(TAG, "JSON parse error before: %s", error_ptr);
    ret = ESP_FAIL;
    goto cleanup;
  }

  if (http_rest_recv_json) http_rest_recv_json->json = json;
  ESP_LOGD(TAG, "JSON parsed");

cleanup:
  http_rest_client_cleanup(&http_rest_recv_buffer);
  return ret;
}

void http_rest_client_cleanup_json(http_rest_recv_json_t *http_rest_recv_json)
{
  if (!http_rest_recv_json) return;
  if (http_rest_recv_json->json != NULL) {
    cJSON_Delete(http_rest_recv_json->json);
    http_rest_recv_json->json = NULL;
  }
  http_rest_recv_json->status_code = 0;
  ESP_LOGD(TAG, "Cleaned up http_rest_recv_json");
}