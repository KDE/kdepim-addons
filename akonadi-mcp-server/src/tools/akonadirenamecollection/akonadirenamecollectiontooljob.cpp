/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "akonadirenamecollectiontooljob.h"
#include <Akonadi/CollectionFetchJob>
#include <Akonadi/CollectionModifyJob>
#include <Akonadi/EntityDisplayAttribute>
#include <KJob>
#include <KLocalizedString>

AkonadiRenameCollectionToolJob::AkonadiRenameCollectionToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

AkonadiRenameCollectionToolJob::~AkonadiRenameCollectionToolJob() = default;

bool AkonadiRenameCollectionToolJob::canStart() const
{
    return ToolJobBase::canStart() && mCollectionId >= 0 && !mName.isEmpty();
}

void AkonadiRenameCollectionToolJob::setCollectionId(Akonadi::Collection::Id id)
{
    mCollectionId = id;
}

void AkonadiRenameCollectionToolJob::setName(const QString &name)
{
    mName = name;
}

QString AkonadiRenameCollectionToolJob::invalidArgumentsMessage() const
{
    if (mCollectionId < 0) {
        return i18n("Collection id must be a positive integer");
    }
    return i18n("Collection name must not be empty");
}

void AkonadiRenameCollectionToolJob::startJob()
{
    auto fetchJob = new Akonadi::CollectionFetchJob(Akonadi::Collection(mCollectionId), Akonadi::CollectionFetchJob::Base, this);
    connect(fetchJob, &KJob::result, this, &AkonadiRenameCollectionToolJob::slotCollectionFetchResult);
    setCurrentJob(fetchJob);
}

void AkonadiRenameCollectionToolJob::slotCollectionFetchResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Collection fetch failed: %1"))) {
        return;
    }
    const Akonadi::Collection::List collections = qobject_cast<Akonadi::CollectionFetchJob *>(job)->collections();
    if (collections.isEmpty()) {
        finish(i18n("Collection %1 not found", mCollectionId), true);
        return;
    }
    Akonadi::Collection collection = collections.at(0);
    // The top-level collection of a resource is named by the resource itself
    if (collection.isVirtual() || collection.parentCollection() == Akonadi::Collection::root()) {
        finish(i18n("Collection %1 cannot be renamed", mCollectionId), true);
        return;
    }
    if (!(collection.rights() & Akonadi::Collection::CanChangeCollection)) {
        finish(i18n("Collection %1 is read-only", mCollectionId), true);
        return;
    }
    mOldName = collection.displayName();
    if (mOldName == mName) {
        finish(i18n("Collection %1 is already named “%2”", mCollectionId, mName));
        return;
    }

    collection.setName(mName);
    // displayName() prefers the display attribute: keep it in sync
    if (collection.hasAttribute<Akonadi::EntityDisplayAttribute>()) {
        collection.attribute<Akonadi::EntityDisplayAttribute>()->setDisplayName(mName);
    }
    auto modifyJob = new Akonadi::CollectionModifyJob(collection, this);
    connect(modifyJob, &KJob::result, this, &AkonadiRenameCollectionToolJob::slotCollectionModifyResult);
    setCurrentJob(modifyJob);
}

void AkonadiRenameCollectionToolJob::slotCollectionModifyResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Collection rename failed: %1"))) {
        return;
    }
    finish(i18n("Collection %1 renamed from “%2” to “%3”", mCollectionId, mOldName, mName));
}

#include "moc_akonadirenamecollectiontooljob.cpp"
