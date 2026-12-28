#pragma once
#include <stdint.h>

#ifdef __cplusplus
namespace ring_internal {
class SecretAccum {
public:
    explicit SecretAccum(int64_t scale) : scale_(scale) {}
    int64_t eval(int32_t a, int32_t b) const {
        return static_cast<int64_t>(a + b) * scale_;
    }
private:
    int64_t scale_;
};
}
extern "C" {
#endif

#define RING_API_VERSION 3

typedef enum {
    RING_OK = 0,
    RING_ERR_BAD_SIZE = -1
} RingStatus;

typedef struct {
    uint32_t count;
    int64_t scaled_sum;
} RingSummary;

typedef struct RingCtx RingCtx;

RingCtx *ring_create(int64_t scale);
void ring_destroy(RingCtx *ctx);
RingStatus ring_compute(const RingCtx *ctx, const int32_t *values, uint32_t len, RingSummary *out);

#ifdef __cplusplus
}
#endif
