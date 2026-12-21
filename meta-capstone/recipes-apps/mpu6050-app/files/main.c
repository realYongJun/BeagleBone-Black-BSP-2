#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define DEFAULT_IIO_ROOT "/sys/bus/iio/devices"
#define DEFAULT_INTERVAL_MS 500
#define GRAVITY 9.80665

static volatile sig_atomic_t running = 1;

static void handle_signal(int signo)
{
    (void)signo;
    running = 0;
}

static int attribute_path(char *dst, size_t size,
                          const char *devdir, const char *attribute)
{
    int n = snprintf(dst, size, "%s/%s", devdir, attribute);
    if (n < 0 || (size_t)n >= size) {
        errno = ENAMETOOLONG;
        return -1;
    }
    return 0;
}

static int read_attribute(const char *devdir, const char *attribute,
                          char *buf, size_t size)
{
    char path[PATH_MAX];
    if (attribute_path(path, sizeof(path), devdir, attribute) < 0)
        return -1;

    FILE *fp = fopen(path, "r");
    if (!fp)
        return -1;

    if (!fgets(buf, (int)size, fp)) {
        int saved_errno = ferror(fp) ? errno : EINVAL;
        fclose(fp);
        errno = saved_errno;
        return -1;
    }
    if (fclose(fp) == EOF)
        return -1;
    return 0;
}

static int read_raw(const char *devdir, const char *attribute, int *result)
{
    char buf[64];
    char *end;

    if (read_attribute(devdir, attribute, buf, sizeof(buf)) < 0)
        return -1;

    errno = 0;
    long value = strtol(buf, &end, 10);
    if (errno || end == buf || value < INT_MIN || value > INT_MAX) {
        errno = EINVAL;
        return -1;
    }
    while (*end == ' ' || *end == '\n' || *end == '\t')
        ++end;
    if (*end != '\0') {
        errno = EINVAL;
        return -1;
    }
    *result = (int)value;
    return 0;
}

static int write_setting(const char *devdir, const char *attribute, int value)
{
    char path[PATH_MAX];
    if (attribute_path(path, sizeof(path), devdir, attribute) < 0)
        return -1;

    FILE *fp = fopen(path, "w");
    if (!fp)
        return -1;

    if (fprintf(fp, "%d\n", value) < 0) {
        int saved_errno = errno;
        fclose(fp);
        errno = saved_errno;
        return -1;
    }
    return fclose(fp);
}

static int find_device(const char *root, char *devdir, size_t size)
{
    DIR *dir = opendir(root);
    if (!dir)
        return -1;

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strncmp(entry->d_name, "iio:device", 10) != 0)
            continue;

        int n = snprintf(devdir, size, "%s/%s", root, entry->d_name);
        if (n < 0 || (size_t)n >= size)
            continue;

        char name[64];
        if (read_attribute(devdir, "name", name, sizeof(name)) < 0)
            continue;
        name[strcspn(name, "\r\n")] = '\0';
        if (strcmp(name, "mpu6050") == 0) {
            closedir(dir);
            return 0;
        }
    }
    closedir(dir);
    errno = ENODEV;
    return -1;
}

static int parse_number(const char *s, int minimum, int maximum, int *out)
{
    char *end;
    errno = 0;
    long number = strtol(s, &end, 10);
    if (errno || end == s || *end != '\0' ||
        number < minimum || number > maximum)
        return -1;
    *out = (int)number;
    return 0;
}

static void usage(const char *program)
{
    fprintf(stderr,
        "Usage: %s [-i interval_ms] [-r range_index] [-f dlpf] [-d divider]\n"
        "  -i  Print interval: 10..60000 ms (default: 500)\n"
        "  -r  Set accelerometer range: 0=+/-2g, 1=+/-4g, 2=+/-8g, 3=+/-16g\n"
        "  -f  Set digital low-pass filter register value: 0..7\n"
        "  -d  Set sample-rate divider register value: 0..255\n"
        "  -h  Show this help\n"
        "Note: options -r/-f/-d change hardware via write-only sysfs attributes.\n",
        program);
}

int main(int argc, char **argv)
{
    const int lsb_per_g[] = { 16384, 8192, 4096, 2048 };
    int interval_ms = DEFAULT_INTERVAL_MS;
    int range = 1;  /* Driver initializes MPU6050 to +/-4g. */
    int dlpf = 0, divider = 0;
    int set_range = 0, set_dlpf = 0, set_divider = 0;
    int opt;

    while ((opt = getopt(argc, argv, "i:r:f:d:h")) != -1) {
        switch (opt) {
        case 'i':
            if (parse_number(optarg, 10, 60000, &interval_ms) < 0)
                goto invalid;
            break;
        case 'r':
            if (parse_number(optarg, 0, 3, &range) < 0)
                goto invalid;
            set_range = 1;
            break;
        case 'f':
            if (parse_number(optarg, 0, 7, &dlpf) < 0)
                goto invalid;
            set_dlpf = 1;
            break;
        case 'd':
            if (parse_number(optarg, 0, 255, &divider) < 0)
                goto invalid;
            set_divider = 1;
            break;
        case 'h':
            usage(argv[0]);
            return 0;
        default:
            goto invalid;
        }
    }
    if (optind != argc)
        goto invalid;

    const char *root = getenv("IIO_SYSFS_ROOT");
    if (!root || !*root)
        root = DEFAULT_IIO_ROOT;

    char devdir[PATH_MAX];
    if (find_device(root, devdir, sizeof(devdir)) < 0) {
        fprintf(stderr, "MPU6050 IIO device not found in %s: %s\n",
                root, strerror(errno));
        return 1;
    }

    if ((set_range && write_setting(devdir, "accel_range", range) < 0) ||
        (set_dlpf && write_setting(devdir, "dlpf", dlpf) < 0) ||
        (set_divider && write_setting(devdir, "smplrt_div", divider) < 0)) {
        fprintf(stderr, "Could not change sensor settings: %s\n",
                strerror(errno));
        return 1;
    }

    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    printf("MPU6050: %s\n", devdir);
    printf("Assumed accelerometer range: +/-%dg. Press Ctrl+C to stop.\n",
           2 << range);
    if (!set_range)
        printf("Note: range cannot be read back; assuming the driver's initial setting.\n");

    while (running) {
        int x, y, z;
        if (read_raw(devdir, "in_accel_x_raw", &x) < 0 ||
            read_raw(devdir, "in_accel_y_raw", &y) < 0 ||
            read_raw(devdir, "in_accel_z_raw", &z) < 0) {
            fprintf(stderr, "Failed to read acceleration: %s\n", strerror(errno));
            return 1;
        }

        printf("raw: X=%7d Y=%7d Z=%7d | "
               "m/s^2: X=%8.3f Y=%8.3f Z=%8.3f\n",
               x, y, z,
               x * GRAVITY / lsb_per_g[range],
               y * GRAVITY / lsb_per_g[range],
               z * GRAVITY / lsb_per_g[range]);
        fflush(stdout);

        struct timespec remaining = {
            .tv_sec = interval_ms / 1000,
            .tv_nsec = (long)(interval_ms % 1000) * 1000000L,
        };
        while (running && nanosleep(&remaining, &remaining) < 0) {
            if (errno != EINTR) {
                perror("nanosleep");
                return 1;
            }
        }
    }
    return 0;

invalid:
    usage(argv[0]);
    return 2;
}
