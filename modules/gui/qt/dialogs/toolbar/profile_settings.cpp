/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
/****************************************************************************
 * profile_settings.cpp: Transactional per-profile preferences
 ****************************************************************************/
#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include "profile_settings.hpp"
#include "dialogs/preferences/catalog.hpp"
#include "dialogs/preferences/config_values.hpp"
#include "maininterface/mainctx.hpp"
#include "util/color_scheme_model.hpp"
#include "util/redesign_accent.hpp"
#include "util/redesign_palette.hpp"
#include "qt.hpp"

#include <QSettings>
#include <QSet>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QColor>
#include <vlc_aout.h>
#include <vlc_modules.h>
#include <vlc_player.h>
#include <vlc_variables.h>
#include <vlc_vout.h>
#include <algorithm>
#include <iterator>
#include <cstdlib>
#include <cstring>

namespace {
// Accounts, credentials, endpoints, file locations, remote control and process
// integration are owned by the installation, never by a toolbar profile. So
// are the privacy choices: choosing a profile must not turn them back. And so
// is the media library: a profile saved with it off turned it off, Home and
// its sections empty until it was turned on again in Settings.
const QSet<QString> globalKeys {
    "lastfm-username", "lastfm-password", "scrobbler-url", "http-proxy",
    "http-proxy-pwd", "logfile", "sub-autodetect-path", "input-record-path",
    "extraintf", "control", "file-logging", "one-instance",
    "one-instance-when-started-from-file",
    "metadata-network-access", "save-recentplay", "qt:redesign/recentplay-filter",
    "qt-privacy-ask", "redesign-update-check", "media-library-enabled"
};

const QStringList audioOptions {
    "audio-filter", "equalizer-preset", "equalizer-bands", "equalizer-preamp",
    "equalizer-2pass", "equalizer-vlcfreqs", "compressor-rms-peak",
    "compressor-attack", "compressor-release", "compressor-threshold",
    "compressor-ratio", "compressor-knee", "compressor-makeup-gain",
    "spatializer-roomsize", "spatializer-width", "spatializer-wet",
    "spatializer-dry", "spatializer-damp", "stereowiden-delay",
    "stereowiden-feedback", "stereowiden-crossfeed", "stereowiden-dry-mix"
};
const QStringList videoOptions {
    "video-filter", "crop",
    "hue", "brightness", "contrast", "saturation", "gamma", "sharpen-sigma",
    "gradfun-radius", "grain-variance", "extract-component", "colorthres-color",
    "colorthres-saturationthres", "colorthres-similaritythres", "posterize-level",
    "gradient-mode", "gradient-color", "gradient-cartoon", "sepia-intensity"
};

QStringList profileKeys()
{
    QStringList keys;
    for (size_t i = 0; i < PrefsCatalog::count(); ++i) {
        const QString key = QString::fromLatin1(PrefsCatalog::options()[i].name);
        if (!globalKeys.contains(key)) keys.append(key);
    }
    keys.append(audioOptions);
    keys.append(videoOptions);
    // the action of a single click on the video (#366), beside VLC's
    // "mouse-pause-policy" of the catalog: the two are one row of the settings
    keys.append(QStringLiteral("qt:redesign/click-action"));
    // The shortcut editor exposes both local and global hotkeys as settings.
    if (module_t *main = module_get_main()) {
        unsigned count = 0;
        module_config_t *items = module_config_get(main, &count);
        for (unsigned i = 0; items && i < count; ++i) {
            const module_config_t &item = items[i];
            if (item.i_type != CONFIG_ITEM_KEY || !item.psz_name
                || !item.psz_text || !*item.psz_text
                || strncmp(item.psz_name, "global-", 7) == 0)
                continue;
            const QString key = QString::fromLatin1(item.psz_name);
            keys.append(key);
            const QString global = QStringLiteral("global-") + key;
            if (config_FindConfig(global.toUtf8().constData())) keys.append(global);
        }
        if (items) module_config_free(items);
    }
    keys.removeDuplicates();
    return keys;
}

bool safeOption(const QString &key)
{
    const QByteArray id = key.toUtf8();
    const module_config_t *option = config_FindConfig(id.constData());
    if (!option || option->i_type == CONFIG_ITEM_DIRECTORY
        || option->i_type == CONFIG_ITEM_LOADFILE
        || option->i_type == CONFIG_ITEM_SAVEFILE
        || option->i_type == CONFIG_ITEM_PASSWORD)
        return false;
    return ConfigValues::read(key).isValid();
}

bool setLive(vlc_object_t *output, const QString &key, const QVariant &value)
{
    const QByteArray id = key.toUtf8();
    if (!output || !var_Type(output, id.constData())) return true;
    switch (var_Type(output, id.constData()) & VLC_VAR_TYPE) {
    case VLC_VAR_BOOL: return var_SetBool(output, id.constData(), value.toBool()) == VLC_SUCCESS;
    case VLC_VAR_INTEGER: return var_SetInteger(output, id.constData(), value.toLongLong()) == VLC_SUCCESS;
    case VLC_VAR_FLOAT: return var_SetFloat(output, id.constData(), value.toFloat()) == VLC_SUCCESS;
    case VLC_VAR_STRING: {
        const QByteArray bytes = value.toString().toUtf8();
        return var_SetString(output, id.constData(), bytes.constData()) == VLC_SUCCESS;
    }
    default: return true;
    }
}

bool applyLive(MainCtx *ctx, const QVariantMap &values)
{
    if (!ctx || !ctx->getIntf() || !ctx->getIntf()->p_player) return true;
    auto *player = ctx->getIntf()->p_player;
    audio_output_t *aout = vlc_player_aout_Hold(player);
    vout_thread_t *vout = vlc_player_vout_Hold(player);
    bool ok = true;
    for (auto it = values.cbegin(); it != values.cend() && ok; ++it) {
        if (it.key() == QLatin1String("audio-filter")
            || it.key() == QLatin1String("video-filter")) continue;
        if (aout && audioOptions.contains(it.key()))
            ok = setLive(VLC_OBJECT(aout), it.key(), it.value());
        else if (vout && videoOptions.contains(it.key()))
            ok = setLive(VLC_OBJECT(vout), it.key(), it.value());
    }
    if (ok && aout && values.contains("audio-filter")) {
        char *chain = var_GetString(aout, "audio-filter");
        const QStringList oldFilters = QString::fromUtf8(chain ? chain : "")
                                           .split(':', Qt::SkipEmptyParts);
        free(chain);
        const QStringList nextFilters = values.value("audio-filter").toString()
                                            .split(':', Qt::SkipEmptyParts);
        for (const QString &filter : oldFilters) {
            if (!nextFilters.contains(filter)) {
                const QByteArray id = filter.toUtf8();
                if (vlc_player_aout_EnableFilter(player, id.constData(), false) != VLC_SUCCESS)
                    ok = false;
            }
        }
        for (const QString &filter : nextFilters) {
            if (!oldFilters.contains(filter)) {
                const QByteArray id = filter.toUtf8();
                if (vlc_player_aout_EnableFilter(player, id.constData(), true) != VLC_SUCCESS)
                    ok = false;
            }
        }
    }
    if (ok && vout && values.contains("video-filter"))
        ok = setLive(VLC_OBJECT(vout), "video-filter", values.value("video-filter"));
    if (aout) aout_Release(aout);
    if (vout) vout_Release(vout);
    return ok;
}
}

bool syncSettings(QSettings *settings)
{
    if (settings->status() == QSettings::NoError) {
        settings->sync();
        return settings->status() == QSettings::NoError;
    }
    // Already in error: the file written again tells instead. A QSettings
    // made to read it back would not do: it shares the values of this one,
    // the unwritten ones included. QSettings writes the file whole, as a new
    // one, and keeps what it could not write for the next sync
    const QString path = settings->fileName();
    const auto contents = [&path]() {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    };
    const QDateTime before = QFileInfo(path).lastModified();
    const QByteArray old = contents();
    settings->sync();
    const QFileInfo after(path);
    return after.exists() && (after.lastModified() != before || contents() != old);
}

QVariantMap ProfileSettings::capture(MainCtx *ctx, QSettings *settings)
{
    QVariantMap values;
    for (const QString &key : profileKeys())
        if (safeOption(key)) values.insert(key, ConfigValues::read(key));
    // the settings of the interface (qt:), kept by QSettings, not by VLC:
    // those never set are left out, and go back to their defaults when the
    // profile is applied
    QVariantMap qtValues;
    for (const QString &key : profileKeys()) {
        if (!key.startsWith(QLatin1String("qt:")))
            continue;
        const QString name = key.mid(3);
        if (settings->contains(name))
            qtValues.insert(name, settings->value(name));
    }
    return {{"version", 1}, {"config", values}, {"qt", qtValues},
            {"accent", settings->value("redesign/accent", "#D37918")},
            // the palette of Settings > Appearance > Colors, and the custom theme
            {"palette", settings->value("redesign/palette", "original")},
            {"paletteTheme", settings->value("redesign/theme", QString())},
            // the ini gives "true" / "false" back as text
            {"developerMode", settings->value("redesign/developer-mode", false).toBool()},
            {"theme", ctx ? ctx->getColorScheme()->currentIndex() : 0}};
}

bool ProfileSettings::apply(MainCtx *ctx, QSettings *settings,
                            const QVariantMap &target, QString *error)
{
    if (target.isEmpty()) return true; // Profiles saved before this feature inherit current settings.
    if (!ctx || !ctx->getIntf() || target.value("version").toInt() != 1) {
        if (error) *error = qtr("Profile settings are unavailable or incompatible.");
        return false;
    }
    const QVariantMap targetConfig = target.value("config").toMap();
    const QStringList allowed = profileKeys();
    QVariantMap before;
    QVariantMap changes;
    for (auto it = targetConfig.cbegin(); it != targetConfig.cend(); ++it) {
        // a setting the catalog no longer lists (renamed or removed) is
        // left out: the rest of the profile still applies
        if (!allowed.contains(it.key()) || !safeOption(it.key()))
            continue;
        const QVariant current = ConfigValues::read(it.key());
        if (current != it.value()) {
            before.insert(it.key(), current);
            changes.insert(it.key(), it.value());
        }
    }
    const QVariant oldAccent = settings->value("redesign/accent", "#D37918");
    const QVariant oldPalette = settings->value("redesign/palette", "original");
    const QVariant oldPaletteTheme = settings->value("redesign/theme", QString());
    // (a profile saved before the palettes has none: the current one stays)
    const QString palette = target.contains("palette") ? target.value("palette").toString() : oldPalette.toString();
    const QString paletteTheme = target.contains("paletteTheme") ? target.value("paletteTheme").toString()
                                                                  : oldPaletteTheme.toString();
    const QVariant oldDeveloperMode = settings->value("redesign/developer-mode", false);
    const int oldTheme = ctx->getColorScheme()->currentIndex();
    const QString accent = target.value("accent").toString();
    const int theme = target.value("theme").toInt();
    // (a color, or "system": the Windows accent)
    if (!RedesignAccent::isValidChoice(accent) || !RedesignPalette::isValidChoice(palette) || theme < 0
        || theme >= ctx->getColorScheme()->rowCount(QModelIndex())) {
        if (error) *error = qtr("Profile appearance is invalid.");
        return false;
    }

    const bool appearanceChanged = oldAccent.toString() != accent
        || oldPalette.toString() != palette || oldPaletteTheme.toString() != paletteTheme
        || oldTheme != theme
        || oldDeveloperMode.toBool() != target.value("developerMode", false).toBool();
    if (appearanceChanged) {
        settings->setValue("redesign/accent", accent);
        settings->setValue("redesign/palette", palette);
        settings->setValue("redesign/theme", paletteTheme);
        settings->setValue("redesign/developer-mode", target.value("developerMode", false).toBool());
        settings->setValue("MainWindow/color-scheme-index", theme);
        // (judged by this write alone: nothing written, nothing failed)
        if (!syncSettings(settings)) {
            settings->setValue("redesign/accent", oldAccent);
            settings->setValue("redesign/palette", oldPalette);
            settings->setValue("redesign/theme", oldPaletteTheme);
            settings->setValue("redesign/developer-mode", oldDeveloperMode);
            settings->setValue("MainWindow/color-scheme-index", oldTheme);
            if (error) *error = qtr("Could not save profile appearance.");
            return false;
        }
    }
    bool ok = true;
    for (auto it = changes.cbegin(); it != changes.cend(); ++it)
        if (!ConfigValues::put(it.key(), it.value())) { ok = false; break; }
    if (ok) ok = applyLive(ctx, changes);
    if (ok && !changes.isEmpty()) ok = config_SaveConfigFile(ctx->getIntf()) == 0;
    if (!ok) {
        for (auto it = before.cbegin(); it != before.cend(); ++it)
            ConfigValues::put(it.key(), it.value());
        applyLive(ctx, before);
        config_SaveConfigFile(ctx->getIntf());
        settings->setValue("redesign/accent", oldAccent);
        settings->setValue("redesign/palette", oldPalette);
        settings->setValue("redesign/theme", oldPaletteTheme);
        settings->setValue("redesign/developer-mode", oldDeveloperMode);
        settings->setValue("MainWindow/color-scheme-index", oldTheme);
        settings->sync();
        if (error) *error = qtr("Could not apply profile settings; previous values restored.");
        return false;
    }
    // the settings of the interface: a profile saved before they were kept
    // has none, and leaves them as they are (as the setters of the Settings
    // page, settingValueChanged tells the interface)
    bool qtChanged = false;
    if (target.contains("qt")) {
        const QVariantMap qtValues = target.value("qt").toMap();
        for (const QString &key : allowed) {
            if (!key.startsWith(QLatin1String("qt:")))
                continue;
            const QString name = key.mid(3);
            if (qtValues.contains(name)) {
                // (the ini gives the values back as text)
                const QVariant value = qtValues.value(name);
                if (settings->contains(name) && settings->value(name).toString() == value.toString())
                    continue;
                ctx->setSettingValue(name, value);
            } else if (settings->contains(name)) {
                ctx->removeSettingValue(name);
            } else {
                continue;
            }
            qtChanged = true;
        }
    }
    ctx->getColorScheme()->setCurrentIndex(theme);
    // VLC reads some settings once (the hotkeys, the interface options, the
    // play order): applied now, as the Settings dialog does
    if (!changes.isEmpty() || qtChanged) {
        ctx->reloadPrefs();
        static const char *const orderKeys[] = {
            "random", "repeat", "loop", "play-and-stop", "play-and-exit" };
        if (std::any_of(std::begin(orderKeys), std::end(orderKeys),
                        [&changes](const char *key) { return changes.contains(QLatin1String(key)); }))
            ctx->applyPlayOrder();
    }
    return true;
}
