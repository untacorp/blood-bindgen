/* Auto-generated C wrapper shims by blood-bindgen. Do not edit by hand. */
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
#include <stddef.h>
#include <stdint.h>
#include <curl/curl.h>

#ifdef __cplusplus
extern "C" {
#endif

CURLcode blood_wrap_curl_easy_setopt_long(CURL *_bw_arg0, CURLoption _bw_arg1, long _bw_arg2) {
    return curl_easy_setopt(_bw_arg0, _bw_arg1, _bw_arg2);
}

CURLcode blood_wrap_curl_easy_setopt_cstr(CURL *_bw_arg0, CURLoption _bw_arg1, const char * _bw_arg2) {
    return curl_easy_setopt(_bw_arg0, _bw_arg1, _bw_arg2);
}

#ifdef __cplusplus
}
#endif

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
