#include "mypal.h"

#include <fcntl.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    int fd;
    int result;
    int force = argc == 3 && strcmp(argv[1], "--force") == 0;

    if (argc != 2 + force || (!force && argv[1][0] == '-')) {
        fprintf(stderr, "Usage: %s [--force] DEVICE\n"
            "Specify a device to wipe, such as /dev/sg2\n"
            "    --force  Wipe it even if it does not say that it is a My Pal\n",
            argc ? argv[0] : "wipe_flash");
        return 1;
    }

    fd = mypal_open(argv[argc - 1], O_WRONLY);

    if (fd < 0) {
        return 1;
    }

    if (!force && mypal_check_device(fd) != 0) {
        fprintf(stderr, "Nothing was wiped. If you are sure, use --force.\n");
        close(fd);
        return 1;
    }

    result = mypal_wipe_flash(fd);
    close(fd);
    return result;
}
