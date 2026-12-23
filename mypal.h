/* Talks to a LeapFrog My Pal through the Linux SCSI generic (SG_IO) ioctl. */
#ifndef MYPAL_H
#define MYPAL_H

#include <stdint.h>
#include <stdio.h>

#define MYPAL_READ 0x28
#define MYPAL_WIPE 0x20
#define MYPAL_PAGE_SIZE 4096
#define MYPAL_FIRST_ADDR 0x01000
#define MYPAL_END_ADDR 0x10000

/* Open a device. "flags" is O_RDONLY or O_WRONLY. Never creates or truncates a
 * file. Returns a file descriptor, or -1 after writing a message to stderr. */
int mypal_open(const char *path, int flags);

/* Ask the device who made it. Returns 0 for a My Pal, or 1 after writing a
 * message to stderr. This is a standard command that every SCSI device knows. */
int mypal_check_device(int fd);

/* Run one flash command on one page. "page" is always completely filled.
 * Returns 0 for success, 1 if the device reported a problem or sent too little
 * data, -1 if the request could not be sent (see errno). */
int mypal_command(int fd, uint8_t operation, uint32_t addr, uint8_t page[MYPAL_PAGE_SIZE]);

/* Copy the flash to "out", or wipe it. Progress and problems go to stderr.
 * Both return 0 for success and 1 for failure. */
int mypal_read_flash(int fd, FILE *out);
int mypal_wipe_flash(int fd);

#endif
