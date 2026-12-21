#include "image.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Image im;
static float raw[74 * 2100];
static const char *classes[] = {"bird", "cat",      "dog",  "horse", "sheep",
                                "cow",  "elephant", "bear", "zebra", "giraffe"};
typedef struct {
  float l, t, r, b, score;
  int id;
} Box;
static Box boxes[2100];

static float dfl(const float *p, int step) {
  float peak = p[0], sum = 0, total = 0;
  for (int i = 1; i < 16; i++)
    peak = fmaxf(peak, p[i * step]);
  for (int i = 0; i < 16; i++) {
    float e = expf(p[i * step] - peak);
    sum += e;
    total += i * e;
  }
  return total / sum;
}

static int decode(void) {
  int count = 0;
  const float *p = raw;
  for (int stride = 8; stride <= 32; stride *= 2) {
    int n = 320 / stride, step = n * n;
    for (int i = 0; i < step; i++) {
      int id = 0;
      const float *logits = p + 64 * step + i;
      for (int c = 1; c < 10; c++)
        if (logits[c * step] > logits[id * step])
          id = c;
      float score = 1 / (1 + expf(-logits[id * step]));
      if (score < 0.25f)
        continue;
      float x = i % n + 0.5f, y = i / n + 0.5f;
      float dx = (float)im.w / im.rw, dy = (float)im.h / im.rh;
      Box b = {
          fmaxf(0, ((x - dfl(p + i, step)) * stride - im.x) * dx),
          fmaxf(0, ((y - dfl(p + i + 16 * step, step)) * stride - im.y) * dy),
          fminf(im.w,
                ((x + dfl(p + i + 32 * step, step)) * stride - im.x) * dx),
          fminf(im.h,
                ((y + dfl(p + i + 48 * step, step)) * stride - im.y) * dy),
          score,
          id};
      if (b.l < b.r && b.t < b.b)
        boxes[count++] = b;
    }
    p += 74 * step;
  }
  return count;
}

static int compare(const void *a, const void *b) {
  float d = ((const Box *)b)->score - ((const Box *)a)->score;
  return (d > 0) - (d < 0);
}
static float iou(Box a, Box b) {
  float w = fminf(a.r, b.r) - fmaxf(a.l, b.l),
        h = fminf(a.b, b.b) - fmaxf(a.t, b.t);
  if (w <= 0 || h <= 0)
    return 0;
  return w * h /
         ((a.r - a.l) * (a.b - a.t) + (b.r - b.l) * (b.b - b.t) - w * h);
}
static void draw(Box b) {
  int x0 = b.l, y0 = b.t, x1 = ceilf(b.r), y1 = ceilf(b.b);
  for (int y = y0; y < y1; y++)
    for (int x = x0; x < x1; x++)
      if (x < x0 + 3 || x >= x1 - 3 || y < y0 + 3 || y >= y1 - 3)
        memcpy(im.pixels + 3 * (y * im.w + x), "\x00\xff\x88", 3);
}
static FILE *open_file(const char *path, const char *mode) {
  FILE *f = fopen(path, mode);
  if (!f) {
    perror(path);
    exit(1);
  }
  return f;
}
int main(int argc, char **argv) {
  if (argc < 4 || argc > 5) {
    fprintf(stderr,
            "Usage: %s prep|decode|npu IMAGE RGB|HEADS|MODEL [out.ppm]\n",
            argv[0]);
    return 1;
  }
  load(&im, argv[2]);
  if (!strcmp(argv[1], "prep")) {
    FILE *f = open_file(argv[3], "wb");
    return fwrite(im.rgb, sizeof im.rgb, 1, f) != 1 || fclose(f) != 0;
  }
  if (!strcmp(argv[1], "decode")) {
    FILE *f = open_file(argv[3], "rb");
    if (fread(raw, sizeof raw, 1, f) != 1 || fgetc(f) != EOF) {
      fprintf(stderr, "Bad tensor length\n");
      return 1;
    }
    fclose(f);
  }
#ifdef BOARD
  else if (!strcmp(argv[1], "npu")) {
    extern int infer(const char *, unsigned char *, float *);
    if (infer(argv[3], im.rgb, raw))
      return 1;
  }
#endif
  else {
    fprintf(stderr, "Unsupported mode for this build\n");
    return 1;
  }
  for (size_t i = 0; i < sizeof raw / sizeof *raw; i++)
    if (!isfinite(raw[i]))
      return 1;
  int n = decode();
  qsort(boxes, n, sizeof(Box), compare);
  for (int i = 0; i < n; i++) {
    Box a = boxes[i];
    if (!a.score)
      continue;
    printf("%s %.5f %.1f %.1f %.1f %.1f\n", classes[a.id], a.score, a.l, a.t,
           a.r, a.b);
    draw(a);
    for (int j = i + 1; j < n; j++)
      if (a.id == boxes[j].id && iou(a, boxes[j]) > 0.45f)
        boxes[j].score = 0;
  }
  if (argc == 5) {
    FILE *f = open_file(argv[4], "wb");
    fprintf(f, "P6\n%d %d\n255\n", im.w, im.h);
    if (fwrite(im.pixels, 3, (size_t)im.w * im.h, f) != (size_t)im.w * im.h ||
        fclose(f))
      return 1;
  }
  free(im.pixels);
  return 0;
}
