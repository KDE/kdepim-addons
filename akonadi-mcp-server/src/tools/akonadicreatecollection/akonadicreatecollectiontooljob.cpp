/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "akonadicreatecollectiontooljob.h"
#include <Akonadi/CollectionCreateJob>
#include <Akonadi/CollectionFetchJob>
#include <KJob>
#include <KLocalizedString>

AkonadiCreateCollectionToolJob::AkonadiCreateCollectionToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

AkonadiCreateCollectionToolJob::~AkonadiCreateCollectionToolJob() = default;

bool AkonadiCreateCollectionToolJob::canStart() const
{
    return ToolJobBase::canStart() && mParentId >= 0 && !mName.isEmpty();
}

void AkonadiCreateCollectionToolJob::setParentId(Akonadi::Collection::Id id)
{
    mParentId = id;
}

void AkonadiCreateCollectionToolJob::setName(const QString &name)
{
    mName = name;
}

QString AkonadiCreateCollectionToolJob::invalidArgumentsMessage() const
{
    if (mParentId < 0) {
        return i18n("Parent collection id must be a positive integer");
    }
    return i18n("Collection name must not be empty");
}

void AkonadiCreateCollectionToolJob::startJob()
{
    // The new collection inherits the content mime types of its parent
    auto fetchJob = new Akonadi::CollectionFetchJob(Akonadi::Collection(mParentId), Akonadi::CollectionFetchJob::Base, this);
    connect(fetchJob, &KJob::result, this, &AkonadiCreateCollectionToolJob::slotCollectionFetchResult);
    setCurrentJob(fetchJob);
}

void AkonadiCreateCollectionToolJob::slotCollectionFetchResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Collection fetch failed: %1"))) {
        return;
    }
    const Akonadi::Collection::List collections = qobject_cast<Akonadi::CollectionFetchJob *>(job)->collections();
    if (collections.isEmpty()) {
        finish(i18n("Collection %1 not found", mParentId), true);
        return;
    }
    const Akonadi::Collection &parent = collections.at(0);
    if (parent.isVirtual() || !(parent.rights() & Akonadi::Collection::CanCreateCollection)) {
        finish(i18n("Collection %1 does not allow creating sub-collections", mParentId), true);
        return;
    }

    Akonadi::Collection collection;
    collection.setParentCollection(parent);
    collection.setName(mName);
    collection.setContentMimeTypes(parent.contentMimeTypes());
    auto createJob = new Akonadi::CollectionCreateJob(collection, this);
    connect(createJob, &KJob::result, this, &AkonadiCreateCollectionToolJob::slotCollectionCreateResult);
    setCurrentJob(createJob);
}

void AkonadiCreateCollectionToolJob::slotCollectionCreateResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Collection creation failed: %1"))) {
        return;
    }
    const Akonadi::Collection collection = qobject_cast<Akonadi::CollectionCreateJob *>(job)->collection();
    finish(i18n("Collection “%1” created (id: %2) in collection %3", mName, collection.id(), mParentId));
}

#include "moc_akonadicreatecollectiontooljob.cpp"
