// Optional driver diagnostic, independent of model execution.
#include "rknpu_ioctl.h"
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>
int main(int argc, char **argv) {
  if (argc != 2) {
    fprintf(stderr, "Usage: probe /dev/dri/renderD... OR /dev/rknpu\n");
    return 1;
  }
  int fd = open(argv[1], O_RDWR);
  if (fd < 0) {
    perror(argv[1]);
    return 1;
  }
  struct rknpu_action a = {.flags = RKNPU_GET_DRV_VERSION};
  int rc = ioctl(fd, DRM_IOCTL_RKNPU_ACTION, &a);
  if (rc < 0)
    rc = ioctl(fd, IOCTL_RKNPU_ACTION, &a);
  if (rc < 0)
    perror("RKNPU_GET_DRV_VERSION");
  else
    printf("rknpu %u.%u.%u\n", RKNPU_GET_DRV_VERSION_MAJOR(a.value),
           RKNPU_GET_DRV_VERSION_MINOR(a.value),
           RKNPU_GET_DRV_VERSION_PATCHLEVEL(a.value));
  close(fd);
  return rc < 0;
}
