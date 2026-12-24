// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later

#ifndef MLPLAYLISTROWS_HPP
#define MLPLAYLISTROWS_HPP

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <tuple>
#include <vector>

// A row of a playlist when it was chosen
struct ChosenPlaylistRow
{
    int row;
    int64_t id;  // of its media
    int copies;  // rows that held this media, 0 when not all rows were loaded

    bool operator<(const ChosenPlaylistRow &other) const
    {
        return std::tie(row, id, copies) < std::tie(other.row, other.id, other.copies);
    }
};

// The rows to remove from a playlist that holds these media now, in order. A
// media there more or fewer times than when it was chosen is left out: a copy
// gone is not replaced by another one. A row that holds another media now is
// found again only when nothing else could be meant: the number of copies is
// known, and all the other rows of its media were chosen too.
inline std::vector<int> playlistRowsOf(const std::vector<int64_t> &media,
                                       const std::vector<ChosenPlaylistRow> &chosen)
{
    std::map<int64_t, int> copies;
    for (const int64_t id : media)
        ++copies[id];

    std::set<int> rows;
    std::map<int64_t, size_t> moved;
    for (const auto &[row, id, chosenCopies] : std::set<ChosenPlaylistRow>(chosen.begin(), chosen.end()))
    {
        const auto now = copies.find(id);
        if (now == copies.end() || (chosenCopies > 0 && chosenCopies != now->second))
            continue;
        if (row >= 0 && static_cast<size_t>(row) < media.size() && media[row] == id)
            rows.insert(row);
        else if (chosenCopies > 0)
            ++moved[id];
    }

    std::map<int64_t, std::vector<int>> others;
    for (size_t row = 0; row < media.size(); ++row)
    {
        if (moved.count(media[row]) && !rows.count(static_cast<int>(row)))
            others[media[row]].push_back(static_cast<int>(row));
    }
    for (const auto &[id, found] : others)
    {
        if (found.size() <= moved[id])
            rows.insert(found.begin(), found.end());
    }
    return { rows.begin(), rows.end() };
}

#endif // MLPLAYLISTROWS_HPP
