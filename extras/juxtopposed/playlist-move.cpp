/* Copyright (C) 2026 VLC authors and VideoLAN. LGPL version 2.1 or later.
 *
 * Rows of a playlist dragged to another place (MLPlaylistModel::move(),
 * modules/gui/qt/medialibrary/mlplaylistmodel.cpp): the chosen rows end up
 * together before the row they were dropped on, in the order they had.
 *
 * Run by extras/juxtopposed/ci/unit-tests.sh, which cuts out of the model the
 * struct of the ranges (playlist-move-ranges.h) and the lines that split the
 * chosen rows into the ranges over the target, the ranges under it and the
 * one that touches it (playlist-move-split.h), as they stand there: the rest
 * of the model needs the media library. The moves themselves are done here
 * as moveImpl() asks the library for them.
 */
#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <utility>
#include <vector>

#include "playlist-move-ranges.h"

using List = std::vector<int>;
using Ranges = std::vector<std::pair<int, int>>;

// MLPlaylistModel::getSortedRowsRanges(rows, true)
static Ranges rangesOf(std::vector<int> rows)
{
    std::sort(rows.begin(), rows.end());
    Ranges ranges;
    for (int row : rows)
    {
        if (!ranges.empty() && row == ranges.back().second + 1)
            ranges.back().second = row;
        else
            ranges.emplace_back(row, row);
    }
    return ranges;
}

static void moveBlock(List &list, int first, int count, int at)
{
    const List block(list.begin() + first, list.begin() + first + count);
    list.erase(list.begin() + first, list.begin() + first + count);
    list.insert(list.begin() + at, block.begin(), block.end());
}

static List move(List list, const std::vector<int> &rows, int to)
{
    const Ranges rangeList = rangesOf(rows);
#include "playlist-move-split.h"
    // moveImpl(): the ranges over the target, the nearest first. The library
    // is asked for (low, to - 1, count): their last row lands on row to - 1
    while (highLowRanges.lowRangeIt > 0)
    {
        const auto [low, high] = highLowRanges.lowRanges[highLowRanges.lowRangeIt - 1];
        const int count = high - low + 1;
        moveBlock(list, low, count, highLowRanges.lowTo - count);
        highLowRanges.lowTo -= count;
        --highLowRanges.lowRangeIt;
    }
    // then the ranges under it, the nearest first, asked for as
    // (low, to, count): their first row lands on row to
    while (highLowRanges.highRangeIt < highLowRanges.highRanges.size())
    {
        const auto [low, high] = highLowRanges.highRanges[highLowRanges.highRangeIt];
        const int count = high - low + 1;
        moveBlock(list, low, count, highLowRanges.highTo);
        highLowRanges.highTo += count;
        ++highLowRanges.highRangeIt;
    }
    return list;
}

// the rows not chosen that were over the target, the chosen ones, the rest
static List wanted(const List &list, const std::vector<int> &rows, int to)
{
    List before, chosen, after;
    for (int row = 0; row < static_cast<int>(list.size()); ++row)
    {
        if (std::find(rows.begin(), rows.end(), row) != rows.end())
            chosen.push_back(list[row]);
        else
            (row < to ? before : after).push_back(list[row]);
    }
    before.insert(before.end(), chosen.begin(), chosen.end());
    before.insert(before.end(), after.begin(), after.end());
    return before;
}

static void print(const char *what, const List &list)
{
    std::fprintf(stderr, "   %s", what);
    for (int value : list)
        std::fprintf(stderr, " %d", value);
    std::fprintf(stderr, "\n");
}

int main()
{
    int moves = 0;
    int failures = 0;
    // every selection and every target of lists of 1 to 7 rows
    for (int size = 1; size <= 7; ++size)
    {
        List list(size);
        for (int row = 0; row < size; ++row)
            list[row] = row;
        for (int mask = 1; mask < (1 << size); ++mask)
        {
            std::vector<int> rows;
            for (int row = 0; row < size; ++row)
                if (mask & (1 << row))
                    rows.push_back(row);
            for (int to = 0; to <= size; ++to)
            {
                ++moves;
                const List got = move(list, rows, to);
                if (got == wanted(list, rows, to))
                    continue;
                if (++failures <= 3)
                {
                    std::fprintf(stderr, "FAIL: %d rows, dropped on row %d\n", size, to);
                    print("chosen:", rows);
                    print("got:   ", got);
                    print("wanted:", wanted(list, rows, to));
                }
            }
        }
    }
    if (failures != 0)
    {
        std::fprintf(stderr, "%d of %d moves ended in the wrong order\n", failures, moves);
        return 1;
    }
    std::printf("playlist-move: %d moves, all in order\n", moves);
    return 0;
}
