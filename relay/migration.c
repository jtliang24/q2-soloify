/* Import data left by the legacy Spotify-slot relay. The old slot belongs to Spotify. */
#include "relay.h"

#define SLOT "../.spotify/"
#define IMPORTED ".legacy-imported"

int card_write(const char *file, const void *data, int length) {
    char temp[96];
    snprintf(temp, sizeof temp, "%s.new", file);
    int fd = open(temp, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) return 0;
    int offset = 0;
    while (offset < length) {
        int n = write(fd, (const char *)data + offset, length - offset);
        if (n < 0 && relay_errno == EINTR) continue;
        if (n <= 0) break;
        offset += n;
    }
    int ok = offset == length && !fsync(fd);
    if (close(fd)) ok = 0;
    if (ok && !rename(temp, file)) return 1;
    unlink(temp);
    return 0;
}

/* SOLOIFY_PARENT is present in the old relay's executable and absent from librespot. */
static int legacy_relay(void) {
    static const char marker[] = "SOLOIFY_PARENT";
    char buf[4096 + sizeof marker];
    int fd = open(SLOT "librespot", O_RDONLY);
    if (fd < 0) return relay_errno == ENOENT ? 0 : -1;
    int n = read(fd, buf, 4), keep = 0, found = 0;
    if (n == 4 && !memcmp(buf, "\177ELF", 4)) {
        while ((n = read(fd, buf + keep, 4096)) > 0) {
            int total = keep + n;
            for (int i = 0; i + (int)sizeof marker <= total; ++i)
                if (!memcmp(buf + i, marker, sizeof marker)) found = 1;
            keep = total < (int)sizeof marker - 1 ? total : (int)sizeof marker - 1;
            memmove(buf, buf + total - keep, keep);
            if (found) break;
        }
    }
    close(fd);
    return n < 0 ? -1 : found;
}

int card_migrate(void) {
    if (!access(IMPORTED, 0)) return 1;
    int legacy = legacy_relay();
    if (legacy < 0) return 0;
    if (!legacy) return 1;

    struct endpoint endpoint;
    if (access("remote", 0) && remote_load(SLOT "remote", &endpoint, 1) > 0) {
        char data[4096];
        int fd = open(SLOT "remote", O_RDONLY);
        if (fd < 0) return 0;
        int n = read(fd, data, sizeof data);
        close(fd);
        if (n <= 0 || n == sizeof data || !card_write("remote", data, n)) return 0;
    }
    const char *files[] = { ".delay", ".quality" };
    for (unsigned i = 0; i < sizeof files / sizeof *files; ++i) {
        if (!access(files[i], 0)) continue;
        int value = remote_setting(SLOT "remote", files[i]);
        if (i ? value != 96 && value != 128 && value != 160 : value < 200 || value > 20000)
            continue;
        char text[16];
        int n = snprintf(text, sizeof text, "%d\n", value);
        if (!card_write(files[i], text, n)) return 0;
    }
    return card_write(IMPORTED, "1\n", 2);
}
