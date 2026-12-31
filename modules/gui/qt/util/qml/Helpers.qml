/*****************************************************************************
 * Copyright (C) 2021 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * ( at your option ) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/

pragma Singleton

import QtQuick

QtObject {

    function clamp(num : real, min : real, max : real) : real {
      return num <= min ? min : num >= max ? max : num;
    }

    function isValidInstanceOf(object: var, type: var) : bool {
        return (!!object && (object instanceof type))
    }

    function transferFocus(item: Item, reason: int) {
        if (item.activeFocus && item.focusReason === reason)
            return

        if (item.setCurrentItemFocus)
            item.setCurrentItemFocus(reason)
        else
            item.forceActiveFocus(reason)
    }

    // NOTE: This allows us to force another 'reason' even when the item has activeFocus.
    function enforceFocus(item: Item, reason: int) {
        if (item.activeFocus && item.focusReason === reason)
            return

        item.focus = false;

        item.forceActiveFocus(reason);

        if (item.focusReason !== undefined)
            item.focusReason = reason // Control's focus reason sometimes is not adjusted with `forceActiveFocus()`, Qt bug?
    }

    function pointInRadius(x: real, y: real, radius: real) : bool {
         return (x * x + y * y < radius * radius)
    }

    // checks if point `pos` lies in rect `rect`
    function contains(rect : rect, pos : point) : bool {
        return (clamp(pos.x, rect.x, rect.x + rect.width) === pos.x)
                && (clamp(pos.y, rect.y, rect.y + rect.height) === pos.y)
    }

    function isInteger(data : var) : bool {
        return (typeof data === 'number' && (data % 1) === 0)
    }

    function compareFloat(a: real, b: real) : bool {
        return (Math.abs(a - b) < Number.EPSILON)
    }

    function alignUp(a : real, b : int) : int {
        return Math.ceil(a / b) * b
    }

    function alignDown(a : real, b : int) : int {
        return Math.floor(a / b) * b
    }

    function alignRound(a : real, b : int) : int {
        return Math.round(a / b) * b
    }

    // Returns the smallest multiple of `1 / scale` that is not smaller than `a`.
    // With the device pixel ratio as `scale`, it returns the smallest size that
    // spans a whole number of device pixels, so that a texture with that many
    // pixels can be displayed without stretching.
    // To use when an item is displayed through a texture, such as a layer or
    // a `ShaderEffectSource`: both the captured area and the item displaying
    // the texture should get the aligned size.
    function alignUpAtScale(a : real, scale : real) : real {
        // Tolerate floating point error, so that an already aligned value
        // is not extended by an extra step. 1e-9 is big enough to correct
        // most floating point errors, and small enough not to introduce
        // a new error:
        return Math.ceil(a * scale * (1 - 1e-9)) / scale
    }

    // Returns the smallest integer `n` such that `number * n` is an integer.
    // Denominators bigger than 10 are not considered, as aligning to them
    // would deviate too much (for example, `PIPPlayer` position would move
    // by steps that big when dragged), in which case 1 is returned.
    function denominatorForFloat(number : real) : int {
        for (let n = 1; n <= 10; ++n) {
            const product = number * n
            // Tolerate floating point error:
            if (Math.abs(product - Math.round(product)) < 0.001)
                return n
        }
        return 1
    }

    function isSortedIntegerArrayConsecutive(array : var) : bool {
        for (let i = 1; i < array.length; ++i) {
            if ((array[i] - array[i - 1]) !== 1)
                return false
        }

        return true
    }

    function itemsMovable(sortedItemIndexes : var, targetIndex : int) : bool {
        return !isSortedIntegerArrayConsecutive(sortedItemIndexes) ||
                (targetIndex > (sortedItemIndexes[sortedItemIndexes.length - 1] + 1) ||
                 targetIndex < sortedItemIndexes[0])
    }

    /**
     * calculate content y for flickable such that item with given param will be fully visible
     * @param type:Flickable flickable
     * @param type:real y
     * @param type:real height
     * @param type:real topMargin
     * @param type:real bottomMargin
     * @return type:real appropriate contentY for flickable
     */
    function flickablePositionContaining(flickable : Flickable,
                                         y : real,
                                         height : real,
                                         topMargin : real,
                                         bottomMargin : real) : real {
        const itemTopY = flickable.originY + y
        const itemBottomY = itemTopY + height

        const viewTopY = flickable.contentY
        const viewBottomY = viewTopY + flickable.height

        let newContentY

        if (itemTopY < viewTopY)
             //item above view
            newContentY = itemTopY - topMargin
        else if (itemBottomY > viewBottomY)
             //item below view
            newContentY = itemBottomY + bottomMargin - flickable.height
        else
            newContentY = flickable.contentY

        return getFlickableBoundedContentY(flickable, newContentY)
    }

    function isArray(obj : var) : bool {
        return (obj?.length !== undefined) ?? false
    }

    // A percent-encoded text, decoded; as it is when it does not decode (a
    // name can hold bytes that are no UTF-8, and decodeURIComponent() throws
    // on them: the binding that called it kept the value of the file before)
    function decodedText(text : string) : string {
        try { return decodeURIComponent(text) } catch (e) { return text }
    }

    // An address as a text to show: without the password of a sign-in that
    // is in it ("ftp://user:secret@host/" as "ftp://user@host/")
    function urlWithoutPassword(url : var) : string {
        return (url?.toString() ?? "").replace(/^([a-z][a-z0-9+.-]*:\/\/[^\/?#@:]*):[^\/?#@]*@/i, "$1@")
    }

    // Path to show for a file:// URL, with native separators
    // (file:///C:/a%20b -> C:\a b, file://host/share -> \\host\share on Windows).
    function localPathFromUrl(url : var) : string {
        const str = url?.toString() ?? ""
        // (a damaged "%" in a link, from a file edited by hand: the text as it is)
        const decoded = (text) => { try { return decodeURIComponent(text) } catch (e) { return text } }
        if (!str.startsWith("file://"))
            return decoded(str)
        let path = decoded(str.substring(7))
        if (Qt.platform.os !== "windows")
            return path
        if (/^\/[A-Za-z]:/.test(path))
            path = path.substring(1)
        else if (!path.startsWith("/"))
            path = "//" + path
        return path.replace(/\//g, "\\")
    }

    function folderBreadcrumbs(url : var) : var {
        const match = String(url ?? "").match(/^(file:(?:\/\/([^/?#]*))?)(\/[^?#]*)?/i)
        if (!match)
            return []
        const prefix = match[1]
        const authority = match[2]
        const path = match[3] ?? ""
        const crumbs = authority ? [{ title: authority, url: prefix, isAuthority: true }] : []
        const segments = /[^/]+/g
        let segment
        while ((segment = segments.exec(path)) !== null) {
            const part = segment[0]
            const driveRoot = crumbs.length === 0 && /^[A-Za-z]:$/.test(part)
            // Decode only the label so escaped characters cannot change the URL hierarchy.
            let title = part
            try {
                title = decodeURIComponent(part)
            } catch (e) {
                // A path can contain bytes that are not valid UTF-8.
            }
            crumbs.push({ title: title, url: prefix + path.slice(0, segments.lastIndex) + (driveRoot ? "/" : "") })
        }
        return crumbs
    }

    // Similar to Item::contains(), but accepts area (rectangle):
    function itemIntersects(item: Item, area: rect) : bool {
        if (!item)
            return false
        if (area.width <= 0.0 || area.height <= 0.0)
            return false
        return !(((item.x < (area.x + area.width)) && ((item.x + item.width) > area.x)) &&
                 ((item.y < (area.y + area.height)) && ((item.y + item.height) > area.y)))
    }

    // Similar to `ItemView::positionViewAtIndex()` with `ItemView.Contain`,
    // but only the works in the y-axis for now.
    // The behavior is undefined if the item is not a visual child of the
    // content item. However, it is not required for the item to be a direct
    // child of the content item.
    function positionFlickableToContainItem(flickable: Flickable, item: Item) {
        console.assert(flickable)
        console.assert(item)
        console.assert(item.parent)
        const mappedRect = flickable.mapFromItem(item.parent, Qt.rect(item.x, item.y, item.width, item.height))
        // Flickable does not fully contain the item:
        if ((mappedRect.y < 0) || ((mappedRect.y + mappedRect.height) > flickable.height))
            flickable.contentY = getFlickableBoundedContentY(flickable,
                                                             flickable.contentItem.mapFromItem(item.parent, item.x, item.y).y -
                                                             Math.max(0, ((flickable.height - item.height) / 2)))
    }

    function getFlickableBoundedContentX(flickable: Flickable, contentX: real) : real {
        console.assert(flickable)
        const minExtent = estimateFlickableMinXExtent(flickable)
        return clamp(contentX,
                     minExtent,
                     Math.max(minExtent, estimateFlickableMaxXExtent(flickable)))
    }

    function getFlickableBoundedContentY(flickable: Flickable, contentY: real) : real {
        console.assert(flickable)
        const minExtent = estimateFlickableMinYExtent(flickable)
        return clamp(contentY,
                     minExtent,
                     Math.max(minExtent, estimateFlickableMaxYExtent(flickable)))
    }

    // The locks a control takes on the bars (requestLockUnlockAutoHide), given
    // on through relay(lock). A control destroyed with its panel open (the bar
    // made again for the next media) never says that the panel closed: the
    // locks it still holds end with it. An unlock without its lock goes no
    // further: it would end the lock of another control.
    function relayLocks(control, relay) {
        let held = 0
        control.requestLockUnlockAutoHide.connect(control, (lock) => {
            if (!lock && held === 0)
                return
            held += lock ? 1 : -1
            relay(lock)
        })
        control.Component.destruction.connect(control, () => {
            for (; held > 0; --held)
                relay(false)
        })
    }

    /// <flickable-extents>

    // FIXME: Get rid of this in favor of `QQuickFlickable::minXExtent()`:
    function estimateFlickableMinXExtent(flickable: Flickable) : real {
        console.assert(flickable)
        return (flickable.originX - flickable.leftMargin)
    }

    // FIXME: Get rid of this in favor of `QQuickFlickable::minYExtent()`:
    function estimateFlickableMinYExtent(flickable: Flickable) : real {
        console.assert(flickable)
        return (flickable.originY - flickable.topMargin)
    }

    // FIXME: Get rid of this in favor of `QQuickFlickable::maxXExtent()`:
    function estimateFlickableMaxXExtent(flickable: Flickable) : real {
        console.assert(flickable)
        return (flickable.originX + flickable.contentWidth - flickable.width + flickable.rightMargin)
    }

    // FIXME: Get rid of this in favor of `QQuickFlickable::maxYExtent()`:
    function estimateFlickableMaxYExtent(flickable: Flickable) : real {
        console.assert(flickable)
        return (flickable.originY + flickable.contentHeight - flickable.height + flickable.bottomMargin)
    }

    /// </flickable-extents>
}
