// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later

#ifndef MLPLAYLISTROWS_HPP
#define MLPLAYLISTROWS_HPP

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <utility>
#include <vector>

// The rows to remove from a playlist that holds these media now, for rows
// chosen earlier with the media each held then, in order. A row that holds
// another media now is found again only when nothing else could be meant: all
// the other rows of its media were chosen too. Else it is left out.
inline std::vector<int> playlistRowsOf(const std::vector<int64_t> &media,
                                       const std::vector<std::pair<int, int64_t>> &chosen)
{
    std::set<int> rows;
    std::map<int64_t, size_t> moved;
    for (const auto &[row, id] : std::set<std::pair<int, int64_t>>(chosen.begin(), chosen.end()))
    {
        if (row >= 0 && static_cast<size_t>(row) < media.size() && media[row] == id)
            rows.insert(row);
        else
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
