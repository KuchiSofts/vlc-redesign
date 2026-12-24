/*****************************************************************************
 * netconf.m : Network configuration
 *****************************************************************************
 * Copyright (C) 2013-2018 VLC authors and VideoLAN
 *
 * Authors: Felix Paul Kühne <fkuehne # videolan org>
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

#include <vlc_common.h>
#include <vlc_configuration.h>
#include <vlc_network.h>
#include <vlc_url.h>

#import <Foundation/Foundation.h>

#import <TargetConditionals.h>
#if TARGET_OS_IPHONE
#if !TARGET_OS_WATCH
#include <CFNetwork/CFProxySupport.h>
#endif
#else
#include <CoreServices/CoreServices.h>
#endif

/* The proxy of VLC's settings ("http-proxy", with "http-proxy-pwd" when it
 * names no password of its own), as on Windows; NULL when there is none */
static char *OwnProxy(void)
{
    char *proxy = config_GetPsz("http-proxy");
    if (proxy == NULL || *proxy == '\0') {
        free(proxy);
        return NULL;
    }

    char *proxy_pwd = config_GetPsz("http-proxy-pwd");
    if (proxy_pwd == NULL || *proxy_pwd == '\0') {
        free(proxy_pwd);
        return proxy;
    }

    vlc_url_t parsed;
    if (vlc_UrlParse(&parsed, proxy) < 0) {
        vlc_UrlClean(&parsed);
        free(proxy);
        free(proxy_pwd);
        return NULL;
    }
    if (parsed.psz_password == NULL)
        parsed.psz_password = proxy_pwd;

    char *proxy_url = vlc_uri_compose(&parsed);
    vlc_UrlClean(&parsed);
    free(proxy_pwd);
    free(proxy);
    return proxy_url;
}

char *vlc_getProxyUrl(const char *url)
{
    char *own = OwnProxy();
    if (own != NULL)
        return own;

    if (url == NULL) {
        return NULL;
    }
#if !TARGET_OS_IPHONE
    NSDictionary *proxySettings = CFBridgingRelease(CFNetworkCopySystemProxySettings());
    if (NULL != proxySettings) {
        NSURL *requestedURL = [[NSURL alloc] initWithString:[NSString stringWithUTF8String:url]];
        NSString *scheme = requestedURL.scheme;
        if (scheme == nil)
            return NULL;
        /* (a host the user excepted from the proxies) */
        NSArray *proxies = CFBridgingRelease(CFNetworkCopyProxiesForURL((__bridge CFURLRef)requestedURL,
                                                                        (__bridge CFDictionaryRef)proxySettings));
        if ([proxies.firstObject[(NSString *)kCFProxyTypeKey] isEqual:(NSString *)kCFProxyTypeNone])
            return NULL;
        NSString *proxyHost;
        NSNumber *proxyPort;

        if ([scheme caseInsensitiveCompare:@"http"] == NSOrderedSame) {
            proxyHost = proxySettings[(NSString *)kCFNetworkProxiesHTTPProxy];
            proxyPort = proxySettings[(NSString *)kCFNetworkProxiesHTTPPort];
        } else if ([scheme caseInsensitiveCompare:@"https"] == NSOrderedSame) {
            proxyHost = proxySettings[(NSString *)kCFNetworkProxiesHTTPSProxy];
            proxyPort = proxySettings[(NSString *)kCFNetworkProxiesHTTPSPort];
        } else if ([scheme caseInsensitiveCompare:@"rtsp"] == NSOrderedSame) {
            proxyHost = proxySettings[(NSString *)kCFNetworkProxiesRTSPProxy];
            proxyPort = proxySettings[(NSString *)kCFNetworkProxiesRTSPPort];
        } else if ([scheme caseInsensitiveCompare:@"ftp"] == NSOrderedSame) {
            proxyHost = proxySettings[(NSString *)kCFNetworkProxiesFTPProxy];
            proxyPort = proxySettings[(NSString *)kCFNetworkProxiesFTPPort];
        } else {
            return NULL;
        }
        if (proxyHost == NULL)
            return NULL;

        /* the scheme of the proxy, not of the address: the one for HTTPS is
         * spoken to in plain HTTP too (CONNECT) */
        NSString *returnValue = [[NSString alloc] initWithFormat:@"http://%@:%i", proxyHost, proxyPort.intValue];
        return strdup([returnValue UTF8String]);
    }
#endif

    return NULL;
}
