/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "modules/gui/qt/util/redesign_linux_package.hpp"

#include <cassert>
#include <iostream>

using RedesignLinuxPackage::Format;

namespace
{
const QString releaseUrl = QStringLiteral("https://github.com/KuchiSofts/vlc-redesign/releases/download/");

QJsonObject asset(const char *name, int size = 42, bool trusted = true)
{
    return {{QStringLiteral("name"), QLatin1String(name)},
            {QStringLiteral("size"), size},
            {QStringLiteral("browser_download_url"), trusted
                ? releaseUrl + QStringLiteral("v0.9.7/") + QLatin1String(name)
                : QStringLiteral("https://example.org/") + QLatin1String(name)}};
}

bool matches(Format format, bool arm64, bool liveTv, QJsonArray assets, const char *tag = "v0.9.7")
{
    return RedesignLinuxPackage::hasMatchingAssets(
        {{QStringLiteral("tag_name"), QLatin1String(tag)}, {QStringLiteral("assets"), assets}},
        format, arm64, liveTv, [](const QString &url) { return url.startsWith(releaseUrl); });
}

void checkDistroPackage(Format format, bool arm64, const char *main, const char *addon,
                        const char *wrongArch, const char *wrongVersion,
                        const char *addonWrongArch, const char *addonWrongVersion)
{
    assert(!matches(format, arm64, false, {asset(addon)}));
    assert(!matches(format, arm64, true, {asset(addon)}));
    assert(!matches(format, arm64, true, {asset(main), asset(addonWrongArch)}));
    assert(!matches(format, arm64, true, {asset(main), asset(addonWrongVersion)}));
    assert(!matches(format, arm64, true, {asset(main), asset(addon, 0)}));
    assert(!matches(format, arm64, true, {asset(main)}));
    assert(!matches(format, arm64, false, {asset(wrongArch)}));
    assert(!matches(format, arm64, false, {asset(wrongVersion)}));
    assert(!matches(format, arm64, false, {asset(main, 0)}));
    assert(!matches(format, arm64, false, {asset(main, 42, false)}));
    assert(!matches(format, arm64, true, {asset(main), asset(addon, 42, false)}));
    assert(matches(format, arm64, false, {asset(main)}));
    assert(matches(format, arm64, true, {asset(addon), asset(main)}));
}
}

int main()
{
    checkDistroPackage(Format::Rpm, false,
        "vlc-redesign-0.9.7-1.x86_64.rpm", "vlc-redesign-livetv-0.9.7-1.x86_64.rpm",
        "vlc-redesign-0.9.7-1.aarch64.rpm", "vlc-redesign-0.9.6-1.x86_64.rpm",
        "vlc-redesign-livetv-0.9.7-1.aarch64.rpm", "vlc-redesign-livetv-0.9.6-1.x86_64.rpm");
    checkDistroPackage(Format::Deb, true,
        "vlc-redesign_0.9.7_arm64.deb", "vlc-redesign-livetv_0.9.7_arm64.deb",
        "vlc-redesign_0.9.7_amd64.deb", "vlc-redesign_0.9.6_arm64.deb",
        "vlc-redesign-livetv_0.9.7_amd64.deb", "vlc-redesign-livetv_0.9.6_arm64.deb");

    const auto flatpak = asset("vlc-redesign-0.9.7-aarch64.flatpak");
    assert(matches(Format::Flatpak, true, true, {flatpak}));
    assert(matches(Format::Flatpak, true, false, {flatpak}, "0.9.7"));
    assert(!matches(Format::Flatpak, false, false, {flatpak}));
    assert(!matches(Format::Flatpak, true, false, {flatpak}, "v0.9.8"));
    assert(!matches(Format::Flatpak, true, false, {flatpak}, "v0.9.7-rc1"));
    assert(!matches(Format::Flatpak, true, false, {flatpak}, "v0.9.7/"));
    assert(!matches(Format::Flatpak, true, false, {asset("vlc-redesign-livetv-0.9.7-aarch64.flatpak")}));
    assert(!matches(Format::Flatpak, true, false, {asset("vlc-redesign-0.9.7-aarch64.AppImage")}));
    assert(!matches(Format::Rpm, false, false, {asset("other-0.9.7-1.x86_64.rpm")}));
    assert(matches(Format::Rpm, true, true,
        {asset("vlc-redesign-0.9.7-1.aarch64.rpm"), asset("vlc-redesign-livetv-0.9.7-1.aarch64.rpm")}));
    assert(matches(Format::Deb, false, true,
        {asset("vlc-redesign_0.9.7_amd64.deb"), asset("vlc-redesign-livetv_0.9.7_amd64.deb")}));
    assert(matches(Format::Flatpak, false, false, {asset("vlc-redesign-0.9.7-x86_64.flatpak")}));
    // Another kind of copy (an AppImage, the tarball) is never matched here, and a tag is three numbers.
    assert(!matches(Format::Other, false, false, {asset("vlc-redesign-0.9.7-x86_64.AppImage")}));
    assert(!matches(Format::Rpm, false, false, {asset("vlc-redesign-0.9-1.x86_64.rpm")}, "v0.9"));
    assert(!matches(Format::Rpm, false, false, {asset("vlc-redesign-0.9.7.1-1.x86_64.rpm")}, "v0.9.7.1"));
    std::cout << "Linux update package checks passed\n";
}
