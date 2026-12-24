/* Copyright (C) 2026 VLC authors and VideoLAN. LGPL version 2.1 or later.
 *
 * Playlists with media not shown (modules/misc/medialibrary/playlist_rows.h):
 * whatever is removed, moved or inserted by row, the rows shown end up as if
 * the playlist held nothing else, and no media not shown is lost.
 *   g++ -std=c++17 -O1 -Wall -Wextra -I. extras/juxtopposed/playlist-rows.cpp -o playlist-rows && ./playlist-rows
 */
#include "modules/misc/medialibrary/playlist_rows.h"

#include <cstdio>

using namespace redesign_playlist;
using List = std::vector<int>;

static int checks = 0;
static int failures = 0;
#define CHECK(condition) do { ++checks; if (!(condition)) { \
    std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); ++failures; } } while (0)

// what the library does, by position
static void removeAt(List& list, uint32_t position, uint32_t count)
{
    list.erase(list.begin() + position, list.begin() + position + count);
}

static void insertAt(List& list, uint32_t position, const List& items)
{
    list.insert(list.begin() + std::min<size_t>(position, list.size()), items.begin(), items.end());
}

static void moveTo(List& list, uint32_t from, uint32_t to, uint32_t count)
{
    if (from <= to && to + 1 <= from + count)
        return;
    const List items(list.begin() + from, list.begin() + from + count);
    removeAt(list, from, count);
    insertAt(list, to < from ? to : to - (count - 1), items);
}

// negative: not shown
static List shown(const List& list, bool visible = true)
{
    List out;
    for (int item : list)
        if ((item > 0) == visible)
            out.push_back(item);
    return out;
}

static Rows rowsOf(const List& list)
{
    Rows rows;
    for (int item : list)
    {
        if (item > 0)
            rows.positions.push_back(rows.total);
        ++rows.total;
    }
    return rows;
}

int main()
{
    // M (-1) is before A (1): removing A must not take out M
    {
        List list{ -1, 1, 2 };
        for (const Range& range : rangesOf(rowsOf(list), 0, 1))
            removeAt(list, range.first, range.count);
        CHECK((list == List{ -1, 2 }));
    }

    // nothing hidden: one call, with the values given
    {
        const Rows rows = rowsOf({ 1, 2, 3, 4, 5 });
        const auto moves = movesOf(rows, 1, 3, 2);
        CHECK(moves.size() == 1 && moves[0].from == 1 && moves[0].to == 3 && moves[0].count == 2);
        CHECK(rangesOf(rows, 1, 3).size() == 1);
        CHECK(insertPosition(rows, 9) == 5);
    }

    // every playlist of 6 media, whichever are hidden
    for (unsigned hidden = 0; hidden < 64; ++hidden)
    {
        List list;
        for (int i = 0; i < 6; ++i)
            list.push_back(hidden & (1u << i) ? -(i + 1) : i + 1);
        const Rows rows = rowsOf(list);
        const List visible = shown(list);
        const uint32_t size = visible.size();

        for (uint32_t row = 0; row <= size + 1; ++row)
        {
            List real = list, expected = visible;
            insertAt(real, insertPosition(rows, row), { 8, 9 });
            insertAt(expected, row, { 8, 9 });
            CHECK(shown(real) == expected);
        }

        for (uint32_t from = 0; from < size; ++from)
        {
            for (uint32_t count = 1; from + count <= size; ++count)
            {
                List real = list, expected = visible;
                const auto ranges = rangesOf(rows, from, count);
                for (auto range = ranges.rbegin(); range != ranges.rend(); ++range)
                    removeAt(real, range->first, range->count);
                removeAt(expected, from, count);
                CHECK(shown(real) == expected);
                CHECK(shown(real, false) == shown(list, false));

                for (uint32_t to = 0; to <= size + 1; ++to)
                {
                    real = list;
                    expected = visible;
                    for (const Move& move : movesOf(rows, from, to, count))
                        moveTo(real, move.from, move.to, move.count);
                    moveTo(expected, from, to, count);
                    CHECK(shown(real) == expected);
                    CHECK(shown(real, false) == shown(list, false));
                }
            }
        }
    }

    std::printf("playlist rows: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
