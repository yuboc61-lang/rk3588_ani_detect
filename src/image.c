#include "image.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#include "stb_image.h"
#include <math.h>
void load(Image *im, const char *path) {
  im->pixels = stbi_load(path, &im->w, &im->h, NULL, 3);
  if (!im->pixels) {
    fprintf(stderr, "Cannot read %s\n", path);
    exit(1);
  }
  double scale = fmin(320.0 / im->w, 320.0 / im->h);
  im->rw = fmax(1, round(im->w * scale));
  im->rh = fmax(1, round(im->h * scale));
  im->x = (320 - im->rw) / 2;
  im->y = (320 - im->rh) / 2;
  memset(im->rgb, 114, sizeof im->rgb);
  for (int y = 0; y < im->rh; y++)
    for (int x = 0; x < im->rw; x++) {
      int sx = (x + 0.5) * im->w / im->rw, sy = (y + 0.5) * im->h / im->rh;
      memcpy(im->rgb + 3 * ((y + im->y) * 320 + x + im->x),
             im->pixels + 3 * (sy * im->w + sx), 3);
    }
}
