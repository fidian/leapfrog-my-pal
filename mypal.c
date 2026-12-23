/* Immense gratitude to Robert Copeland
 * https://bobcopeland.com/blog/2011/07/my-pal-scsi/
 */
#include "mypal.h"

#include <errno.h>
#include <fcntl.h>
#include <scsi/sg.h>
#include <string.h>
#include <strings.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <unistd.h>

int mypal_open(const char *path, int flags)
{
    struct stat info;
    int fd = open(path, flags | O_CLOEXEC);

    if (fd < 0) {
        fprintf(stderr, "Error opening %s: %s\n", path, strerror(errno));
        return -1;
    }

    if (fstat(fd, &info) != 0 || !(S_ISCHR(info.st_mode) || S_ISBLK(info.st_mode))) {
        fprintf(stderr, "Not a device: %s\n", path);
        close(fd);
        return -1;
    }

    return fd;
}

int mypal_check_device(int fd)
{
    uint8_t cmdblk[] = { 0x12, 0, 0, 0, 36, 0 };    /* INQUIRY */
    uint8_t reply[36] = { 0 };
    uint8_t sense_buffer[32] = { 0 };
    char name[26];
    size_t i;

    sg_io_hdr_t io_hdr = {
        .interface_id = 'S',
        .cmd_len = sizeof(cmdblk),
        .mx_sb_len = sizeof(sense_buffer),
        .dxfer_direction = SG_DXFER_FROM_DEV,
        .dxfer_len = sizeof(reply),
        .dxferp = reply,
        .cmdp = cmdblk,
        .sbp = sense_buffer,
        .timeout = 20000
    };

    if (ioctl(fd, SG_IO, &io_hdr) < 0) {
        fprintf(stderr, "Unable to ask what the device is: %s\n", strerror(errno));
        return 1;
    }

    /* 8 bytes for the vendor and 16 for the product, padded with spaces. */
    snprintf(name, sizeof(name), "%.8s %.16s", (char *) reply + 8, (char *) reply + 16);

    if (strncasecmp(name, "Leapfrog My Pal", 15) == 0) {
        return 0;
    }

    for (i = 0; name[i]; i += 1) {
        if (name[i] < ' ' || name[i] > '~') {
            name[i] = '?';
        }
    }

    fprintf(stderr, "This is not a My Pal. The device says it is \"%s\".\n", name);
    return 1;
}

int mypal_command(int fd, uint8_t operation, uint32_t addr, uint8_t page[MYPAL_PAGE_SIZE])
{
    uint8_t cmdblk[] = {
        0xfd,               /* access flash */
        operation,
        (addr >> 24) & 0xff,
        (addr >> 16) & 0xff,
        (addr >> 8) & 0xff,
        addr & 0xff,
        0x06, 0, 0x08, 0,   /* no idea what the rest is */
        0, 0, 0, 0,
        0x47, 0x50
    };
    uint8_t sense_buffer[32] = { 0 };

    /* The wipe also asks for data from the device. That is probably why each
     * page is slow, but it is the only sequence known to work on a real toy. */
    sg_io_hdr_t io_hdr = {
        .interface_id = 'S',
        .cmd_len = sizeof(cmdblk),
        .mx_sb_len = sizeof(sense_buffer),
        .dxfer_direction = SG_DXFER_FROM_DEV,
        .dxfer_len = MYPAL_PAGE_SIZE,
        .dxferp = page,
        .cmdp = cmdblk,
        .sbp = sense_buffer,
        .timeout = 20000
    };

    /* Pages that can't be read look like empty flash. */
    memset(page, 0xff, MYPAL_PAGE_SIZE);

    if (ioctl(fd, SG_IO, &io_hdr) < 0) {
        return -1;
    }

    if ((io_hdr.info & SG_INFO_OK_MASK) != SG_INFO_OK || io_hdr.resid > 0) {
        return 1;
    }

    return 0;
}

int mypal_read_flash(int fd, FILE *out)
{
    uint8_t page[MYPAL_PAGE_SIZE];
    uint32_t addr;
    int failed = 0;

    for (addr = MYPAL_FIRST_ADDR; addr < MYPAL_END_ADDR; addr += MYPAL_PAGE_SIZE) {
        int result;

        fprintf(stderr, "Reading address 0x%04x\r", (unsigned int) addr);
        result = mypal_command(fd, MYPAL_READ, addr, page);

        if (result < 0) {
            fprintf(stderr, "\nUnable to send command: %s\n", strerror(errno));
            return 1;
        }

        if (result > 0) {
            fprintf(stderr, "\nProblem reading address 0x%04x\n", (unsigned int) addr);
            failed = 1;
        }

        if (fwrite(page, sizeof(page), 1, out) != 1 || fflush(out) != 0) {
            fprintf(stderr, "\nError writing output: %s\n", strerror(errno));
            return 1;
        }
    }

    fprintf(stderr, "\n%s\n", failed ? "Finished with problems" : "Done");
    return failed;
}

int mypal_wipe_flash(int fd)
{
    uint8_t page[MYPAL_PAGE_SIZE];
    uint32_t addr;
    int warnings = 0;

    for (addr = MYPAL_FIRST_ADDR; addr < MYPAL_END_ADDR; addr += MYPAL_PAGE_SIZE) {
        int result;

        fprintf(stderr, "Wiping address 0x%04x\r", (unsigned int) addr);
        result = mypal_command(fd, MYPAL_WIPE, addr, page);

        if (result < 0) {
            fprintf(stderr, "\nUnable to send command: %s\n", strerror(errno));
            return 1;
        }

        /* Expected: the toy seems to wipe the page and then let the request
         * time out, so this can't be treated as a failure. */
        warnings += result;
    }

    fprintf(stderr, "\nDone\n");

    if (warnings) {
        fprintf(stderr, "%d pages did not confirm the wipe, which is normal. "
            "Check the result with read_flash.\n", warnings);
    }

    return 0;
}
