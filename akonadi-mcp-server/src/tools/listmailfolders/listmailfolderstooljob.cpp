/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "listmailfolderstooljob.h"
#include "common/toolutils.h"
#include <Akonadi/CollectionFetchJob>
#include <Akonadi/CollectionFetchScope>
#include <Akonadi/CollectionStatistics>
#include <KJob>
#include <KLocalizedString>
#include <KMime/Message>
#include <QHash>

using namespace Qt::Literals::StringLiterals;

ListMailFoldersToolJob::ListMailFoldersToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

ListMailFoldersToolJob::~ListMailFoldersToolJob() = default;

void ListMailFoldersToolJob::startJob()
{
    auto fetchJob = new Akonadi::CollectionFetchJob(Akonadi::Collection::root(), Akonadi::CollectionFetchJob::Recursive, this);
    fetchJob->fetchScope().setContentMimeTypes({KMime::Message::mimeType()});
    fetchJob->fetchScope().setIncludeStatistics(true);
    connect(fetchJob, &KJob::result, this, &ListMailFoldersToolJob::slotResult);
    setCurrentJob(fetchJob);
}

void ListMailFoldersToolJob::slotResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Mail folder fetch failed: %1"))) {
        return;
    }
    const Akonadi::Collection::List collections = qobject_cast<Akonadi::CollectionFetchJob *>(job)->collections();
    // Parents (account collections) are needed to build the folder paths
    QHash<Akonadi::Collection::Id, Akonadi::Collection> collectionById;
    collectionById.reserve(collections.count());
    for (const Akonadi::Collection &collection : collections) {
        collectionById.insert(collection.id(), collection);
    }

    QStringList entries;
    entries.reserve(collections.count());
    for (const Akonadi::Collection &collection : collections) {
        if (collection.isVirtual() || !collection.contentMimeTypes().contains(KMime::Message::mimeType())) {
            continue;
        }
        QString entry = u"%1 (folder_id: %2"_s.arg(ToolUtils::collectionPath(collection, collectionById), QString::number(collection.id()));
        if (const qint64 unread = collection.statistics().unreadCount(); unread > 0) {
            entry += u", %1 unread"_s.arg(unread);
        }
        entry += u')';
        if (!(collection.rights() & Akonadi::Collection::CanCreateItem)) {
            entry += u" [read-only]";
        }
        entries.append(entry);
    }
    if (entries.isEmpty()) {
        finish(i18n("No mail folder found"));
    } else {
        entries.sort(Qt::CaseInsensitive);
        finish(entries.join(u'\n'));
    }
}

#include "moc_listmailfolderstooljob.cpp"
