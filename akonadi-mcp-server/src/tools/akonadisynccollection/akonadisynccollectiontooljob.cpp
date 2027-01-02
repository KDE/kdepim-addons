/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "akonadisynccollectiontooljob.h"
#include <Akonadi/AgentInstance>
#include <Akonadi/AgentManager>
#include <Akonadi/CollectionFetchJob>
#include <KJob>
#include <KLocalizedString>

AkonadiSyncCollectionToolJob::AkonadiSyncCollectionToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

AkonadiSyncCollectionToolJob::~AkonadiSyncCollectionToolJob() = default;

bool AkonadiSyncCollectionToolJob::canStart() const
{
    return ToolJobBase::canStart() && mCollectionId >= 0;
}

void AkonadiSyncCollectionToolJob::setCollectionId(Akonadi::Collection::Id id)
{
    mCollectionId = id;
}

void AkonadiSyncCollectionToolJob::setRecursive(bool recursive)
{
    mRecursive = recursive;
}

QString AkonadiSyncCollectionToolJob::invalidArgumentsMessage() const
{
    return i18n("Collection id must be a positive integer");
}

void AkonadiSyncCollectionToolJob::startJob()
{
    // synchronizeCollection() needs the owning resource of the collection
    auto fetchJob = new Akonadi::CollectionFetchJob(Akonadi::Collection(mCollectionId), Akonadi::CollectionFetchJob::Base, this);
    connect(fetchJob, &KJob::result, this, &AkonadiSyncCollectionToolJob::slotCollectionFetchResult);
    setCurrentJob(fetchJob);
}

void AkonadiSyncCollectionToolJob::slotCollectionFetchResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Collection fetch failed: %1"))) {
        return;
    }
    const Akonadi::Collection::List collections = qobject_cast<Akonadi::CollectionFetchJob *>(job)->collections();
    if (collections.isEmpty()) {
        finish(i18n("Collection %1 not found", mCollectionId), true);
        return;
    }
    const Akonadi::Collection &collection = collections.at(0);
    if (collection.isVirtual() || collection.resource().isEmpty()) {
        finish(i18n("Collection %1 cannot be synchronized", mCollectionId), true);
        return;
    }
    if (!Akonadi::AgentManager::self()->instance(collection.resource()).isOnline()) {
        finish(i18n("Akonadi resource %1 of collection %2 is offline", collection.resource(), mCollectionId), true);
        return;
    }
    Akonadi::AgentManager::self()->synchronizeCollection(collection, mRecursive);
    finish(i18n("Synchronization of collection %1 started", mCollectionId));
}

#include "moc_akonadisynccollectiontooljob.cpp"
