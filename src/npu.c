// RKNN Runtime handles command buffers and submission to the Linux rknpu
// driver.
#include "rknn_api.h"
#include <stdio.h>
#include <string.h>
#define CHECK(expr)                                                            \
  do {                                                                         \
    int status = (expr);                                                       \
    if (status != RKNN_SUCC) {                                                 \
      fprintf(stderr, "%s failed: %d\n", #expr, status);                       \
      goto done;                                                               \
    }                                                                          \
  } while (0)
int infer(const char *path, unsigned char *rgb, float *raw) {
  rknn_context ctx = 0;
  int rc = 1;
  rknn_input_output_num count = {0};
  rknn_input in = {.index = 0,
                   .buf = rgb,
                   .size = 320 * 320 * 3,
                   .type = RKNN_TENSOR_UINT8,
                   .fmt = RKNN_TENSOR_NHWC,
                   .pass_through = 0};
  rknn_output out[3] = {0};
  CHECK(rknn_init(&ctx, (void *)path, 0, 0, NULL));
  CHECK(rknn_query(ctx, RKNN_QUERY_IN_OUT_NUM, &count, sizeof count));
  if (count.n_input != 1 || count.n_output != 3)
    goto incompatible;
  rknn_tensor_attr input = {.index = 0};
  CHECK(rknn_query(ctx, RKNN_QUERY_INPUT_ATTR, &input, sizeof input));
  if (input.n_dims != 4 || input.fmt != RKNN_TENSOR_NHWC ||
      input.type != RKNN_TENSOR_INT16 || input.dims[0] != 1 ||
      input.dims[1] != 320 || input.dims[2] != 320 || input.dims[3] != 3)
    goto incompatible;
  for (int i = 0; i < 3; i++) {
    rknn_tensor_attr a = {.index = i};
    CHECK(rknn_query(ctx, RKNN_QUERY_OUTPUT_ATTR, &a, sizeof a));
    unsigned n = 40u >> i;
    if (a.n_dims != 4 || a.fmt != RKNN_TENSOR_NCHW ||
        a.type != RKNN_TENSOR_INT16 || a.dims[0] != 1 || a.dims[1] != 74 ||
        a.dims[2] != n || a.dims[3] != n)
      goto incompatible;
    out[i] = (rknn_output){.index = i, .want_float = 1};
  }
  CHECK(rknn_inputs_set(ctx, 1, &in));
  CHECK(rknn_run(ctx, NULL));
  CHECK(rknn_outputs_get(ctx, 3, out, NULL));
  int valid = 1;
  for (int i = 0; i < 3; i++) {
    unsigned n = 40u >> i, bytes = n * n * 74 * sizeof(float);
    if (!out[i].buf || out[i].size != bytes) {
      valid = 0;
      break;
    }
    memcpy(raw, out[i].buf, bytes);
    raw += 74 * n * n;
  }
  CHECK(rknn_outputs_release(ctx, 3, out));
  if (valid)
    rc = 0;
  goto done;
incompatible:
  fprintf(stderr,
          "Expected RK3588 INT16 animal model (320 RGB, 3 raw heads)\n");
done:
  if (ctx)
    rknn_destroy(ctx);
  return rc;
}
