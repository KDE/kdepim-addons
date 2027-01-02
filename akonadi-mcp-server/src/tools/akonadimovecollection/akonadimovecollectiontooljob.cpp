/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "akonadimovecollectiontooljob.h"
#include <Akonadi/CollectionFetchJob>
#include <Akonadi/CollectionFetchScope>
#include <Akonadi/CollectionMoveJob>
#include <Akonadi/SpecialCollectionAttribute>
#include <KJob>
#include <KLocalizedString>
#include <algorithm>

AkonadiMoveCollectionToolJob::AkonadiMoveCollectionToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

AkonadiMoveCollectionToolJob::~AkonadiMoveCollectionToolJob() = default;

bool AkonadiMoveCollectionToolJob::canStart() const
{
    return ToolJobBase::canStart() && mCollectionId >= 0 && mParentId >= 0 && mCollectionId != mParentId;
}

void AkonadiMoveCollectionToolJob::setCollectionId(Akonadi::Collection::Id id)
{
    mCollectionId = id;
}

void AkonadiMoveCollectionToolJob::setParentId(Akonadi::Collection::Id id)
{
    mParentId = id;
}

QString AkonadiMoveCollectionToolJob::invalidArgumentsMessage() const
{
    if (mCollectionId < 0) {
        return i18n("Collection id must be a positive integer");
    }
    if (mParentId < 0) {
        return i18n("Parent collection id must be a positive integer");
    }
    return i18n("A collection cannot be moved into itself");
}

void AkonadiMoveCollectionToolJob::startJob()
{
    // Ancestors of the destination are needed to refuse a move into a sub-collection of the source
    auto fetchJob = new Akonadi::CollectionFetchJob(Akonadi::Collection::List{Akonadi::Collection(mCollectionId), Akonadi::Collection(mParentId)},
                                                    Akonadi::CollectionFetchJob::Base,
                                                    this);
    fetchJob->fetchScope().setAncestorRetrieval(Akonadi::CollectionFetchScope::All);
    connect(fetchJob, &KJob::result, this, &AkonadiMoveCollectionToolJob::slotCollectionFetchResult);
    setCurrentJob(fetchJob);
}

void AkonadiMoveCollectionToolJob::slotCollectionFetchResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Collection fetch failed: %1"))) {
        return;
    }
    const Akonadi::Collection::List collections = qobject_cast<Akonadi::CollectionFetchJob *>(job)->collections();
    const auto findCollection = [&collections](Akonadi::Collection::Id id) {
        return std::find_if(collections.cbegin(), collections.cend(), [id](const Akonadi::Collection &collection) {
            return collection.id() == id;
        });
    };
    const auto collectionIt = findCollection(mCollectionId);
    if (collectionIt == collections.cend()) {
        finish(i18n("Collection %1 not found", mCollectionId), true);
        return;
    }
    const auto parentIt = findCollection(mParentId);
    if (parentIt == collections.cend()) {
        finish(i18n("Collection %1 not found", mParentId), true);
        return;
    }
    const Akonadi::Collection &collection = *collectionIt;
    const Akonadi::Collection &parent = *parentIt;

    // The top-level collection of a resource belongs to the resource
    if (collection.isVirtual() || collection.parentCollection() == Akonadi::Collection::root()) {
        finish(i18n("Collection %1 cannot be moved", mCollectionId), true);
        return;
    }
    // Inbox, outbox, sent-mail, trash… are needed by the applications
    if (collection.hasAttribute<Akonadi::SpecialCollectionAttribute>()) {
        finish(i18n("Collection %1 is a special collection and cannot be moved", mCollectionId), true);
        return;
    }
    if (!(collection.rights() & Akonadi::Collection::CanDeleteCollection)) {
        finish(i18n("Collection %1 is read-only", mCollectionId), true);
        return;
    }
    if (parent.isVirtual() || !(parent.rights() & Akonadi::Collection::CanCreateCollection)) {
        finish(i18n("Collection %1 does not allow creating sub-collections", mParentId), true);
        return;
    }
    for (Akonadi::Collection ancestor = parent.parentCollection(); ancestor.isValid() && ancestor != Akonadi::Collection::root();
         ancestor = ancestor.parentCollection()) {
        if (ancestor.id() == mCollectionId) {
            finish(i18n("Collection %1 cannot be moved into its own sub-collection %2", mCollectionId, mParentId), true);
            return;
        }
    }
    // Refuse to move a calendar into a mail folder and the like
    const QStringList parentMimeTypes = parent.contentMimeTypes();
    const QStringList collectionMimeTypes = collection.contentMimeTypes();
    const bool compatible = std::any_of(collectionMimeTypes.cbegin(), collectionMimeTypes.cend(), [&parentMimeTypes](const QString &mimeType) {
        return mimeType != Akonadi::Collection::mimeType() && parentMimeTypes.contains(mimeType);
    });
    if (!compatible) {
        finish(i18n("Collection %1 does not accept the content of collection %2", mParentId, mCollectionId), true);
        return;
    }

    mName = collection.displayName();
    mParentName = parent.displayName();
    if (collection.parentCollection().id() == mParentId) {
        finish(i18n("Collection “%1” is already in collection “%2”", mName, mParentName));
        return;
    }

    auto moveJob = new Akonadi::CollectionMoveJob(collection, parent, this);
    connect(moveJob, &KJob::result, this, &AkonadiMoveCollectionToolJob::slotCollectionMoveResult);
    setCurrentJob(moveJob);
}

void AkonadiMoveCollectionToolJob::slotCollectionMoveResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Collection move failed: %1"))) {
        return;
    }
    finish(i18n("Collection “%1” (id: %2) moved to collection “%3” (id: %4)", mName, mCollectionId, mParentName, mParentId));
}

#include "moc_akonadimovecollectiontooljob.cpp"
