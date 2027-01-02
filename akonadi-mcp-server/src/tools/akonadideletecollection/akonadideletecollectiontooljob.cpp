/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "akonadideletecollectiontooljob.h"
#include <Akonadi/CollectionDeleteJob>
#include <Akonadi/CollectionFetchJob>
#include <Akonadi/SpecialCollectionAttribute>
#include <KJob>
#include <KLocalizedString>

AkonadiDeleteCollectionToolJob::AkonadiDeleteCollectionToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

AkonadiDeleteCollectionToolJob::~AkonadiDeleteCollectionToolJob() = default;

bool AkonadiDeleteCollectionToolJob::canStart() const
{
    return ToolJobBase::canStart() && mCollectionId >= 0;
}

void AkonadiDeleteCollectionToolJob::setCollectionId(Akonadi::Collection::Id id)
{
    mCollectionId = id;
}

QString AkonadiDeleteCollectionToolJob::invalidArgumentsMessage() const
{
    return i18n("Collection id must be a positive integer");
}

void AkonadiDeleteCollectionToolJob::startJob()
{
    // Fetch the collection first to check it can be deleted and to report its name
    auto fetchJob = new Akonadi::CollectionFetchJob(Akonadi::Collection(mCollectionId), Akonadi::CollectionFetchJob::Base, this);
    connect(fetchJob, &KJob::result, this, &AkonadiDeleteCollectionToolJob::slotCollectionFetchResult);
    setCurrentJob(fetchJob);
}

void AkonadiDeleteCollectionToolJob::slotCollectionFetchResult(KJob *job)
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
    // The top-level collection of a resource belongs to the resource: remove the resource instead
    if (collection.isVirtual() || collection.parentCollection() == Akonadi::Collection::root()) {
        finish(i18n("Collection %1 cannot be deleted", mCollectionId), true);
        return;
    }
    // Inbox, outbox, sent-mail, trash… are needed by the applications
    if (collection.hasAttribute<Akonadi::SpecialCollectionAttribute>()) {
        finish(i18n("Collection %1 is a special collection and cannot be deleted", mCollectionId), true);
        return;
    }
    if (!(collection.rights() & Akonadi::Collection::CanDeleteCollection)) {
        finish(i18n("Collection %1 is read-only", mCollectionId), true);
        return;
    }
    mName = collection.displayName();
    auto deleteJob = new Akonadi::CollectionDeleteJob(collection, this);
    connect(deleteJob, &KJob::result, this, &AkonadiDeleteCollectionToolJob::slotCollectionDeleteResult);
    setCurrentJob(deleteJob);
}

void AkonadiDeleteCollectionToolJob::slotCollectionDeleteResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Collection deletion failed: %1"))) {
        return;
    }
    finish(i18n("Collection “%1” (id: %2) deleted", mName, mCollectionId));
}

#include "moc_akonadideletecollectiontooljob.cpp"
