#ifndef CVEC_H
#define CVEC_H

#define CVEC_MAGIC 42

typedef struct CVecAcc CVecAcc;

typedef struct {
    double x;
    double y;
} Vec2;

typedef enum {
    CVEC_OK = 0,
    CVEC_ERR = -1
} CVecStatus;

CVecAcc *cvec_acc_new(double scale);
void cvec_acc_free(CVecAcc *acc);
CVecStatus cvec_acc_add(CVecAcc *acc, Vec2 pt);
double cvec_acc_sum(const CVecAcc *acc);
CVecStatus cvec_visit_pair(const Vec2 pair[2], double (*cb)(Vec2, void *), void *ctx);
CVecStatus cvec_eval_pair(Vec2 a, Vec2 b, double (*cb)(Vec2, void *), void *ctx);

#endif
