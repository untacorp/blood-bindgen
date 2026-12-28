#include "c_vec.h"
#include <stdlib.h>

struct CVecAcc {
    double scale;
    double total;
};

CVecAcc *cvec_acc_new(double scale) {
    CVecAcc *acc = (CVecAcc *)malloc(sizeof(CVecAcc));
    if (!acc) return NULL;
    acc->scale = scale;
    acc->total = 0.0;
    return acc;
}

void cvec_acc_free(CVecAcc *acc) {
    free(acc);
}

CVecStatus cvec_acc_add(CVecAcc *acc, Vec2 pt) {
    if (!acc) return CVEC_ERR;
    acc->total += (pt.x + pt.y) * acc->scale;
    return CVEC_OK;
}

double cvec_acc_sum(const CVecAcc *acc) {
    return acc ? acc->total : 0.0;
}

CVecStatus cvec_visit_pair(const Vec2 pair[2], double (*cb)(Vec2, void *), void *ctx) {
    if (!pair || !cb) return CVEC_ERR;
    double s = cb(pair[0], ctx) + cb(pair[1], ctx);
    return s > 0.0 ? CVEC_OK : CVEC_ERR;
}

CVecStatus cvec_eval_pair(Vec2 a, Vec2 b, double (*cb)(Vec2, void *), void *ctx) {
    if (!cb) return CVEC_ERR;
    double s = cb(a, ctx) + cb(b, ctx);
    return s > 0.0 ? CVEC_OK : CVEC_ERR;
}
