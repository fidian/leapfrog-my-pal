#include "mypal.h"

#include <fcntl.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    int fd;
    int result;

    if (argc != 2) {
        fprintf(stderr, "Specify a device to wipe, such as /dev/sg2\n");
        return 1;
    }

    fd = mypal_open(argv[1], O_WRONLY);

    if (fd < 0) {
        return 1;
    }

    result = mypal_wipe_flash(fd);
    close(fd);
    return result;
}
