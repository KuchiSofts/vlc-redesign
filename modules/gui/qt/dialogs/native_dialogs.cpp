/* Copyright (C) 2026 VLC authors and VideoLAN. GPL version 2 or later. */
#ifdef HAVE_CONFIG_H
# include "config.h"
#endif
#include <vlc_common.h>
#include <vlc_interface.h>
#include <vlc_intf_strings.h>
#include "qt.hpp"
#include "dialogs_provider.hpp"
#include "preferences/preferences.hpp"
#include "extended/extended.hpp"
#include "maininterface/mainctx.hpp"
#include <QFileDialog>
#include <QThread>

QString DialogsProvider::getSaveFileName( QWidget *parent,
                                          const QString &caption,
                                          const QUrl &dir,
                                          const QString &filter,
                                          QString *selectedFilter )
{
    const QStringList schemes = QStringList(QStringLiteral("file"));
    return QFileDialog::getSaveFileUrl( parent, caption, dir, filter, selectedFilter, QFileDialog::Options(), schemes).toLocalFile();
}

QVariant DialogsProvider::getTextDialog(QWidget *parent,
                                        const QString &title,
                                        const QString &label,
                                        const QString &placeholder,
                                        bool *ok)
{
    // the field of the redesign's dialogs, the text given in it
    RedesignMessage message;
    message.title = title;
    message.heading = label;
    message.acceptText = qtr("OK");
    message.input = RedesignMessage::LineInput;
    message.inputText = placeholder;

    QString ret;
    int answer;
    DialogsProvider *provider = DialogsProvider::getInstance();
    if (parent || !provider)
        answer = RedesignMessageBox::ask(provider ? provider->p_intf : nullptr, message, parent, &ret);
    else
        answer = provider->execRedesignMessage(message, &ret);
    const bool _ok = answer == RedesignMessage::Accepted;
    if (ok)
        *ok = _ok;

    if (!ok)
    {
        // When this function is called from the QML side, instead of setting `ok` parameter
        // a QVariantMap with key `ok` and `text` is returned instead

        QVariantMap map;
        map["text"] = ret;
        map["ok"] = _ok;
        return map;
    }
    else
    {
        return ret;
    }
}

QStringList DialogsProvider::showSimpleOpen( const QString& help,
                                             int filters,
                                             const QUrl& path )
{
    QString fileTypes = "";
    if( filters & EXT_FILTER_MEDIA ) {
        ADD_EXT_FILTER( fileTypes, EXTENSIONS_MEDIA );
    }
    if( filters & EXT_FILTER_VIDEO ) {
        ADD_EXT_FILTER( fileTypes, EXTENSIONS_VIDEO );
    }
    if( filters & EXT_FILTER_AUDIO ) {
        ADD_EXT_FILTER( fileTypes, EXTENSIONS_AUDIO );
    }
    if( filters & EXT_FILTER_PLAYLIST ) {
        ADD_EXT_FILTER( fileTypes, EXTENSIONS_PLAYLIST );
    }
    if( filters & EXT_FILTER_SUBTITLE ) {
        ADD_EXT_FILTER( fileTypes, EXTENSIONS_SUBTITLE );
    }
    ADD_EXT_FILTER( fileTypes, EXTENSIONS_ALL );
    fileTypes.replace( ";*", " *");
    fileTypes.chop(2); //remove trailing ";;"

    QList<QUrl> urls = QFileDialog::getOpenFileUrls( NULL,
        help.isEmpty() ? qfut(I_OP_SEL_FILES ) : help,
        path.isEmpty() ? p_intf->p_mi->getDialogFilePath() : path,
        fileTypes );

    if( !urls.isEmpty() )
        p_intf->p_mi->setDialogFilePath(urls.last());

    QStringList res;
    foreach( const QUrl &url, urls )
        res << url.toEncoded();

    return res;
}

void DialogsProvider::nativePrefsDialog()
{
    if (Q_LIKELY(!m_prefsDialog))
    {
        m_prefsDialog = new PrefsDialog( nullptr, p_intf );
        m_prefsDialog->setAttribute(Qt::WA_DeleteOnClose);
        // (still open at quit: it goes with the dialogs, as Add to playlist
        // does. Its panels list the media library's folders and history,
        // and outlived it when the window was left to closeAllWindows(), #364)
        // (not from under one of its own questions, a key or the reset: they
        // run their loop on the stack and read the window when it returns)
        connect(this, &QObject::destroyed, m_prefsDialog, [dialog = m_prefsDialog.data()]()
        {
            if (QThread::currentThread()->loopLevel() <= 1)
                delete dialog;
        });
        m_prefsDialog->installEventFilter(this);
        m_prefsDialog->open();
    }
    else
    {
        m_prefsDialog->reject();
    }
}

void DialogsProvider::playerMenuDialog() { emit playerMenuRequested(); }
void DialogsProvider::sleepTimerDialog() { emit sleepTimerRequested(); }
void DialogsProvider::audioVisualizationDialog() { emit audioVisualizationRequested(); }
void DialogsProvider::hdrOutputDialog() { emit hdrOutputRequested(); }
void DialogsProvider::shortcutsDialog() { emit shortcutsRequested(); }
void DialogsProvider::networkStreamDialog() { emit networkStreamRequested(); }

void DialogsProvider::prefsDialog()
{
    // The settings of the redesign live in the main interface; without it
    // (a skin), its menu still opens the preferences
    if( p_intf->p_mi )
        emit preferencesRequested();
    else
        nativePrefsDialog();
}
void DialogsProvider::prefsDialogSection(const QString &category)
{
    if( p_intf->p_mi )
        emit preferencesSectionRequested(category);
    else
        nativePrefsDialog();
}
void DialogsProvider::firstRunDialog() { emit setupRequested(); }

void DialogsProvider::nativeEffectsDialog(int page)
{
    if (!m_extendedDialog) {
        m_extendedDialog = std::make_unique<ExtendedDialog>(p_intf);
        m_extendedDialog->installEventFilter(this);
    }
    m_extendedDialog->showTab(qBound(0, page, 2));
}

void DialogsProvider::setRedesignDialogVisible(const QString& name, bool visible)
{
    if (name != "prefsDialog" && name != "firstRunDialog" && name != "extendedDialog"
        && name != "gotoTimeDialog" && name != "pluginDialog")
        return;
    const bool previous = m_redesignDialogs.contains(name);
    if (visible) m_redesignDialogs.insert(name);
    else m_redesignDialogs.remove(name);
    if (previous == visible) return;
    if (name == "prefsDialog") emit prefsDialogVisibleChanged();
    else if (name == "firstRunDialog") emit firstRunDialogVisibleChanged();
    else if (name == "gotoTimeDialog") emit gotoTimeDialogVisibleChanged();
    else if (name == "pluginDialog") emit pluginDialogVisibleChanged();
    else emit extendedDialogVisibleChanged();
}
