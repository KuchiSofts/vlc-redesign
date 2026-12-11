/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QRegularExpression>

namespace RedesignLinuxPackage
{
enum class Format { Other, Deb, Rpm, Flatpak };

inline QString assetName(Format format, const QString &version, bool arm64, bool liveTv)
{
    const QString name = liveTv ? QStringLiteral("vlc-redesign-livetv") : QStringLiteral("vlc-redesign");
    switch (format) {
    case Format::Deb:
        return name + QLatin1Char('_') + version
            + (arm64 ? QStringLiteral("_arm64.deb") : QStringLiteral("_amd64.deb"));
    case Format::Rpm:
        return name + QLatin1Char('-') + version
            + (arm64 ? QStringLiteral("-1.aarch64.rpm") : QStringLiteral("-1.x86_64.rpm"));
    case Format::Flatpak:
        return name + QLatin1Char('-') + version
            + (arm64 ? QStringLiteral("-aarch64.flatpak") : QStringLiteral("-x86_64.flatpak"));
    case Format::Other:
        return {};
    }
    return {};
}

inline bool hasMatchingAssets(const QJsonObject &release, Format format, bool arm64,
                              bool liveTvInstalled, bool (*trustedUrl)(const QString &))
{
    if (format == Format::Other)
        return false;
    QString version = release.value(QLatin1String("tag_name")).toString();
    if (version.startsWith(QLatin1Char('v')))
        version.remove(0, 1);
    static const QRegularExpression stableVersion(
        QRegularExpression::anchoredPattern(QStringLiteral("[0-9]+(\\.[0-9]+){2}")));
    if (!stableVersion.match(version).hasMatch())
        return false;

    // The Flatpak carries Live TV in the same bundle.
    const bool needsAddon = liveTvInstalled && (format == Format::Deb || format == Format::Rpm);
    const QString mainName = assetName(format, version, arm64, false);
    const QString addonName = needsAddon ? assetName(format, version, arm64, true) : QString();
    bool mainFound = false;
    bool addonFound = !needsAddon;
    for (const QJsonValue value : release.value(QLatin1String("assets")).toArray()) {
        const QJsonObject asset = value.toObject();
        const QString name = asset.value(QLatin1String("name")).toString();
        if (name != mainName && (!needsAddon || name != addonName))
            continue;
        if (asset.value(QLatin1String("size")).toInteger() <= 0
            || !trustedUrl(asset.value(QLatin1String("browser_download_url")).toString()))
            continue;
        mainFound |= name == mainName;
        addonFound |= name == addonName;
        if (mainFound && addonFound)
            return true;
    }
    return false;
}
}
