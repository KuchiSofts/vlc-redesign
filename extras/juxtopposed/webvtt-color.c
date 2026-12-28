/*****************************************************************************
 * webvtt-color.c: the color a WebVTT style names with rgb() or rgba()
 *****************************************************************************
 * A part out of range is the nearest one in range. Shifted as it came, a 300
 * went into the part beside it, and a number below zero has no value once it
 * is converted to an unsigned one.
 *
 * Built by extras/juxtopposed/ci/unit-tests.sh with the style reader itself
 * (modules/codec/webvtt/css_style.c) and the core's colors.
 *****************************************************************************/
#include <vlc_common.h>
#include <vlc_text_style.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "css_parser.h"
#include "css_style.h"

static int failed = 0;

/* "color: <name>(r, g, b[, a])" as the parser hands it over */
static void color(const char *name, float r, float g, float b, float a,
                  uint32_t wanted, unsigned wanted_alpha)
{
    const bool has_alpha = !strcmp(name, "rgba");
    const float parts[4] = { r, g, b, a };
    vlc_css_expr_t args = { .i_count = has_alpha ? 4 : 3 };
    args.seq = calloc(4, sizeof (*args.seq));
    vlc_css_expr_t expr = { .i_count = 1 };
    expr.seq = calloc(1, sizeof (*expr.seq));
    if (args.seq == NULL || expr.seq == NULL)
        abort();
    for (int i = 0; i < 4; i++)
        args.seq[i].term.val = parts[i];
    expr.seq[0].term.psz = (char *)name;
    expr.seq[0].term.function = &args;
    expr.seq[0].term.type = TYPE_FUNCTION;
    vlc_css_declaration_t decl = { .psz_property = (char *)"color", .expr = &expr };

    text_style_t style;
    memset(&style, 0, sizeof (style));
    style.i_font_alpha = 77;
    webvtt_FillStyleFromCssDeclaration(&decl, &style);

    const unsigned alpha = has_alpha ? wanted_alpha : 77;
    if (style.i_font_color != wanted || style.i_font_alpha != alpha
     || !(style.i_features & STYLE_HAS_FONT_COLOR)
     || !(style.i_features & STYLE_HAS_FONT_ALPHA) != !has_alpha)
    {
        failed++;
        printf("FAIL %s(%g, %g, %g, %g): 0x%06X alpha %u, wanted 0x%06X alpha %u\n", name,
               r, g, b, a, (unsigned)style.i_font_color, (unsigned)style.i_font_alpha,
               (unsigned)wanted, alpha);
    }
    free(args.seq);
    free(expr.seq);
}

int main(void)
{
    color("rgb", 255, 0, 0, 0, 0xFF0000, 0);
    color("rgb", 0, 128, 255, 0, 0x0080FF, 0);
    color("rgb", 12.7f, 0, 0, 0, 0x0C0000, 0);
    color("rgba", 10, 20, 30, 0.5f, 0x0A141E, 127);
    color("rgba", 0, 0, 0, 1, 0x000000, 255);
    color("rgba", 0, 0, 0, 0, 0x000000, 0);

    /* out of range: the nearest in range */
    color("rgb", 300, 0, 0, 0, 0xFF0000, 0);
    color("rgb", 0, 256, 0, 0, 0x00FF00, 0);
    color("rgb", 0, 0, 999, 0, 0x0000FF, 0);
    color("rgb", 1e12f, 1e12f, 1e12f, 0, 0xFFFFFF, 0);
    color("rgb", -5, 10, 20, 0, 0x000A14, 0);
    color("rgba", 0, 0, 0, 2, 0x000000, 255);
    color("rgba", 0, 0, 0, -1, 0x000000, 0);
    color("rgba", 255, 255, 255, 1e12f, 0xFFFFFF, 255);

    printf("webvtt colors: %d failed\n", failed);
    return failed ? 1 : 0;
}
