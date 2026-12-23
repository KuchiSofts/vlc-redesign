/* logo-icons.h: the logo's color in Windows' own icons (logo-icons.c)
 * Copyright (C) 2026 VLC authors and VideoLAN. GPL version 2 or later. */
#include <windows.h>

/* done for this user; shortcuts of all users still need an administrator */
#define LOGO_ICONS_NEED_ADMIN 10

/* color: "rrggbb" (lower case), "default", or NULL: the last one again.
 * ask: ask for that administrator now (the user has just chosen the color) */
int logo_icons(BOOL shared, const wchar_t *color, BOOL ask);
