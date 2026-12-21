#pragma once
typedef struct {
  int w, h, x, y, rw, rh;
  unsigned char *pixels;
  unsigned char rgb[320 * 320 * 3];
} Image;
void load(Image *img, const char *path);
