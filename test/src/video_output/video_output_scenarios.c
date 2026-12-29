/*****************************************************************************
 * vout_scenario.c: testflight for video output pipeline
 *****************************************************************************
 * Copyright (C) 2021 VideoLabs
 *
 * Author: Alexandre Janniaux <ajanni@videolabs.io>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published
 * by the Free Software Foundation; either version 2.1 of the License, or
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

#include <vlc_common.h>
#include "video_output.h"

#include <vlc_filter.h>
#include <vlc_player.h>         /* vlc_player_vout_Hold */
#include <vlc_vout.h>           /* vout_Release */
#include <vlc_vout_display.h>

static struct scenario_data
{
    vlc_sem_t wait_stop;
    struct vlc_video_context *decoder_vctx;
    unsigned display_picture_count;
    bool converter_opened;
    bool display_opened;
    bool test_finished;

    vlc_fourcc_t display_chroma;

    vout_display_t *display;            /* the one that was opened */

    unsigned projection_count;          /* changes received by the display */
    video_projection_mode_t projection; /* the last one */
    int projection_ret;                 /* what the display answers */
} scenario_data;

static void decoder_fixed_size(decoder_t *dec, vlc_fourcc_t chroma,
        unsigned width, unsigned height)
{
    dec->fmt_out.video.i_chroma
        = dec->fmt_out.i_codec
        = chroma;
    dec->fmt_out.video.i_visible_width
        = dec->fmt_out.video.i_width
        = width;
    dec->fmt_out.video.i_visible_height
        = dec->fmt_out.video.i_height
        = height;
}

static void decoder_rgba_800_600(decoder_t *dec)
    { decoder_fixed_size(dec, VLC_CODEC_RGBA, 800, 600); }

static void decoder_decode_change_chroma(decoder_t *dec, block_t *block)
{
    if (scenario_data.test_finished)
        goto end;

    static const vlc_fourcc_t chroma_list[] = {
        VLC_CODEC_RGBA,
        VLC_CODEC_I420,
        VLC_CODEC_NV12,
    };

    size_t index = 0;
    while (index < ARRAY_SIZE(chroma_list))
    {
        index++;
        if (chroma_list[index - 1] == dec->fmt_out.video.i_chroma)
            break;
    }

    /* Limit to the last chroma */
    if (index >= ARRAY_SIZE(chroma_list))
        index = ARRAY_SIZE(chroma_list);

    /* Switch to the new chroma */
    dec->fmt_out.video.i_chroma
        = dec->fmt_out.i_codec
        = chroma_list[index];

    int ret = decoder_UpdateVideoOutput(dec, NULL);
    if (ret != 0)
    {
        scenario_data.test_finished = true;
        vlc_sem_post(&scenario_data.wait_stop);
        goto end;
    }

    const picture_resource_t resource = {
        .p_sys = NULL,
    };
    picture_t *pic = picture_NewFromResource(&dec->fmt_out.video, &resource);
    assert(pic);
    pic->date = block->i_pts;
    pic->b_progressive = true;

    /* Simulate the chroma change */
    pic->format.i_chroma = chroma_list[index];
    decoder_QueueVideo(dec, pic);
end:
    block_Release(block);
}

/* Only opens the display: the scenario does not need any picture */
static void decoder_decode_open_display(decoder_t *dec, block_t *block)
{
    if (!scenario_data.display_opened)
    {
        int ret = decoder_UpdateVideoOutput(dec, NULL);
        assert(ret == 0);
        vlc_sem_post(&scenario_data.wait_stop);
    }
    block_Release(block);
}

static int display_fixed_size(vout_display_t *vd, video_format_t *fmtp,
        struct vlc_video_context *vctx, vlc_fourcc_t chroma,
        unsigned width, unsigned height)
{
    (void)fmtp; (void)vctx;
    msg_Info(vd, "Setting up the display %4.4s: %ux%u",
             (const char *)&chroma, width, height);

    scenario_data.display = vd;
    scenario_data.display_opened = true;
    return VLC_SUCCESS;
}

static int display_fail_second_time(vout_display_t *vd, video_format_t *fmtp,
        struct vlc_video_context *vctx, unsigned width, unsigned height)
{
    (void)vctx;

    vlc_fourcc_t chroma = fmtp->i_chroma;
    if (scenario_data.display_opened)
    {
        msg_Info(vd, "Failing the display %4.4s: %ux%u",
                 (const char *)&chroma, width, height);
        scenario_data.test_finished = true;
        return VLC_EGENERIC;
    }

    return display_fixed_size(vd, fmtp, vctx, chroma, 800, 600);
}

static int display_800_600_fail_second_time(
        vout_display_t *vd, video_format_t *fmtp,
        struct vlc_video_context *vctx)
    { return display_fail_second_time(vd, fmtp, vctx, 800, 600); }

static int display_800_600(vout_display_t *vd, video_format_t *fmtp,
        struct vlc_video_context *vctx)
    { return display_fixed_size(vd, fmtp, vctx, fmtp->i_chroma, 800, 600); }

static int display_change_projection(vout_display_t *vd,
                                     video_projection_mode_t projection)
{
    (void) vd;
    scenario_data.projection_count++;
    scenario_data.projection = projection;
    return scenario_data.projection_ret;
}

/* The display only gets the projections that it does not use yet */
static void run_change_projection(vlc_player_t *player)
{
    static const struct
    {
        video_projection_mode_t projection; /* what the user asks for */
        int ret;                            /* what the display answers */
        bool sent;                          /* does the display get it? */
    } requests[] = {
        /* The display was opened with the one of the source */
        { PROJECTION_MODE_RECTANGULAR,     VLC_SUCCESS,  false },
        { PROJECTION_MODE_EQUIRECTANGULAR, VLC_SUCCESS,  true  },
        { PROJECTION_MODE_EQUIRECTANGULAR, VLC_SUCCESS,  false },
        /* After an error, it gets the next one in any case */
        { PROJECTION_MODE_RECTANGULAR,     VLC_EGENERIC, true  },
        { PROJECTION_MODE_RECTANGULAR,     VLC_EGENERIC, true  },
        { PROJECTION_MODE_EQUIRECTANGULAR, VLC_SUCCESS,  true  },
        { PROJECTION_MODE_EQUIRECTANGULAR, VLC_SUCCESS,  false },
    };

    /* Until the vout is started, with its display */
    vlc_sem_wait(&scenario_data.wait_stop);
    assert(scenario_data.projection_count == 0);

    vlc_player_Lock(player);
    vout_thread_t *vout = vlc_player_vout_Hold(player);
    vlc_player_Unlock(player);
    assert(vout != NULL);

    for (size_t i = 0; i < ARRAY_SIZE(requests); i++)
    {
        unsigned count = scenario_data.projection_count;
        scenario_data.projection_ret = requests[i].ret;

        /* The display is called before it returns */
        var_SetInteger(vout, "projection-mode", requests[i].projection);

        if (requests[i].sent)
            count++;
        assert(scenario_data.projection_count == count);
        if (requests[i].sent)
            assert(scenario_data.projection == requests[i].projection);
    }

    vout_Release(vout);
}

static void assert_source(unsigned x, unsigned y, unsigned width,
                          unsigned height)
{
    const video_format_t *src = scenario_data.display->source;

    if (src->i_x_offset != x || src->i_y_offset != y
     || src->i_visible_width != width || src->i_visible_height != height)
    {
        fprintf(stderr, "the display shows %ux%u at %u,%u, not %ux%u at %u,%u\n",
                src->i_visible_width, src->i_visible_height,
                src->i_x_offset, src->i_y_offset, width, height, x, y);
        abort();
    }
}

static void assert_source_sar(unsigned num, unsigned den)
{
    const video_format_t *src = scenario_data.display->source;

    assert((uint64_t)src->i_sar_num * den == (uint64_t)src->i_sar_den * num);
}

/* A crop and an aspect together: each crop is made from the whole picture,
 * so the two can be set in any order and any number of times. (A crop by
 * ratio under a forced aspect cropped the picture it had cropped, down to one
 * row.) No picture is shown here: every change reaches the display before
 * its variable returns. */
static void run_crop_with_aspect(vlc_player_t *player)
{
    /* Until the vout is started, with its display */
    vlc_sem_wait(&scenario_data.wait_stop);

    vlc_player_Lock(player);
    vout_thread_t *vout = vlc_player_vout_Hold(player);
    vlc_player_Unlock(player);
    assert(vout != NULL);

    assert_source(0, 0, 800, 600);
    assert_source_sar(1, 1);

    /* 800x600 shown as 16:9 has pixels of 4:3, and the 4:3 part of that is
     * 600 of its columns */
    var_SetString(vout, "aspect-ratio", "16:9");
    assert_source(0, 0, 800, 600);
    assert_source_sar(4, 3);
    var_SetString(vout, "crop", "4:3");
    assert_source(100, 0, 600, 600);
    assert_source_sar(4, 3);

    /* The same again changes nothing, and neither does the other order */
    var_SetString(vout, "aspect-ratio", "4:3");
    var_SetString(vout, "aspect-ratio", "16:9");
    assert_source(100, 0, 600, 600);
    var_SetString(vout, "crop", "");
    assert_source(0, 0, 800, 600);
    var_SetString(vout, "aspect-ratio", "");
    assert_source_sar(1, 1);
    var_SetString(vout, "crop", "4:3");     /* the picture is 4:3 already */
    assert_source(0, 0, 800, 600);
    var_SetString(vout, "aspect-ratio", "16:9");
    assert_source(100, 0, 600, 600);
    assert_source_sar(4, 3);

    /* Borders and a window keep the pixels of the whole picture */
    var_SetString(vout, "crop", "10+20+30+40");
    assert_source(10, 20, 760, 540);
    assert_source_sar(4, 3);
    var_SetString(vout, "crop", "400x300+100+50");
    assert_source(100, 50, 400, 300);
    assert_source_sar(4, 3);

    /* Outside the picture: one pixel is left, never none */
    var_SetString(vout, "crop", "400x300+5000+5000");
    assert_source(799, 599, 1, 1);
    var_SetString(vout, "crop", "500+500+500+500");
    assert_source(299, 99, 1, 1);
    var_SetString(vout, "crop", "0x0+0+0");
    assert_source(0, 0, 1, 1);

    /* Filling the display: the crop is taken in the decoder's pixels */
    var_SetString(vout, "aspect-ratio", "fill");
    var_SetString(vout, "crop", "1:1");
    assert_source(100, 0, 600, 600);
    var_SetString(vout, "crop", "10+20+30+40");
    assert_source(10, 20, 760, 540);

    var_SetString(vout, "crop", "");
    var_SetString(vout, "aspect-ratio", "");
    assert_source(0, 0, 800, 600);
    assert_source_sar(1, 1);

    vout_Release(vout);
}

const char source_800_600[] = "mock://video_track_count=1;length=100000000000;video_width=800;video_height=600";
struct vout_scenario vout_scenarios[] =
{{
    .source = source_800_600,
    .decoder_setup = decoder_rgba_800_600,
    .decoder_decode = decoder_decode_change_chroma,
    .display_setup = display_800_600_fail_second_time,
}, {
    .source = source_800_600,
    .decoder_setup = decoder_rgba_800_600,
    .decoder_decode = decoder_decode_open_display,
    .display_setup = display_800_600,
    .display_change_projection = display_change_projection,
    .run = run_change_projection,
}, {
    .source = source_800_600,
    .decoder_setup = decoder_rgba_800_600,
    .decoder_decode = decoder_decode_open_display,
    .display_setup = display_800_600,
    .run = run_crop_with_aspect,
}};
size_t vout_scenarios_count = ARRAY_SIZE(vout_scenarios);

void vout_scenario_init(void)
{
    scenario_data.decoder_vctx = NULL;
    scenario_data.display_picture_count = 0;
    scenario_data.converter_opened = false;
    scenario_data.display_opened = false;
    scenario_data.display = NULL;
    scenario_data.test_finished = false;
    scenario_data.projection_count = 0;
    scenario_data.projection_ret = VLC_SUCCESS;
    vlc_sem_init(&scenario_data.wait_stop, 0);
}

void vout_scenario_wait(struct vout_scenario *scenario)
{
    vlc_sem_wait(&scenario_data.wait_stop);
    if (scenario->converter_setup != NULL)
        assert(scenario_data.converter_opened);

    if (scenario->display_setup != NULL)
        assert(scenario_data.display_opened);
}
