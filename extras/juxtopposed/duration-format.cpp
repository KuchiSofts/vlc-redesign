/*
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
// The durations the lists show (VLCTick::formatLong and formatShort), around
// the places where a rounding carries: the second, the minute and the hour.
// A duration from 59 min 59.5 s to the hour was shown as "0 sec" / "00:00".
#include "modules/gui/qt/util/vlctick.hpp"

#include <cstdio>

static int failed = 0;

static void same(const QString &got, const char *wanted, long long ms, const char *what)
{
    if (got == QLatin1String(wanted))
        return;
    ++failed;
    std::printf("FAIL %lld ms, %s: \"%s\", wanted \"%s\"\n", ms, what, qPrintable(got), wanted);
}

int main()
{
    static const struct {
        long long ms;
        const char *longText;
        const char *shortText;
    } cases[] = {
        { 0,        "0 ms",        "0ms"   },
        { 999,      "999 ms",      "999ms" },
        { 1000,     "1 sec",       "00:01" },
        { 1499,     "1 sec",       "00:01" },
        { 1500,     "2 sec",       "00:02" },
        { 59499,    "59 sec",      "00:59" },
        { 59500,    "1 min 0 s",   "01:00" },
        { 3599499,  "59 min 59 s", "59:59" },
        { 3599500,  "1 h 0 min",   "1h00"  },
        { 3599999,  "1 h 0 min",   "1h00"  },
        { 3600000,  "1 h 0 min",   "1h00"  },
        { 3629999,  "1 h 0 min",   "1h00"  },
        { 3630000,  "1 h 1 min",   "1h01"  },
        { 7199500,  "2 h 0 min",   "2h00"  },
        { 86399500, "24 h 0 min",  "24h00" },
    };
    for (const auto &c : cases)
    {
        const VLCDuration duration = VLCDuration::fromMS(c.ms);
        same(duration.formatLong(), c.longText, c.ms, "long");
        same(duration.formatShort(), c.shortText, c.ms, "short");
    }
    // under a second without the flag: seconds, as before
    same(VLCDuration::fromMS(999).formatLong(0), "1 sec", 999, "long, no ms");
    same(VLCDuration::fromMS(999).formatShort(0), "00:01", 999, "short, no ms");
    same(VLCDuration::fromMS(499).formatShort(0), "00:00", 499, "short, no ms");
    // none
    same(VLCDuration().formatLong(), "--:--", -1, "long, no duration");
    same(VLCDuration().formatShort(), "--:--", -1, "short, no duration");

    // one duration less another (it gave their sum)
    const VLCDuration left = VLCDuration::fromMS(5000) - VLCDuration::fromMS(2000);
    if (left.toMilliseconds() != 3000)
    {
        ++failed;
        std::printf("FAIL 5000 ms - 2000 ms: %d ms\n", left.toMilliseconds());
    }

    std::printf("durations: %d failed\n", failed);
    return failed ? 1 : 0;
}
