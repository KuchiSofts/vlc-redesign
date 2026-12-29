--[[
 Gets an artwork from last.fm

 Copyright © 2010 the VideoLAN team

 This program is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation; either version 2 of the License, or
 (at your option) any later version.

 This program is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with this program; if not, write to the Free Software
 Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
--]]

function descriptor()
    return { scope="network" }
end

-- Return the artwork
function fetch_art()
    if vlc.item == nil then return nil end
    local meta = vlc.item:metas()

    if meta["Listing Type"] == "radio"
    or meta["Listing Type"] == "tv"
    then return nil end

    if not meta["artist"] or not meta["album"] then
        return nil
    end
    -- (the album's name is tidied before it is encoded: after, a bracket or a
    -- space is a %XX and no rule below finds it, and the artist's "-" was cut)
    local album = meta["album"]
    -- remove -.* from string
    album = string.gsub( album, " ?%-.*", "" )
    -- remove (info..) from string
    album = string.gsub( album, "%(.*%)", "" )
    -- remove CD2 etc from string
    album = string.gsub( album, "CD%d+", "" )
    -- remove Disc \w+ from string
    album = string.gsub( album, "Disc %w+", "" )
    album = string.gsub( album, "^%s+", "" )
    album = string.gsub( album, "%s+$", "" )
    -- (a name that is all of it brackets or a disc number: as it is)
    if album == "" then album = meta["album"] end
    title = vlc.strings.encode_uri_component(meta["artist"]).."/"..vlc.strings.encode_uri_component(album)
    fd = vlc.stream( "http://www.last.fm/music/" .. title )
    if not fd then return nil end
    page = fd:read( 65653 )
    fd = nil
    _, _, arturl = string.find( page, "<meta property=\"og:image\" content=\"([^\"]+)\" />" )
    -- Don't use default album-art (not found one)
    if not arturl or string.find( arturl, "default_album_mega.png") then
       return nil
    end
    return arturl
end
