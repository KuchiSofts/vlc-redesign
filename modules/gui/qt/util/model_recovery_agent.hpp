/*****************************************************************************
 * Copyright (C) 2024 VLC authors and VideoLAN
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

#ifndef MODEL_RECOVERY_AGENT_HPP
#define MODEL_RECOVERY_AGENT_HPP

#include <QFile>
#include <QTimer>
#include <QSettings>
#include <QPointer>
#include <QFileInfo>
#include <QDateTime>
#include <QLocale>
#include <QTemporaryFile>
#include <QAbstractItemModel>
#include <QLockFile>

#include <cstdio>
#include <functional>
#include <memory>

#include "qt.hpp"

#include "dialogs/dialogs_provider.hpp"

class ModelRecoveryAgent
{
    const QPointer<QSettings> m_settings;
    const QString m_key;
    QString m_recoveryFileName;
    QTimer m_timer;
    bool m_conditionDismissInitialDirtiness = false;
    std::unique_ptr<QLockFile> m_lockFile;
    // The question asked (a dialog of the redesign, not blocking): what it
    // says, what the answer does; the context its answer needs (gone with
    // the agent: an answer then is dropped)
    std::unique_ptr<QObject> m_question;
    RedesignMessage m_questionMessage;
    std::function<void(bool restore)> m_onAnswer;

public:
    // VLC Redesign: why the agent keeps nothing, told without an exception.
    // The constructor threw when another copy of the program held the
    // recovery file. On macOS that exception ended the program although the
    // caller catches it (the crash report of the launch test: __cxa_throw
    // found no handler, exit 134), so a second copy never opened there
    // (issue #283). Windows and Linux caught it.
    enum class State { Usable, HeldByAnotherCopy, Failed };
    State state() const { return m_state; }

private:
    State m_state = State::Usable;

public:
    // NOTE: settings and model must outlive the instance of this class.
    template<class T>
    ModelRecoveryAgent(class QSettings *settings, const QString& modelIdentifier, T* model)
        : m_settings(settings), m_key(modelIdentifier + QStringLiteral("/RecoveryFilePath"))
    {
        assert(settings);
        assert(model);
        settings->sync();
        if (settings->contains(m_key))
        {
            assert(settings->value(m_key).typeId() == QMetaType::QString);
            QString recoveryFileName = settings->value(m_key).toString();
            if (!recoveryFileName.isEmpty())
            {
                m_recoveryFileName = std::move(recoveryFileName);
                {
                    m_lockFile = std::make_unique<QLockFile>(m_recoveryFileName + QStringLiteral(".lock"));
                    m_lockFile->setStaleLockTime(0); // if the process crashed, QLockFile considers the lock stale regardless of the lock time
                    if (!m_lockFile->tryLock()) // if the older instance is still alive, it would have the lock
                    {
                        // Older instance is managing the recovery, don't take over. We don't support recovering multiple models at the moment.
                        // (its file and its setting are left alone: nothing of them is kept here)
                        m_state = State::HeldByAnotherCopy;
                        m_lockFile.reset();
                        m_recoveryFileName.clear();
                        return;
                    }
                }
                const QFileInfo fileInfo(m_recoveryFileName);
                if (fileInfo.size() > 0)
                {
                    m_question = std::make_unique<QObject>();
                    // the time it was last saved, about when VLC stopped
                    const QDateTime saved = fileInfo.lastModified();
                    const QLocale locale;
                    const QString when = qtr("%1 at %2").arg(locale.toString(saved.date(), QLocale::LongFormat),
                                                             locale.toString(saved.time(), QLocale::ShortFormat));
                    m_questionMessage.title = qtr("Restore the play queue?");
                    m_questionMessage.heading = qtr("VLC Redesign closed unexpectedly on %1. Restore the play queue it had?").arg(when);
                    // (a context: "Restore" alone is the window's, its previous size)
                    m_questionMessage.acceptText = qfu(vlc_pgettext("play queue", "Restore"));
                    m_questionMessage.cancelText = qtr("Don't restore");
                    // (Yes was the default button)
                    m_questionMessage.defaultAccept = true;

                    m_onAnswer = [this, model](bool restore) {
                        if (restore)
                        {
                            model->append(m_recoveryFileName);
                            m_conditionDismissInitialDirtiness = true;
                        }
                        m_question.reset();
                        startMonitoring(model);
                    };
                }
            }
        }

        if (m_recoveryFileName.isEmpty())
        {
            QTemporaryFile temporaryFile;
            temporaryFile.setAutoRemove(false);
            if (!temporaryFile.open())
            {
                m_state = State::Failed;
                return;
            }
            m_recoveryFileName = temporaryFile.fileName();
            {
                assert(!m_lockFile);
                m_lockFile = std::make_unique<QLockFile>(m_recoveryFileName + QStringLiteral(".lock"));
                m_lockFile->setStaleLockTime(0); // if the process crashed, QLockFile considers the lock stale regardless of the lock time
                assert(!m_lockFile->isLocked()); // the file name is new here, it can not be locked before
                if (!m_lockFile->tryLock())
                {
                    m_state = State::Failed;
                    m_lockFile.reset();
                    QFile::remove(m_recoveryFileName);
                    m_recoveryFileName.clear();
                    return;
                }
            }
            settings->setValue(m_key, m_recoveryFileName);
            settings->sync();
        }

        if (!m_question)
            startMonitoring(model);
    }

    void prompt(qt_intf_t *p_intf)
    {
        if (!m_question || m_state != State::Usable)
            return;
        Q_UNUSED(p_intf);
        // (made with the interface, before any model: qt.cpp)
        DialogsProvider *provider = DialogsProvider::getInstance();
        if (!provider)
            return;
        // asked in the window of the interface, as its other dialogs (shown
        // once it is loaded); the answer comes later, VLC goes on meanwhile
        provider->showRedesignMessage(m_questionMessage, m_question.get(),
                                      [this](int answer, const QString &) {
            if (m_onAnswer)
            {
                const auto onAnswer = std::move(m_onAnswer);
                m_onAnswer = nullptr;
                onAnswer(answer == RedesignMessage::Accepted);
            }
        });
    }

    ~ModelRecoveryAgent()
    {
        if (m_question || m_state != State::Usable)
            return;

        if (!m_recoveryFileName.isEmpty())
        {
            QFile::remove(m_recoveryFileName);
        }

        assert(m_settings);

        m_settings->sync();

        if (m_settings->value(m_key) == m_recoveryFileName)
        {
            m_settings->remove(m_key);
            m_settings->sync();
        }
    }

private:
    template<class T>
    void startMonitoring(T* model)
    {
        m_timer.setInterval(10000); // 10 seconds
        m_timer.setSingleShot(true);

        QObject::connect(&m_timer, &QTimer::timeout, model, [this, model]() {
            if (m_conditionDismissInitialDirtiness)
            {
                m_conditionDismissInitialDirtiness = false;
                return;
            }

            assert(!m_recoveryFileName.isEmpty());

            if (model->isEmpty())
            {
                QFile::remove(m_recoveryFileName);
                return;
            }

            QString tmpFileName;
            {
                // (read by this user alone: on Linux the folder is everyone's, and a link of the queue may have a login)
                QTemporaryFile file(m_recoveryFileName + QStringLiteral(".XXXXXX"));
                file.setAutoRemove(false);
                if (!file.open())
                    return;
                tmpFileName = file.fileName();
            }

            if (model->serialize(tmpFileName) != VLC_SUCCESS)
            {
                QFile::remove(tmpFileName);
                return;
            }

            QFile::remove(m_recoveryFileName);
            if (!QFile::rename(tmpFileName, m_recoveryFileName))
                QFile::remove(tmpFileName);
            else
            {
                assert(m_settings);
                m_settings->sync();
                if (!m_settings->contains(m_key))
                {
                    m_settings->setValue(m_key, m_recoveryFileName);
                    m_settings->sync();
                }
                else if (m_settings->value(m_key) != m_recoveryFileName)
                {
                    QObject::disconnect(model, nullptr, &m_timer, nullptr);
                    m_timer.stop();
                }
            }
        });

        QObject::connect(model, &T::itemsReset, &m_timer, QOverload<>::of(&QTimer::start));
        QObject::connect(model, &T::itemsAdded, &m_timer, QOverload<>::of(&QTimer::start));
        QObject::connect(model, &T::itemsMoved, &m_timer, QOverload<>::of(&QTimer::start));
        QObject::connect(model, &T::itemsRemoved, &m_timer, QOverload<>::of(&QTimer::start));
        QObject::connect(model, &T::itemsUpdated, &m_timer, QOverload<>::of(&QTimer::start));
    }
};

#endif // MODEL_RECOVERY_AGENT_HPP
