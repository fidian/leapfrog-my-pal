#include "mypal.h"

#include <fcntl.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    int fd;
    int result;

    if (argc != 2) {
        fprintf(stderr, "Specify a device to read, such as /dev/sg2\n");
        return 1;
    }

    fd = mypal_open(argv[1], O_RDONLY);

    if (fd < 0) {
        return 1;
    }

    result = mypal_read_flash(fd, stdout);
    close(fd);
    return result;
}
