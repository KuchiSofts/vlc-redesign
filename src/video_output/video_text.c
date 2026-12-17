/*****************************************************************************
 * video_text.c : OSD text manipulation functions
 *****************************************************************************
 * Copyright (C) 1999-2010 VLC authors and VideoLAN
 *
 * Author: Sigmund Augdal Helberg <dnumgis@videolan.org>
 *         Laurent Aimar <fenrir _AT_ videolan _DOT_ org>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2.1 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif
#include <assert.h>

#include <vlc_common.h>
#include <vlc_actions.h>
#include <vlc_threads.h>
#include <vlc_vout.h>
#include <vlc_vout_osd.h>
#include <vlc_subpicture.h>

typedef struct {
    int  position;
    char *text;
} osd_spu_updater_sys_t;

static void OSDTextUpdate(subpicture_t *subpic,
                          const struct vlc_spu_updater_configuration *cfg)
{
    osd_spu_updater_sys_t *sys = subpic->updater.sys;
    const video_format_t *fmt_dst = cfg->current.video_dst;

    if (video_format_IsSimilar(cfg->previous.video_dst, fmt_dst))
        return;

    vlc_spu_regions_Clear( &subpic->regions );

    assert(fmt_dst->i_sar_den && fmt_dst->i_sar_num);

    subpic->i_original_picture_width  = cfg->current.display_width;
    subpic->i_original_picture_height = cfg->current.display_height;

    subpicture_region_t *r = subpicture_region_NewText();
    if (!r)
        return;
    vlc_spu_regions_push(&subpic->regions, r);

    r->fmt.i_sar_num = 1;
    r->fmt.i_sar_den = 1;
    r->p_text = text_segment_New( sys->text );

    const float margin_ratio = 0.04f;
    const int   margin_h     = margin_ratio * fmt_dst->i_visible_width;
    const int   margin_v     = margin_ratio * fmt_dst->i_visible_height;

    /* (the size chosen for the subtitles is not the messages': at 300 % a
     * "Subtitle position" covered the picture) */
    r->text_flags |= sys->position | VLC_SUBPIC_TEXT_FLAG_NOT_SCALED;
    r->b_absolute = false; r->b_in_window = true;
    r->i_align = sys->position;
    if (r->i_align & SUBPICTURE_ALIGN_LEFT)
        r->i_x = margin_h + fmt_dst->i_x_offset;
    else if (r->i_align & SUBPICTURE_ALIGN_RIGHT)
        r->i_x = margin_h - fmt_dst->i_x_offset;
    else
        r->i_x = 0;

    if (r->i_align & SUBPICTURE_ALIGN_TOP )
        r->i_y = margin_v + fmt_dst->i_y_offset;
    else if (r->i_align & SUBPICTURE_ALIGN_BOTTOM )
        r->i_y = margin_v - fmt_dst->i_y_offset;
    else
        r->i_y = 0;
}

static void OSDTextDestroy(subpicture_t *subpic)
{
    osd_spu_updater_sys_t *sys = subpic->updater.sys;

    free(sys->text);
    free(sys);
}

void vout_OSDText(vout_thread_t *vout, int channel,
                   int position, vlc_tick_t duration, const char *text)
{
    assert( (position & ~SUBPICTURE_ALIGN_MASK) == 0);
    if (!var_InheritBool(vout, "osd") || duration <= 0)
        return;

    osd_spu_updater_sys_t *sys = malloc(sizeof(*sys));
    if (!sys)
        return;
    sys->position = position;
    sys->text     = strdup(text);

    static const struct vlc_spu_updater_ops spu_ops =
    {
        .update   = OSDTextUpdate,
        .destroy  = OSDTextDestroy,
    };

    subpicture_updater_t updater = {
        .sys = sys,
        .ops = &spu_ops,
    };
    subpicture_t *subpic = subpicture_New(&updater);
    if (!subpic) {
        free(sys->text);
        free(sys);
        return;
    }

    subpic->i_channel  = channel;
    subpic->i_start    = vlc_tick_now();
    subpic->i_stop     = subpic->i_start + duration;
    subpic->b_ephemer  = true;
    subpic->b_fade     = true;

    vout_PutSubpicture(vout, subpic);
}

void vout_OSDMessageVa(vout_thread_t *vout, int channel,
                       const char *format, va_list args)
{
    char *string;
    if (vasprintf(&string, format, args) != -1) {
        libvlc_int_t *libvlc = vlc_object_instance(vout);
        /* VLC Redesign: an interface that shows what a key did itself (the
         * Qt interface's "When you use a shortcut in full screen", issue
         * #72) sets "intf-key-feedback" on the instance, as it sends the key,
         * to the time its own feedback lasts until. Until then a message
         * (what the player, the hotkeys or the video output says: "Subtitle
         * track: English", "Aspect ratio: 16:9", a snapshot's file) goes to
         * it in "intf-key-feedback-text" instead of the video: one message,
         * not two. Without the variable nothing changes. */
        if (channel == VOUT_SPU_CHANNEL_OSD && var_Type(libvlc, "intf-key-feedback") != 0
         && vlc_tick_now() < var_GetInteger(libvlc, "intf-key-feedback")) {
            /* (an older message goes from the video: the interface has the
             * new one. Here, where it is decided, and not in the caller:
             * decided twice, the two could differ, issue #326) */
            vout_FlushSubpictureChannel(vout, VOUT_SPU_CHANNEL_OSD);
            var_SetString(libvlc, "intf-key-feedback-text", string);
            free(string);
            return;
        }
        /* VLC Redesign: the shortcut that did it, on a line of its own (the
         * designer's OSD): the key of an action pressed just before (the
         * volume's message comes a moment after its key, from the output) */
        uint_fast32_t key = var_GetInteger(libvlc, "key-action-keycode");
        vlc_tick_t date = var_GetInteger(libvlc, "key-action-date");
        if (key != 0 && channel == VOUT_SPU_CHANNEL_OSD
         && vlc_tick_now() - date < VLC_TICK_FROM_MS(500)) {
            char *name = vlc_keycode2str(key, true);
            /* a letter as on the key: "A", not "a" */
            if (name != NULL && name[0] >= 'a' && name[0] <= 'z' && name[1] == '\0')
                name[0] -= 'a' - 'A';
            char *both;
            if (name != NULL && asprintf(&both, "%s\n%s", string, name) != -1) {
                free(string);
                string = both;
            }
            free(name);
        }
        vout_OSDText(vout, channel,
                     SUBPICTURE_ALIGN_TOP|SUBPICTURE_ALIGN_RIGHT,
                     VLC_TICK_FROM_MS(var_InheritInteger(vout, "osd-duration")),
                     string);
        free(string);
    }
}
