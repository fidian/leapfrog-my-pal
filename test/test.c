/* Tests everything that does not need a real toy. mypal.c is compiled in with
 * ioctl() replaced by a fake device. */
#include <sys/ioctl.h>

static int fake_ioctl(int fd, unsigned long request, void *arg);
#define ioctl fake_ioctl
#include "../mypal.c"
#undef ioctl

#include <stdlib.h>

#define PAGES 15
#define CHECK(expr) do { \
    if (!(expr)) { \
        printf("FAIL %s:%d: %s\n", __func__, __LINE__, #expr); \
        failures += 1; \
    } \
} while (0)

static int failures;
static int calls;
static int fail_errno;      /* ioctl() itself fails */
static int device_error;    /* the device reports a timeout */
static int short_by;        /* bytes missing from each page */
static uint8_t commands[PAGES][16];
static const char *identity;    /* the reply to INQUIRY from byte 8 */

static int fake_ioctl(int fd, unsigned long request, void *arg)
{
    sg_io_hdr_t *hdr = arg;

    (void) fd;
    CHECK(request == SG_IO);
    CHECK(hdr->interface_id == 'S');

    if (hdr->cmdp[0] == 0x12) {
        CHECK(hdr->cmd_len == 6);
        CHECK(hdr->dxfer_direction == SG_DXFER_FROM_DEV);
        CHECK(hdr->cmdp[4] == hdr->dxfer_len);

        if (fail_errno) {
            errno = fail_errno;
            return -1;
        }

        memcpy((uint8_t *) hdr->dxferp + 8, identity, strlen(identity));
        return 0;
    }

    CHECK(hdr->cmd_len == 16);
    CHECK(hdr->dxfer_len == MYPAL_PAGE_SIZE);
    CHECK(hdr->dxfer_direction == SG_DXFER_FROM_DEV);
    CHECK(calls < PAGES);

    if (fail_errno) {
        errno = fail_errno;
        return -1;
    }

    if (calls < PAGES) {
        memcpy(commands[calls], hdr->cmdp, 16);
    }

    calls += 1;

    if (device_error) {
        hdr->host_status = 3;
        hdr->info = SG_INFO_CHECK;
        return 0;
    }

    memset(hdr->dxferp, calls, hdr->dxfer_len - short_by);
    hdr->resid = short_by;
    return 0;
}

static void reset(void)
{
    calls = fail_errno = device_error = short_by = 0;
    memset(commands, 0, sizeof(commands));
}

/* Runs mypal_read_flash() and returns the number of bytes written. */
static size_t read_flash(uint8_t *buffer, size_t size, int *result)
{
    FILE *fp = tmpfile();
    size_t length;

    if (!fp) {
        perror("tmpfile");
        exit(1);
    }

    *result = mypal_read_flash(3, fp);
    rewind(fp);
    length = fread(buffer, 1, size, fp);
    fclose(fp);
    return length;
}

static void test_command_bytes(void)
{
    static const uint8_t expected[16] = {
        0xfd, 0x28, 0x12, 0x34, 0x56, 0x78, 0x06, 0, 0x08, 0, 0, 0, 0, 0, 0x47, 0x50
    };
    uint8_t page[MYPAL_PAGE_SIZE];

    reset();
    CHECK(mypal_command(3, MYPAL_READ, 0x12345678, page) == 0);
    CHECK(memcmp(commands[0], expected, 16) == 0);
}

static void test_read(void)
{
    static uint8_t buffer[(PAGES + 1) * MYPAL_PAGE_SIZE];
    int result;
    int i;

    reset();
    CHECK(read_flash(buffer, sizeof(buffer), &result) == PAGES * MYPAL_PAGE_SIZE);
    CHECK(result == 0);
    CHECK(calls == PAGES);

    for (i = 0; i < PAGES; i += 1) {
        CHECK(commands[i][1] == MYPAL_READ);
        CHECK(commands[i][4] == (i + 1) * 16);
        CHECK(buffer[i * MYPAL_PAGE_SIZE] == i + 1);
        CHECK(buffer[(i + 1) * MYPAL_PAGE_SIZE - 1] == i + 1);
    }

    /* Missing data is reported and never leaks old memory. */
    reset();
    short_by = 96;
    CHECK(read_flash(buffer, sizeof(buffer), &result) == PAGES * MYPAL_PAGE_SIZE);
    CHECK(result == 1);
    CHECK(buffer[MYPAL_PAGE_SIZE + 3999] == 2);
    CHECK(buffer[MYPAL_PAGE_SIZE + 4000] == 0xff);

    reset();
    device_error = 1;
    CHECK(read_flash(buffer, sizeof(buffer), &result) == PAGES * MYPAL_PAGE_SIZE);
    CHECK(result == 1);
    CHECK(buffer[0] == 0xff);

    reset();
    fail_errno = ENOTTY;
    CHECK(read_flash(buffer, sizeof(buffer), &result) == 0);
    CHECK(result == 1);
}

static void test_read_output_error(void)
{
    FILE *fp = fopen("/dev/full", "wb");

    if (!fp) {
        return;
    }

    reset();
    CHECK(mypal_read_flash(3, fp) == 1);
    CHECK(calls == 1);
    fclose(fp);
}

static void test_check_device(void)
{
    reset();
    identity = "LeapfrogMy Pal Scout    1.00";
    CHECK(mypal_check_device(3) == 0);
    identity = "LEAPFROGMY PAL VIOLET   1.00";
    CHECK(mypal_check_device(3) == 0);

    identity = "SanDisk Ultra           1.00";
    CHECK(mypal_check_device(3) == 1);
    identity = "LeapfrogLeapPad         1.00";
    CHECK(mypal_check_device(3) == 1);
    identity = "\x1b[2J";
    CHECK(mypal_check_device(3) == 1);
    identity = "";
    CHECK(mypal_check_device(3) == 1);

    fail_errno = ENOTTY;
    CHECK(mypal_check_device(3) == 1);
    CHECK(calls == 0);
}

static void test_wipe(void)
{
    int i;

    /* Timeouts are normal and must not stop the wipe. */
    reset();
    device_error = 1;
    CHECK(mypal_wipe_flash(3) == 0);
    CHECK(calls == PAGES);

    for (i = 0; i < PAGES; i += 1) {
        CHECK(commands[i][1] == MYPAL_WIPE);
        CHECK(commands[i][4] == (i + 1) * 16);
    }

    reset();
    fail_errno = ENODEV;
    CHECK(mypal_wipe_flash(3) == 1);
}

int main(void)
{
    test_command_bytes();
    test_read();
    test_read_output_error();
    test_check_device();
    test_wipe();
    printf("%s\n", failures ? "Tests failed" : "All tests pass");
    return failures != 0;
}
