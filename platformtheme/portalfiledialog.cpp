/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "portalfiledialog.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QMimeDatabase>
#include <QRandomGenerator>
#include <QWindow>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <private/qdesktopunixservices_p.h>
#include <private/qguiapplication_p.h>
#include <qpa/qplatformintegration.h>
#endif

namespace Big
{
namespace
{
Q_LOGGING_CATEGORY(lcPortal, "big-platform-theme.portal", QtWarningMsg)

const QString PortalService = QStringLiteral("org.freedesktop.portal.Desktop");
const QString PortalPath = QStringLiteral("/org/freedesktop/portal/desktop");
const QString FileChooserInterface = QStringLiteral("org.freedesktop.portal.FileChooser");
const QString RequestInterface = QStringLiteral("org.freedesktop.portal.Request");
// A portal that takes longer counts as absent until its name appears on the bus.
constexpr int AnswerTimeoutMs = 1000;
// The FileChooser version that brought the choice of a directory.
constexpr uint DirectoryVersion = 3;

// What the portal needs to keep its chooser above `parent`.
QString parentWindowIdentifier(QWindow *parent)
{
    if (!parent) {
        return QString();
    }
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    // On Wayland the handle comes from the compositor, which only Qt's own
    // platform services can ask.
    auto services = dynamic_cast<QDesktopUnixServices *>(QGuiApplicationPrivate::platformIntegration()->services());
    return services ? services->portalWindowIdentifier(parent) : QString();
#else
    return QGuiApplication::platformName() == QLatin1String("xcb") ? QLatin1String("x11:") + QString::number(parent->winId(), 16) : QString();
#endif
}

QByteArray portalPath(const QString &localFile)
{
    // A byte string on the bus, zero terminated.
    return QFile::encodeName(localFile).append('\0');
}
}

QDBusArgument &operator<<(QDBusArgument &argument, const FileFilterCondition &condition)
{
    argument.beginStructure();
    argument << condition.type << condition.pattern;
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, FileFilterCondition &condition)
{
    argument.beginStructure();
    argument >> condition.type >> condition.pattern;
    argument.endStructure();
    return argument;
}

QDBusArgument &operator<<(QDBusArgument &argument, const FileFilter &filter)
{
    argument.beginStructure();
    argument << filter.name << filter.conditions;
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, FileFilter &filter)
{
    argument.beginStructure();
    argument >> filter.name >> filter.conditions;
    argument.endStructure();
    return argument;
}

FileChooserPortal::FileChooserPortal()
{
    // Queued, so the bus is reached after the application is built.
    QMetaObject::invokeMethod(this, &FileChooserPortal::follow, Qt::QueuedConnection);
}

void FileChooserPortal::follow()
{
    if (m_following) {
        return;
    }
    m_following = true;
    auto owner = new QDBusServiceWatcher(PortalService, QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(owner, &QDBusServiceWatcher::serviceOwnerChanged, this, [this](const QString &, const QString &, const QString &newOwner) {
        Q_EMIT ownerChanged();
        if (newOwner.isEmpty()) {
            delete m_answer;
            m_version = 0;
        } else {
            ask();
        }
    });
    ask();
}

void FileChooserPortal::ask()
{
    QDBusMessage get = QDBusMessage::createMethodCall(PortalService, PortalPath, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"));
    get << FileChooserInterface << QStringLiteral("version");
    delete m_answer;
    m_answer = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(get, AnswerTimeoutMs), this);
    connect(m_answer, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *answer) {
        // An error, as from a portal without the interface, leaves no chooser.
        const QDBusPendingReply<QDBusVariant> reply = *answer;
        m_version = reply.isValid() ? reply.value().variant().toUInt() : 0;
        m_answer.clear();
        answer->deleteLater();
    });
}

uint FileChooserPortal::version()
{
    follow();
    if (m_answer) {
        m_answer->waitForFinished();
    }
    return m_version;
}

PortalFileDialog::PortalFileDialog(FileChooserPortal *portal)
    : m_portal(portal)
{
    qDBusRegisterMetaType<FileFilterCondition>();
    qDBusRegisterMetaType<QList<FileFilterCondition>>();
    qDBusRegisterMetaType<FileFilter>();
    qDBusRegisterMetaType<QList<FileFilter>>();

    // A portal that leaves the bus takes its chooser with it and will never
    // answer; without this the dialog, and a program waiting on it, stay open.
    connect(portal, &FileChooserPortal::ownerChanged, this, [this] {
        if (!m_request.isEmpty()) {
            forgetRequest();
            Q_EMIT reject();
        }
    });
}

PortalFileDialog::~PortalFileDialog()
{
    hide();
}

QString PortalFileDialog::selectedMimeTypeFilter() const
{
    return options()->mimeTypeFilters().isEmpty() ? QString() : m_selectedFilter;
}

QString PortalFileDialog::selectedNameFilter() const
{
    return options()->mimeTypeFilters().isEmpty() ? m_selectedFilter : QString();
}

void PortalFileDialog::exec()
{
    // QDialog::exec() relies on this returning only once the dialog is done.
    QEventLoop loop;
    connect(this, &QPlatformDialogHelper::accept, &loop, &QEventLoop::quit);
    connect(this, &QPlatformDialogHelper::reject, &loop, &QEventLoop::quit);
    connect(this, &QObject::destroyed, &loop, &QEventLoop::quit);
    loop.exec();
}

void PortalFileDialog::readFilters()
{
    m_filters.clear();
    m_filterSources.clear();
    const QStringList mimeTypes = options()->mimeTypeFilters();
    for (const QString &mimeType : mimeTypes) {
        const QString comment = QMimeDatabase().mimeTypeForName(mimeType).comment();
        m_filters.append({comment.isEmpty() ? mimeType : comment, {{FileFilterCondition::MimeType, mimeType}}});
        m_filterSources.append(mimeType);
    }
    if (!mimeTypes.isEmpty()) {
        return;
    }

    const QStringList nameFilters = options()->nameFilters();
    for (const QString &nameFilter : nameFilters) {
        // "Images (*.png *.jpg)": the label the person reads, then the globs.
        FileFilter filter;
        const auto globs = nameFilter.indexOf(QLatin1Char('('));
        filter.name = (globs > 0 ? nameFilter.left(globs) : nameFilter).trimmed();
        const QStringList patterns = cleanFilterList(nameFilter);
        for (const QString &pattern : patterns) {
            filter.conditions.append({FileFilterCondition::Glob, pattern});
        }
        if (!filter.conditions.isEmpty()) {
            m_filters.append(filter);
            m_filterSources.append(nameFilter);
        }
    }
}

bool PortalFileDialog::show(Qt::WindowFlags, Qt::WindowModality modality, QWindow *parent)
{
    // Not const: Qt left isLabelExplicitlySet() without the qualifier.
    QFileDialogOptions &chosen = *options();
    const bool directory = chosen.fileMode() == QFileDialogOptions::Directory || chosen.fileMode() == QFileDialogOptions::DirectoryOnly;
    const uint version = m_portal ? m_portal->version() : 0;
    if (version == 0 || (directory && version < DirectoryVersion)) {
        return false;
    }
    hide();

    const bool save = chosen.acceptMode() == QFileDialogOptions::AcceptSave;
    QVariantMap request;
    request.insert(QStringLiteral("modal"), modality != Qt::NonModal);
    if (chosen.isLabelExplicitlySet(QFileDialogOptions::Accept)) {
        request.insert(QStringLiteral("accept_label"), chosen.labelText(QFileDialogOptions::Accept));
    }
    const QUrl folder = m_directory.isEmpty() ? chosen.initialDirectory() : m_directory;
    if (folder.isLocalFile()) {
        request.insert(QStringLiteral("current_folder"), portalPath(folder.toLocalFile()));
    }
    if (save) {
        const QUrl file = m_selectedFiles.isEmpty() ? chosen.initiallySelectedFiles().value(0) : m_selectedFiles.constFirst();
        if (!file.fileName().isEmpty()) {
            request.insert(QStringLiteral("current_name"), file.fileName());
        }
        // The portal preselects only a file that exists.
        if (file.isLocalFile() && QFileInfo::exists(file.toLocalFile())) {
            request.insert(QStringLiteral("current_file"), portalPath(file.toLocalFile()));
        }
    } else {
        request.insert(QStringLiteral("multiple"), chosen.fileMode() == QFileDialogOptions::ExistingFiles);
        request.insert(QStringLiteral("directory"), directory);
    }

    readFilters();
    if (!m_filters.isEmpty()) {
        request.insert(QStringLiteral("filters"), QVariant::fromValue(m_filters));
        if (m_selectedFilter.isEmpty()) {
            m_selectedFilter = chosen.mimeTypeFilters().isEmpty() ? chosen.initiallySelectedNameFilter() : chosen.initiallySelectedMimeTypeFilter();
        }
        const int selected = m_filterSources.indexOf(m_selectedFilter);
        if (selected >= 0) {
            request.insert(QStringLiteral("current_filter"), QVariant::fromValue(m_filters.at(selected)));
        }
    }

    // The portal answers on an object whose path follows from the caller's bus
    // name and this token, so the answer can be awaited before the call goes
    // out. Naming the portal's service has QtDBus drop a Response that any
    // other program on the bus sends.
    QDBusConnection bus = QDBusConnection::sessionBus();
    const QString token = QStringLiteral("big%1").arg(QRandomGenerator::global()->generate());
    request.insert(QStringLiteral("handle_token"), token);
    const QString caller = bus.baseService().mid(1).replace(QLatin1Char('.'), QLatin1Char('_'));
    m_request = PortalPath + QStringLiteral("/request/") + caller + QLatin1Char('/') + token;
    bus.connect(PortalService, m_request, RequestInterface, QStringLiteral("Response"), this, SLOT(requestAnswered(uint, QVariantMap)));

    QDBusMessage call =
        QDBusMessage::createMethodCall(PortalService, PortalPath, FileChooserInterface, save ? QStringLiteral("SaveFile") : QStringLiteral("OpenFile"));
    call << parentWindowIdentifier(parent) << chosen.windowTitle() << request;
    auto answer = new QDBusPendingCallWatcher(bus.asyncCall(call), this);
    connect(answer, &QDBusPendingCallWatcher::finished, this, [this, request = m_request](QDBusPendingCallWatcher *answer) {
        answer->deleteLater();
        if (answer->isError() && request == m_request) {
            qCWarning(lcPortal) << "The portal refused the file dialog:" << answer->error().name();
            forgetRequest();
            Q_EMIT reject();
        }
    });
    return true;
}

void PortalFileDialog::hide()
{
    if (m_request.isEmpty()) {
        return;
    }
    // Closed by the program: the portal takes its chooser off the screen.
    QDBusConnection::sessionBus().call(QDBusMessage::createMethodCall(PortalService, m_request, RequestInterface, QStringLiteral("Close")), QDBus::NoBlock);
    forgetRequest();
}

void PortalFileDialog::forgetRequest()
{
    QDBusConnection::sessionBus()
        .disconnect(PortalService, m_request, RequestInterface, QStringLiteral("Response"), this, SLOT(requestAnswered(uint, QVariantMap)));
    m_request.clear();
}

void PortalFileDialog::requestAnswered(uint response, const QVariantMap &results)
{
    forgetRequest();
    QList<QUrl> files;
    const QStringList uris = results.value(QStringLiteral("uris")).toStringList();
    for (const QString &uri : uris) {
        const QUrl file(uri);
        if (file.isValid() && !file.isEmpty()) {
            files.append(file);
        }
    }
    // 0 is the person's choice; 1 a cancelled chooser, 2 one that failed.
    if (response != 0 || files.isEmpty()) {
        Q_EMIT reject();
        return;
    }
    m_selectedFiles = files;
    m_directory = files.constFirst().adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash);

    // The filter the person left chosen, told apart by its label.
    const auto currentFilter = results.value(QStringLiteral("current_filter")).value<QDBusArgument>();
    if (currentFilter.currentSignature() == QLatin1String("(sa(us))")) {
        const QString name = qdbus_cast<FileFilter>(currentFilter).name;
        for (int index = 0; index < m_filters.size(); ++index) {
            if (m_filters.at(index).name == name) {
                m_selectedFilter = m_filterSources.at(index);
            }
        }
    }
    Q_EMIT accept();
}

}
