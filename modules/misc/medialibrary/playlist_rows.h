/*****************************************************************************
 * playlist_rows.h: the rows shown of a playlist and their real positions
 *****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2.1 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/

#ifndef PLAYLIST_ROWS_H
#define PLAYLIST_ROWS_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

// A media whose file is missing (a drive not plugged in) is not listed but
// keeps its position in the playlist, and the library edits by position.
namespace redesign_playlist
{

struct Rows
{
    std::vector<uint32_t> positions; // of each row shown, in order
    uint32_t total = 0;              // with the media not shown
};

struct Range
{
    uint32_t first;
    uint32_t count;
};

struct Move
{
    uint32_t from;
    uint32_t to;
    uint32_t count;
};

// The positions of the rows [row, row + count), without the media not shown
// between them, in ascending order
inline std::vector<Range> rangesOf( const Rows& rows, uint32_t row, uint32_t count )
{
    std::vector<Range> ranges;
    const size_t end = std::min<size_t>( size_t{ row } + count, rows.positions.size() );
    for ( size_t i = row; i < end; ++i )
    {
        const uint32_t position = rows.positions[i];
        if ( !ranges.empty() && ranges.back().first + ranges.back().count == position )
            ++ranges.back().count;
        else
            ranges.push_back( { position, 1 } );
    }
    return ranges;
}

// Where to insert to have the row shown at this place; past the last: the end
inline uint32_t insertPosition( const Rows& rows, uint32_t row )
{
    return row < rows.positions.size() ? rows.positions[row] : rows.total;
}

// The moves to make, in order, for IPlaylist::move( from, to, count ) on the
// rows shown: moved up, the rows start at "to"; moved down, they end there
inline std::vector<Move> movesOf( const Rows& rows, uint32_t from, uint32_t to, uint32_t count )
{
    std::vector<Move> moves;
    if ( to >= from && to - from < count ) // already there
        return moves;

    const std::vector<Range> ranges = rangesOf( rows, from, count );
    if ( to < from )
    {
        uint32_t target = insertPosition( rows, to );
        for ( const Range& range : ranges )
        {
            moves.push_back( { range.first, target, range.count } );
            target += range.count;
        }
    }
    else if ( !ranges.empty() )
    {
        uint32_t target = to < rows.positions.size() ? rows.positions[to] : rows.total - 1;
        for ( auto range = ranges.rbegin(); range != ranges.rend(); ++range )
        {
            moves.push_back( { range->first, target, range->count } );
            target -= range->count;
        }
    }
    return moves;
}

}

#endif
