/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QDBusArgument>
#include <QDBusPendingCallWatcher>
#include <QPointer>
#include <QUrl>

#include <qpa/qplatformdialoghelper.h>

namespace Big
{
//* Whether the session's xdg-desktop-portal offers a file chooser. It is
//* asked once the event loop runs and again whenever the portal's bus name
//* changes hands, so a dialog opened later finds the answer waiting.
class FileChooserPortal : public QObject
{
    Q_OBJECT

public:
    FileChooserPortal();

    //* The version of the portal's FileChooser, 0 where there is none. Called
    //* before the portal answered, it waits for the answer, a second at most.
    uint version();

Q_SIGNALS:
    //* The portal left the bus or another process took its name: requests
    //* the old one had open are lost.
    void ownerChanged();

private:
    void follow();
    void ask();

    bool m_following = false;
    QPointer<QDBusPendingCallWatcher> m_answer;
    uint m_version = 0;
};

//* One condition of a file chooser filter, `(us)` on the bus.
struct FileFilterCondition {
    enum Type : uint {
        Glob = 0,
        MimeType = 1,
    };
    uint type = Glob;
    QString pattern;
};

//* A named filter of the file chooser, `(sa(us))` on the bus.
struct FileFilter {
    QString name;
    QList<FileFilterCondition> conditions;
};

//* A file dialog the desktop draws: QFileDialog's request goes to the
//* FileChooser of xdg-desktop-portal, which answers with the chooser of the
//* running desktop, in a process of its own. No toolkit is loaded here for it.
class PortalFileDialog : public QPlatformFileDialogHelper
{
    Q_OBJECT

public:
    explicit PortalFileDialog(FileChooserPortal *portal);
    ~PortalFileDialog() override;

    bool defaultNameFilterDisables() const override
    {
        return false;
    }
    void setDirectory(const QUrl &directory) override
    {
        m_directory = directory;
    }
    QUrl directory() const override
    {
        return m_directory;
    }
    void selectFile(const QUrl &file) override
    {
        m_selectedFiles = {file};
    }
    QList<QUrl> selectedFiles() const override
    {
        return m_selectedFiles;
    }
    void setFilter() override
    {
    }
    void selectMimeTypeFilter(const QString &filter) override
    {
        m_selectedFilter = filter;
    }
    void selectNameFilter(const QString &filter) override
    {
        m_selectedFilter = filter;
    }
    QString selectedMimeTypeFilter() const override;
    QString selectedNameFilter() const override;

    void exec() override;
    //* False, for Qt to show its own dialog, where the portal cannot show this one.
    bool show(Qt::WindowFlags flags, Qt::WindowModality modality, QWindow *parent) override;
    void hide() override;

private Q_SLOTS:
    void requestAnswered(uint response, const QVariantMap &results);

private:
    void readFilters();
    void forgetRequest();

    const QPointer<FileChooserPortal> m_portal;
    QUrl m_directory;
    QList<QUrl> m_selectedFiles;
    //* a name filter or a MIME type, as the program wrote it
    QString m_selectedFilter;
    //* the filters of the open request, as the portal gets them
    QList<FileFilter> m_filters;
    //* the name filter or MIME type each of them stands for
    QStringList m_filterSources;
    //* object path of the request the portal has yet to answer
    QString m_request;
};

}

Q_DECLARE_METATYPE(Big::FileFilterCondition)
Q_DECLARE_METATYPE(Big::FileFilter)
