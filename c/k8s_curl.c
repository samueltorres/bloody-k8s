#include <curl/curl.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>

#define BK8S_MAX_HANDLES 16
#define BK8S_MAX_RESP_BYTES (128ULL * 1024ULL * 1024ULL)

typedef struct {
    uint8_t *data;
    size_t len;
    size_t cap;
} bk8s_buf_t;

typedef struct {
    atomic_uint_fast64_t refcount;
    pthread_mutex_t mu;
    pthread_mutex_t share_mu;
    pthread_mutex_t multi_mu;
    CURLSH *share;
    CURLM *multi;
    CURL *handles[BK8S_MAX_HANDLES];
    int handle_count;

    uint8_t *ca_pem;
    size_t ca_len;
    uint8_t *cert_pem;
    size_t cert_len;
    uint8_t *key_pem;
    size_t key_len;
    int32_t insecure;

    /* Fallback temp paths only used if libcurl lacks *_BLOB support */
    char tmp_dir[128];
    char ca_path[160];
    char cert_path[160];
    char key_path[160];
    atomic_int use_files;
} bk8s_pool_t;

void bk8s_pool_retain(uint64_t pool_handle);
void bk8s_pool_release(uint64_t pool_handle);

static pthread_once_t g_curl_init_once = PTHREAD_ONCE_INIT;
static void bk8s_curl_global_init(void) {
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

static uint8_t *bk8s_dup_bytes(const uint8_t *src, size_t len) {
    if (!src || len == 0 || len == SIZE_MAX) return NULL;
    uint8_t *dst = (uint8_t *)malloc(len + 1);
    if (!dst) return NULL;
    memcpy(dst, src, len);
    dst[len] = 0;
    return dst;
}

static int bk8s_write_file_0600(const char *path, const uint8_t *data, size_t len) {
    int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
    if (fd < 0) return -1;
    size_t off = 0;
    while (off < len) {
        ssize_t w = write(fd, data + off, len - off);
        if (w < 0) {
            if (errno == EINTR) continue;
            close(fd);
            unlink(path);
            return -1;
        }
        if (w == 0) {
            close(fd);
            unlink(path);
            return -1;
        }
        off += (size_t)w;
    }
    if (close(fd) != 0) {
        unlink(path);
        return -1;
    }
    return 0;
}

static int bk8s_ensure_fallback_files(bk8s_pool_t *p) {
    if (atomic_load_explicit(&p->use_files, memory_order_acquire)) return 0;
    strcpy(p->tmp_dir, "/tmp/bk8s-tls-XXXXXX");
    if (!mkdtemp(p->tmp_dir)) {
        p->tmp_dir[0] = 0;
        return -1;
    }
    int ok = 1;
    if (p->ca_pem && p->ca_len > 0) {
        snprintf(p->ca_path, sizeof(p->ca_path), "%s/ca.crt", p->tmp_dir);
        if (bk8s_write_file_0600(p->ca_path, p->ca_pem, p->ca_len) != 0) ok = 0;
    }
    if (ok && p->cert_pem && p->cert_len > 0) {
        snprintf(p->cert_path, sizeof(p->cert_path), "%s/client.crt", p->tmp_dir);
        if (bk8s_write_file_0600(p->cert_path, p->cert_pem, p->cert_len) != 0) ok = 0;
    }
    if (ok && p->key_pem && p->key_len > 0) {
        snprintf(p->key_path, sizeof(p->key_path), "%s/client.key", p->tmp_dir);
        if (bk8s_write_file_0600(p->key_path, p->key_pem, p->key_len) != 0) ok = 0;
    }
    if (!ok) {
        if (p->ca_path[0]) { unlink(p->ca_path); p->ca_path[0] = 0; }
        if (p->cert_path[0]) { unlink(p->cert_path); p->cert_path[0] = 0; }
        if (p->key_path[0]) { unlink(p->key_path); p->key_path[0] = 0; }
        rmdir(p->tmp_dir);
        p->tmp_dir[0] = 0;
        return -1;
    }
    atomic_store_explicit(&p->use_files, 1, memory_order_release);
    return 0;
}

static void bk8s_share_lock(CURL *handle, curl_lock_data data, curl_lock_access access, void *userptr) {
    (void)handle; (void)data; (void)access;
    bk8s_pool_t *p = (bk8s_pool_t *)userptr;
    pthread_mutex_lock(&p->share_mu);
}

static void bk8s_share_unlock(CURL *handle, curl_lock_data data, void *userptr) {
    (void)handle; (void)data;
    bk8s_pool_t *p = (bk8s_pool_t *)userptr;
    pthread_mutex_unlock(&p->share_mu);
}

static int bk8s_configure_tls(bk8s_pool_t *p, CURL *c) {
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_TCP_NODELAY, 1L);
    curl_easy_setopt(c, CURLOPT_HTTP_VERSION, (long)CURL_HTTP_VERSION_2TLS);
    curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "");
    curl_easy_setopt(c, CURLOPT_TCP_KEEPALIVE, 1L);
    curl_easy_setopt(c, CURLOPT_BUFFERSIZE, 131072L);
#ifdef CURLOPT_PROTOCOLS_STR
    curl_easy_setopt(c, CURLOPT_PROTOCOLS_STR, "http,https");
#else
    curl_easy_setopt(c, CURLOPT_PROTOCOLS, (long)(CURLPROTO_HTTP | CURLPROTO_HTTPS));
#endif
    if (p->share) {
        curl_easy_setopt(c, CURLOPT_SHARE, p->share);
    }

    if (p->insecure) {
        curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 0L);
    } else {
        curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 2L);
    }

    int blob_failed = atomic_load_explicit(&p->use_files, memory_order_acquire);

#ifdef CURLOPT_CAINFO_BLOB
    if (!blob_failed && !p->insecure && p->ca_pem && p->ca_len > 0) {
        struct curl_blob b = { p->ca_pem, p->ca_len, CURL_BLOB_COPY };
        CURLcode rc = curl_easy_setopt(c, CURLOPT_CAINFO_BLOB, &b);
        if (rc != CURLE_OK) blob_failed = 1;
    }
#else
    if (!p->insecure && p->ca_pem && p->ca_len > 0) blob_failed = 1;
#endif

#ifdef CURLOPT_SSLCERT_BLOB
    if (!blob_failed && p->cert_pem && p->cert_len > 0) {
        struct curl_blob b = { p->cert_pem, p->cert_len, CURL_BLOB_COPY };
        CURLcode rc = curl_easy_setopt(c, CURLOPT_SSLCERT_BLOB, &b);
        if (rc != CURLE_OK) blob_failed = 1;
    }
#else
    if (p->cert_pem && p->cert_len > 0) blob_failed = 1;
#endif

#ifdef CURLOPT_SSLKEY_BLOB
    if (!blob_failed && p->key_pem && p->key_len > 0) {
        struct curl_blob b = { p->key_pem, p->key_len, CURL_BLOB_COPY };
        CURLcode rc = curl_easy_setopt(c, CURLOPT_SSLKEY_BLOB, &b);
        if (rc != CURLE_OK) blob_failed = 1;
    }
#else
    if (p->key_pem && p->key_len > 0) blob_failed = 1;
#endif

    if (blob_failed) {
        pthread_mutex_lock(&p->mu);
        int fb_rc = bk8s_ensure_fallback_files(p);
        pthread_mutex_unlock(&p->mu);
        if (fb_rc != 0) {
            return -1;
        }
        if (!p->insecure && p->ca_path[0]) {
            curl_easy_setopt(c, CURLOPT_CAINFO, p->ca_path);
        }
        if (p->cert_path[0]) {
            curl_easy_setopt(c, CURLOPT_SSLCERT, p->cert_path);
        }
        if (p->key_path[0]) {
            curl_easy_setopt(c, CURLOPT_SSLKEY, p->key_path);
        }
    }
    return 0;
}

static size_t bk8s_write_cb(char *ptr, size_t size, size_t nmemb, void *userdata) {
    if (size != 0 && nmemb > SIZE_MAX / size) return 0;
    size_t n = size * nmemb;
    bk8s_buf_t *b = (bk8s_buf_t *)userdata;
    if (n == 0) return 0;
    if (b->len > BK8S_MAX_RESP_BYTES || n > BK8S_MAX_RESP_BYTES - b->len) return 0;
    if (b->len + n > b->cap) {
        size_t new_cap = b->cap ? b->cap : 16384;
        while (new_cap < b->len + n) {
            if (new_cap > SIZE_MAX / 2) {
                new_cap = b->len + n;
                break;
            }
            new_cap *= 2;
        }
        uint8_t *nd = (uint8_t *)realloc(b->data, new_cap);
        if (!nd) return 0;
        b->data = nd;
        b->cap = new_cap;
    }
    memcpy(b->data + b->len, ptr, n);
    b->len += n;
    return n;
}

uint64_t bk8s_pool_new(
    const uint8_t *ca_pem, size_t ca_len,
    const uint8_t *cert_pem, size_t cert_len,
    const uint8_t *key_pem, size_t key_len,
    int32_t insecure_skip_verify
) {
    pthread_once(&g_curl_init_once, bk8s_curl_global_init);
    bk8s_pool_t *p = (bk8s_pool_t *)calloc(1, sizeof(bk8s_pool_t));
    if (!p) return 0;
    atomic_init(&p->refcount, 1);
    atomic_init(&p->use_files, 0);
    pthread_mutex_init(&p->mu, NULL);
    pthread_mutex_init(&p->share_mu, NULL);
    pthread_mutex_init(&p->multi_mu, NULL);
    p->share = curl_share_init();
    if (p->share) {
        curl_share_setopt(p->share, CURLSHOPT_LOCKFUNC, bk8s_share_lock);
        curl_share_setopt(p->share, CURLSHOPT_UNLOCKFUNC, bk8s_share_unlock);
        curl_share_setopt(p->share, CURLSHOPT_USERDATA, p);
        curl_share_setopt(p->share, CURLSHOPT_SHARE, CURL_LOCK_DATA_DNS);
        curl_share_setopt(p->share, CURLSHOPT_SHARE, CURL_LOCK_DATA_SSL_SESSION);
    }
    p->multi = curl_multi_init();
    if (p->multi) {
        curl_multi_setopt(p->multi, CURLMOPT_PIPELINING, (long)CURLPIPE_MULTIPLEX);
        curl_multi_setopt(p->multi, CURLMOPT_MAX_HOST_CONNECTIONS, 2L);
    }
    if (ca_len > 0) {
        p->ca_pem = bk8s_dup_bytes(ca_pem, ca_len);
        if (!p->ca_pem) {
            bk8s_pool_release((uint64_t)(uintptr_t)p);
            return 0;
        }
        p->ca_len = ca_len;
    }
    if (cert_len > 0) {
        p->cert_pem = bk8s_dup_bytes(cert_pem, cert_len);
        if (!p->cert_pem) {
            bk8s_pool_release((uint64_t)(uintptr_t)p);
            return 0;
        }
        p->cert_len = cert_len;
    }
    if (key_len > 0) {
        p->key_pem = bk8s_dup_bytes(key_pem, key_len);
        if (!p->key_pem) {
            bk8s_pool_release((uint64_t)(uintptr_t)p);
            return 0;
        }
        p->key_len = key_len;
    }
    p->insecure = insecure_skip_verify;
    return (uint64_t)(uintptr_t)p;
}

void bk8s_pool_retain(uint64_t pool_handle) {
    bk8s_pool_t *p = (bk8s_pool_t *)(uintptr_t)pool_handle;
    if (!p) return;
    atomic_fetch_add_explicit(&p->refcount, 1, memory_order_relaxed);
}

void bk8s_pool_release(uint64_t pool_handle) {
    bk8s_pool_t *p = (bk8s_pool_t *)(uintptr_t)pool_handle;
    if (!p) return;
    if (atomic_fetch_sub_explicit(&p->refcount, 1, memory_order_acq_rel) != 1) {
        return;
    }
    pthread_mutex_lock(&p->mu);
    for (int i = 0; i < p->handle_count; i++) {
        if (p->handles[i]) curl_easy_cleanup(p->handles[i]);
    }
    p->handle_count = 0;
    pthread_mutex_unlock(&p->mu);
    if (p->multi) curl_multi_cleanup(p->multi);
    if (p->share) curl_share_cleanup(p->share);
    pthread_mutex_destroy(&p->multi_mu);
    pthread_mutex_destroy(&p->share_mu);
    pthread_mutex_destroy(&p->mu);

    if (atomic_load_explicit(&p->use_files, memory_order_acquire)) {
        if (p->ca_path[0]) unlink(p->ca_path);
        if (p->cert_path[0]) unlink(p->cert_path);
        if (p->key_path[0]) unlink(p->key_path);
        if (p->tmp_dir[0]) rmdir(p->tmp_dir);
    }
    if (p->key_pem && p->key_len > 0) {
        volatile uint8_t *vp = p->key_pem;
        for (size_t i = 0; i < p->key_len; i++) vp[i] = 0;
    }
    free(p->ca_pem);
    free(p->cert_pem);
    free(p->key_pem);
    free(p);
}

void bk8s_pool_free(uint64_t pool_handle) {
    bk8s_pool_release(pool_handle);
}

static CURL *bk8s_checkout_handle(bk8s_pool_t *p) {
    CURL *c = NULL;
    pthread_mutex_lock(&p->mu);
    if (p->handle_count > 0) {
        c = p->handles[--p->handle_count];
    }
    pthread_mutex_unlock(&p->mu);
    if (!c) {
        c = curl_easy_init();
        if (c) bk8s_configure_tls(p, c);
    }
    return c;
}

static void bk8s_return_handle(bk8s_pool_t *p, CURL *c) {
    if (!c) return;
    /* Keep TCP/TLS/HTTP2 connection alive inside the handle; clear per-request options.
     * NOTE: CURLOPT_POSTFIELDS implicitly switches to POST in libcurl, so CURLOPT_HTTPGET
     * MUST be set AFTER clearing CURLOPT_POSTFIELDS! */
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, NULL);
    curl_easy_setopt(c, CURLOPT_POSTFIELDS, NULL);
    curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, 0L);
    curl_easy_setopt(c, CURLOPT_CUSTOMREQUEST, NULL);
    curl_easy_setopt(c, CURLOPT_HTTPGET, 1L);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, NULL);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT_MS, 0L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, 0L);

    int kept = 0;
    pthread_mutex_lock(&p->mu);
    if (p->handle_count < BK8S_MAX_HANDLES) {
        p->handles[p->handle_count++] = c;
        kept = 1;
    }
    pthread_mutex_unlock(&p->mu);
    if (!kept) curl_easy_cleanup(c);
}

uint64_t bk8s_pool_request(
    uint64_t pool_handle,
    const uint8_t *method, size_t method_len,
    const uint8_t *url, size_t url_len,
    const uint8_t *headers_nul, size_t headers_len,
    const uint8_t *body, size_t body_len,
    int64_t connect_timeout_ms,
    int64_t total_timeout_ms,
    int32_t *out_status,
    uint64_t *out_len,
    int32_t *out_ok
) {
    bk8s_pool_t *p = (bk8s_pool_t *)(uintptr_t)pool_handle;
    bk8s_buf_t *buf = (bk8s_buf_t *)calloc(1, sizeof(bk8s_buf_t));
    if (!buf) {
        if (out_ok) *out_ok = 0;
        if (out_len) *out_len = 0;
        return 0;
    }
    if (!p) {
        const char *msg = "null curl pool handle";
        bk8s_write_cb((char *)msg, 1, strlen(msg), buf);
        if (out_ok) *out_ok = 0;
        if (out_len) *out_len = (uint64_t)buf->len;
        return (uint64_t)(uintptr_t)buf;
    }

    CURL *c = bk8s_checkout_handle(p);
    if (!c) {
        const char *msg = "curl_easy_init failed";
        bk8s_write_cb((char *)msg, 1, strlen(msg), buf);
        if (out_ok) *out_ok = 0;
        if (out_len) *out_len = (uint64_t)buf->len;
        return (uint64_t)(uintptr_t)buf;
    }

    char method_z[16];
    size_t mcopy = method_len < sizeof(method_z) - 1 ? method_len : sizeof(method_z) - 1;
    memcpy(method_z, method, mcopy);
    method_z[mcopy] = 0;

    char *url_z = (char *)malloc(url_len + 1);
    if (!url_z) {
        bk8s_return_handle(p, c);
        if (out_ok) *out_ok = 0;
        if (out_len) *out_len = 0;
        return (uint64_t)(uintptr_t)buf;
    }
    memcpy(url_z, url, url_len);
    url_z[url_len] = 0;

    struct curl_slist *hdrs = NULL;
    if (headers_nul && headers_len > 0) {
        size_t pos = 0;
        while (pos < headers_len) {
            const char *h = (const char *)(headers_nul + pos);
            size_t hlen = strnlen(h, headers_len - pos);
            if (hlen > 0) {
                char *hz = (char *)malloc(hlen + 1);
                if (!hz) {
                    if (hdrs) curl_slist_free_all(hdrs);
                    free(url_z);
                    bk8s_return_handle(p, c);
                    const char *msg = "header allocation failed";
                    bk8s_write_cb((char *)msg, 1, strlen(msg), buf);
                    if (out_status) *out_status = 0;
                    if (out_len) *out_len = (uint64_t)buf->len;
                    if (out_ok) *out_ok = 0;
                    return (uint64_t)(uintptr_t)buf;
                }
                memcpy(hz, h, hlen);
                hz[hlen] = 0;
                struct curl_slist *next = curl_slist_append(hdrs, hz);
                free(hz);
                if (!next) {
                    if (hdrs) curl_slist_free_all(hdrs);
                    free(url_z);
                    bk8s_return_handle(p, c);
                    const char *msg = "curl_slist_append failed";
                    bk8s_write_cb((char *)msg, 1, strlen(msg), buf);
                    if (out_status) *out_status = 0;
                    if (out_len) *out_len = (uint64_t)buf->len;
                    if (out_ok) *out_ok = 0;
                    return (uint64_t)(uintptr_t)buf;
                }
                hdrs = next;
            }
            pos += hlen + 1;
        }
    }

    char errbuf[CURL_ERROR_SIZE];
    errbuf[0] = 0;
    curl_easy_setopt(c, CURLOPT_ERRORBUFFER, errbuf);
    curl_easy_setopt(c, CURLOPT_URL, url_z);
    if (body && body_len > 0) {
        curl_easy_setopt(c, CURLOPT_POSTFIELDS, (const char *)body);
        curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE_LARGE, (curl_off_t)body_len);
    } else {
        curl_easy_setopt(c, CURLOPT_POSTFIELDS, NULL);
        curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, 0L);
    }
    if (strcmp(method_z, "GET") == 0) {
        curl_easy_setopt(c, CURLOPT_HTTPGET, 1L);
        curl_easy_setopt(c, CURLOPT_CUSTOMREQUEST, NULL);
    } else {
        curl_easy_setopt(c, CURLOPT_CUSTOMREQUEST, method_z);
    }
    if (hdrs) curl_easy_setopt(c, CURLOPT_HTTPHEADER, hdrs);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT_MS, connect_timeout_ms > 0 ? (long)connect_timeout_ms : 0L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, total_timeout_ms > 0 ? (long)total_timeout_ms : 0L);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, bk8s_write_cb);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, buf);

    CURLcode rc = curl_easy_perform(c);
    long status_code = 0;
    if (rc == CURLE_OK) {
        curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &status_code);
    }

    curl_easy_setopt(c, CURLOPT_ERRORBUFFER, NULL);
    if (hdrs) curl_slist_free_all(hdrs);
    free(url_z);

    if (rc == CURLE_OK) {
        bk8s_return_handle(p, c);
        if (out_status) *out_status = (int32_t)status_code;
        if (out_len) *out_len = (uint64_t)buf->len;
        if (out_ok) *out_ok = 1;
    } else {
        /* Drop potentially broken connection handle on transport error */
        curl_easy_cleanup(c);
        buf->len = 0;
        const char *msg = errbuf[0] ? errbuf : curl_easy_strerror(rc);
        bk8s_write_cb((char *)msg, 1, strlen(msg), buf);
        if (out_status) *out_status = 0;
        if (out_len) *out_len = (uint64_t)buf->len;
        if (out_ok) *out_ok = 0;
    }
    return (uint64_t)(uintptr_t)buf;
}

uint64_t bk8s_buf_copy(uint64_t buf_handle, uint64_t offset, uint8_t *dst, size_t dst_len) {
    bk8s_buf_t *b = (bk8s_buf_t *)(uintptr_t)buf_handle;
    if (!b || !dst || offset >= b->len) return 0;
    size_t avail = b->len - (size_t)offset;
    size_t n = avail < dst_len ? avail : dst_len;
    memcpy(dst, b->data + offset, n);
    return (uint64_t)n;
}

void bk8s_buf_free(uint64_t buf_handle) {
    bk8s_buf_t *b = (bk8s_buf_t *)(uintptr_t)buf_handle;
    if (!b) return;
    free(b->data);
    free(b);
}

/* Multiplexes `count` HTTP/2 GET requests simultaneously over the pool's persistent CURLM
 * connection (1 TCP+TLS connection, N concurrent HTTP/2 streams!).
 * `urls_nul`: count NUL-terminated URLs packed back-to-back.
 * `headers_nul`: shared NUL-terminated headers applied to every request in the batch.
 * Output arrays (`out_bufs`, `out_statuses`, `out_lens`, `out_oks`) must each have length >= count. */
void bk8s_pool_multi_get(
    uint64_t pool_handle,
    uint64_t count,
    const uint8_t *urls_nul, size_t urls_len,
    const uint8_t *headers_nul, size_t headers_len,
    int64_t connect_timeout_ms,
    int64_t total_timeout_ms,
    uint64_t *out_bufs, size_t out_bufs_len,
    int32_t *out_statuses, size_t out_statuses_len,
    uint64_t *out_lens, size_t out_lens_len,
    int32_t *out_oks, size_t out_oks_len
) {
    bk8s_pool_t *p = (bk8s_pool_t *)(uintptr_t)pool_handle;
    if (!p || !p->multi || count == 0 || count > 64) return;
    if (out_bufs_len < count || out_statuses_len < count || out_lens_len < count || out_oks_len < count) return;

    for (uint64_t i = 0; i < count; i++) {
        out_bufs[i] = 0;
        out_statuses[i] = 0;
        out_lens[i] = 0;
        out_oks[i] = 0;
    }

    struct curl_slist *hdrs = NULL;
    if (headers_nul && headers_len > 0) {
        size_t pos = 0;
        while (pos < headers_len) {
            const char *h = (const char *)(headers_nul + pos);
            size_t hlen = strnlen(h, headers_len - pos);
            if (hlen > 0) {
                char *hz = (char *)malloc(hlen + 1);
                if (!hz) {
                    if (hdrs) curl_slist_free_all(hdrs);
                    return;
                }
                memcpy(hz, h, hlen);
                hz[hlen] = 0;
                struct curl_slist *next = curl_slist_append(hdrs, hz);
                free(hz);
                if (!next) {
                    if (hdrs) curl_slist_free_all(hdrs);
                    return;
                }
                hdrs = next;
            }
            pos += hlen + 1;
        }
    }

    CURL *easies[64];
    bk8s_buf_t *bufs[64];
    char *url_zs[64];
    memset(easies, 0, sizeof(easies));
    memset(bufs, 0, sizeof(bufs));
    memset(url_zs, 0, sizeof(url_zs));

    size_t upos = 0;
    for (uint64_t i = 0; i < count; i++) {
        bufs[i] = (bk8s_buf_t *)calloc(1, sizeof(bk8s_buf_t));
        if (upos < urls_len) {
            const char *u = (const char *)(urls_nul + upos);
            size_t ulen = strnlen(u, urls_len - upos);
            url_zs[i] = (char *)malloc(ulen + 1);
            if (url_zs[i]) {
                memcpy(url_zs[i], u, ulen);
                url_zs[i][ulen] = 0;
            }
            upos += ulen + 1;
        }
    }

    pthread_mutex_lock(&p->multi_mu);
    for (uint64_t i = 0; i < count; i++) {
        if (!url_zs[i] || !bufs[i]) continue;
        CURL *c = curl_easy_init();
        if (!c) continue;
        bk8s_configure_tls(p, c);
        curl_easy_setopt(c, CURLOPT_PIPEWAIT, 1L);
        curl_easy_setopt(c, CURLOPT_URL, url_zs[i]);
        curl_easy_setopt(c, CURLOPT_HTTPGET, 1L);
        if (hdrs) curl_easy_setopt(c, CURLOPT_HTTPHEADER, hdrs);
        if (connect_timeout_ms > 0) curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT_MS, (long)connect_timeout_ms);
        if (total_timeout_ms > 0) curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, (long)total_timeout_ms);
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, bk8s_write_cb);
        curl_easy_setopt(c, CURLOPT_WRITEDATA, bufs[i]);
        curl_easy_setopt(c, CURLOPT_PRIVATE, (void *)(uintptr_t)i);
        easies[i] = c;
        curl_multi_add_handle(p->multi, c);
    }

    int still_running = 1;
    while (still_running) {
        CURLMcode mc = curl_multi_perform(p->multi, &still_running);
        if (mc != CURLM_OK) break;
        if (still_running) {
            curl_multi_poll(p->multi, NULL, 0, 100, NULL);
        }
    }

    CURLMsg *msg;
    int msgs_left = 0;
    while ((msg = curl_multi_info_read(p->multi, &msgs_left)) != NULL) {
        if (msg->msg == CURLMSG_DONE) {
            void *priv = NULL;
            curl_easy_getinfo(msg->easy_handle, CURLINFO_PRIVATE, &priv);
            uint64_t idx = (uint64_t)(uintptr_t)priv;
            if (idx < count) {
                if (msg->data.result == CURLE_OK) {
                    long code = 0;
                    curl_easy_getinfo(msg->easy_handle, CURLINFO_RESPONSE_CODE, &code);
                    out_statuses[idx] = (int32_t)code;
                    out_lens[idx] = (uint64_t)bufs[idx]->len;
                    out_oks[idx] = 1;
                } else {
                    bufs[idx]->len = 0;
                    const char *em = curl_easy_strerror(msg->data.result);
                    bk8s_write_cb((char *)em, 1, strlen(em), bufs[idx]);
                    out_statuses[idx] = 0;
                    out_lens[idx] = (uint64_t)bufs[idx]->len;
                    out_oks[idx] = 0;
                }
            }
        }
    }

    for (uint64_t i = 0; i < count; i++) {
        if (easies[i]) {
            curl_multi_remove_handle(p->multi, easies[i]);
            curl_easy_cleanup(easies[i]);
        }
        out_bufs[i] = (uint64_t)(uintptr_t)bufs[i];
        free(url_zs[i]);
    }
    pthread_mutex_unlock(&p->multi_mu);

    if (hdrs) curl_slist_free_all(hdrs);
}
