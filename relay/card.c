/* Map the card host's menu and actions onto the bridge's Q2SPOT/1 browse operations. */
#include "relay.h"

#define HEADER "Q2SPOT/1\n"
#define ROW(kind, op, title) kind "\t" op "\t" title "\t\t\t\n"
#define RESTART "Saved. Stop and reopen Soloify to apply now."

static const int delays[] = { 0, 1000, 2000, 4000, 6000 };
static const int qualities[] = { 0, 96, 128, 160 };

static int choice(char *out, int cap, const char *op, const char *title, int value, int selected) {
    return snprintf(out, cap, "action\t%s\t%s\t%s\t%d\t\n",
                    op, title, selected ? "Selected" : "", value);
}

static void setting_label(char *out, int cap, int delay, int value) {
    if (!value) snprintf(out, cap, "%s", delay ? "Automatic" : "Bridge default");
    else if (delay && value % 1000)
        snprintf(out, cap, "%d.%03d s", value / 1000, value % 1000);
    else snprintf(out, cap, delay ? "%d s" : "%d kbit/s", delay ? value / 1000 : value);
}

int card_request(const char *id, const char *op, const char *args, char *out, int cap) {
    int delay = !strcmp(op, "delay") || !strcmp(op, "setdelay");
    const char *file = delay ? ".delay" : ".quality";
    if (!strcmp(op, "menu"))
        return snprintf(out, cap, HEADER "%s\tok\t\t\n"
                        ROW("list", "account", "Account")
                        ROW("list", "configuration", "Configuration")
                        ROW("nowplaying", "", "Now Playing")
                        ROW("list", "playlists", "Playlists")
                        ROW("list", "liked", "Liked Songs")
                        ROW("list", "albums", "Saved Albums")
                        ROW("list", "artists", "Followed Artists")
                        ROW("search", "", "Search")
                        ROW("list", "queue", "Queue")
                        ROW("list", "settings", "Playback Settings")
                        ROW("action", "stop", "Stop Soloify"), id);
    if (!strcmp(op, "search")) {
        int n = snprintf(out, cap, HEADER "%s\tok\t\t\n"
                         "list\tsearchtracks\tTracks\t\t%s\t\n"
                         "list\tsearchalbums\tAlbums\t\t%s\t\n"
                         "list\tsearchartists\tArtists\t\t%s\t\n"
                         "list\tsearchplaylists\tPlaylists\t\t%s\t\n",
                         id, args, args, args, args);
        return n < cap ? n : 0;
    }
    if (!strcmp(op, "configuration")) {
        char d[32], q[32];
        setting_label(d, sizeof d, 1, remote_setting("remote", ".delay"));
        setting_label(q, sizeof q, 0, remote_setting("remote", ".quality"));
        return snprintf(out, cap, HEADER "%s\tok\t\t\n"
                        "list\tdelay\tDelay\t%s\t\t\n"
                        "list\tquality\tQuality\t%s\t\t\n"
                        "info\t\tChanges apply on reconnect\tStop and reopen Soloify to apply now\t\t\n",
                        id, d, q);
    }
    if (!strcmp(op, "stop")) return snprintf(out, cap, HEADER "%s\tok\t\t\n", id);

    if (!delay && strcmp(op, "quality") && strcmp(op, "setquality")) return 0;
    const int *values = delay ? delays : qualities;
    unsigned count = delay ? sizeof delays / sizeof *delays : sizeof qualities / sizeof *qualities;
    if (!strncmp(op, "set", 3)) {
        char *end;
        long value = strtol(args, &end, 10);
        for (unsigned i = 0; i < count; ++i) {
            if (end != args && !*end && value == values[i]) {
                char data[16];
                int n = snprintf(data, sizeof data, "%d\n", values[i]);
                return card_write(file, data, n)
                    ? snprintf(out, cap, HEADER "%s\tok\t" RESTART "\t\n", id)
                    : snprintf(out, cap, HEADER "%s\terror\tCouldn't save setting\t\n", id);
            }
        }
        return snprintf(out, cap, HEADER "%s\tbad\tInvalid setting\t\n", id);
    }
    int saved = remote_setting("remote", file), shown = 0;
    const char *set = delay ? "setdelay" : "setquality";
    int n = snprintf(out, cap, HEADER "%s\tok\trefresh\t\n", id);
    for (unsigned i = 0; i < count; ++i) {
        char title[32];
        setting_label(title, sizeof title, delay, values[i]);
        shown |= saved == values[i];
        n += choice(out + n, cap - n, set, title, values[i], saved == values[i]);
    }
    if (delay && !shown && saved >= 200 && saved <= 20000) {
        char title[32];
        setting_label(title, sizeof title, 1, saved);
        n += snprintf(out + n, cap - n, "info\t\t%s\tSelected\t\t\n", title);
    }
    return n;
}

/* Compound track contexts use a delimiter outside Spotify's URI and index syntax. */
int card_forward(const char *id, const char *op, const char *args, char *out, int cap) {
    if (!strcmp(op, "searchtracks") || !strcmp(op, "searchalbums") ||
        !strcmp(op, "searchartists") || !strcmp(op, "searchplaylists"))
        return snprintf(out, cap, HEADER "%s\tsearch\t%s\t%s\n", id, op + 6, args);
    if (!strcmp(op, "play") || !strcmp(op, "skip") || !strcmp(op, "enqueue")) {
        char track[512];
        if (strlen(args) >= sizeof track) return 0;
        snprintf(track, sizeof track, "%s", args);
        char *context = strstr(track, "%7C");
        if (!context) context = strstr(track, "%7c");
        int sep = context ? 3 : 1;
        if (!context) context = strchr(track, '|');
        if (context) {
            *context = 0;
            context += sep;
        }
        if (!strcmp(op, "enqueue") || !context)
            return snprintf(out, cap, HEADER "%s\t%s\t%s\n", id, op, track);
        char *position = strchr(context, '|');
        int width = 1;
        if (!position) {
            position = strstr(context, "%7C");
            if (!position) position = strstr(context, "%7c");
            width = 3;
        }
        if (!position) return 0;
        *position = 0;
        position += width;
        if (!strcmp(op, "skip"))
            return snprintf(out, cap, HEADER "%s\tskip\t%s\t%s\n", id, position, track);
        return snprintf(out, cap, HEADER "%s\tplay\t%s\t%s\t%s\n", id, context, position, track);
    }
    return snprintf(out, cap, HEADER "%s\t%s%s%s\n", id, op, *args ? "\t" : "", args);
}

int card_response(const char *op, const char *raw, int size, char *out, int cap) {
    const char *end = raw + size;
    const char *line = memchr(raw + 9, '\n', size - 9);
    if (!line) return 0;
    int n = line + 1 - raw;
    memcpy(out, raw, n);
    for (++line; line < end;) {
        const char *nl = memchr(line, '\n', end - line);
        if (!nl) return 0;
        char row[2048];
        if (nl - line >= (int)sizeof row) return 0;
        memcpy(row, line, nl - line);
        row[nl - line] = 0;
        char *field[6] = { row };
        for (int i = 1; i < 6; ++i) {
            char *tab = strchr(field[i - 1], '\t');
            if (!tab) return 0;
            *tab = 0;
            field[i] = tab + 1;
        }
        const char *kind = field[0], *uri = field[1], *title = field[2], *detail = field[3];
        if (!strcmp(kind, "track")) {
            const char *action = !strcmp(op, "queue") ? "skip" : "play";
            if (field[5][0])
                n += snprintf(out + n, cap - n, "action\t%s\t%s\t%s\t%s|%s|%s\tenqueue\n",
                              action, title, detail, uri, field[4], field[5]);
            else
                n += snprintf(out + n, cap - n, "action\tplay\t%s\t%s\t%s\tenqueue\n",
                              title, detail, uri);
        } else if (!strcmp(kind, "playlist") || !strcmp(kind, "artist") || !strcmp(kind, "album")) {
            n += snprintf(out + n, cap - n, "list\t%s\t%s\t%s\t%s\t\n", kind, title, detail, uri);
        } else if (!strcmp(kind, "setting") && !strcmp(uri, "shuffle")) {
            const char *next = !strcmp(title, "on") ? "off" : "on";
            n += snprintf(out + n, cap - n, "action\tshuffle\tShuffle\t%s\t%s\t\n", title, next);
        } else if (!strcmp(kind, "setting") && !strcmp(uri, "repeat")) {
            const char *next = !strcmp(title, "off") ? "context" : !strcmp(title, "context") ? "track" : "off";
            n += snprintf(out + n, cap - n, "action\trepeat\tRepeat\t%s\t%s\t\n", title, next);
        } else {
            n += snprintf(out + n, cap - n, "info\t\t%s\t%s\t\t\n", title, detail);
        }
        if (n >= cap) return 0;
        line = nl + 1;
    }
    return n;
}
