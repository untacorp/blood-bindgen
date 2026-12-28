#include "ring.hpp"
#include <stdlib.h>

struct RingCtx {
    ring_internal::SecretAccum acc;
};

extern "C" RingCtx *ring_create(int64_t scale) {
    RingCtx *ctx = static_cast<RingCtx *>(malloc(sizeof(RingCtx)));
    if (ctx) {
        ctx->acc = ring_internal::SecretAccum(scale);
    }
    return ctx;
}

extern "C" void ring_destroy(RingCtx *ctx) {
    free(ctx);
}

extern "C" RingStatus ring_compute(
    const RingCtx *ctx,
    const int32_t *values,
    uint32_t len,
    RingSummary *out
) {
    if (!ctx || !values || !out || len == 0) {
        return RING_ERR_BAD_SIZE;
    }
    int64_t total = 0;
    for (uint32_t i = 0; i + 1 < len; i += 2) {
        total += ctx->acc.eval(values[i], values[i + 1]);
    }
    if ((len & 1u) != 0) {
        total += ctx->acc.eval(values[len - 1], 0);
    }
    out->count = len;
    out->scaled_sum = total;
    return RING_OK;
}
