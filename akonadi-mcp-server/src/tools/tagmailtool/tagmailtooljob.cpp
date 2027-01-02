/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "tagmailtooljob.h"
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/ItemModifyJob>
#include <KLocalizedString>

TagMailToolJob::TagMailToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

TagMailToolJob::~TagMailToolJob() = default;

bool TagMailToolJob::canStart() const
{
    return ToolJobBase::canStart() && mItemId >= 0 && (!mAddTagIds.isEmpty() || !mRemoveTagIds.isEmpty());
}

void TagMailToolJob::setItemId(qint64 newItemId)
{
    mItemId = newItemId;
}

void TagMailToolJob::setAddTagIds(const QList<Akonadi::Tag::Id> &ids)
{
    mAddTagIds = ids;
}

void TagMailToolJob::setRemoveTagIds(const QList<Akonadi::Tag::Id> &ids)
{
    mRemoveTagIds = ids;
}

QString TagMailToolJob::invalidArgumentsMessage() const
{
    return i18n("Mail id must be a positive integer and at least one tag must be given");
}

void TagMailToolJob::startJob()
{
    auto fetchJob = new Akonadi::ItemFetchJob(Akonadi::Item(mItemId), this);
    fetchJob->fetchScope().fetchFullPayload(false);
    fetchJob->fetchScope().setFetchTags(true);
    connect(fetchJob, &KJob::result, this, &TagMailToolJob::slotItemFetchResult);
    setCurrentJob(fetchJob);
}

void TagMailToolJob::slotItemFetchResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Mail fetch failed: %1"))) {
        return;
    }
    const Akonadi::Item::List items = qobject_cast<Akonadi::ItemFetchJob *>(job)->items();
    if (items.isEmpty()) {
        finish(i18n("Mail %1 not found", mItemId), true);
        return;
    }
    Akonadi::Item item = items.at(0);
    for (const Akonadi::Tag::Id id : std::as_const(mAddTagIds)) {
        item.setTag(Akonadi::Tag(id));
    }
    for (const Akonadi::Tag::Id id : std::as_const(mRemoveTagIds)) {
        item.clearTag(Akonadi::Tag(id));
    }
    auto modifyJob = new Akonadi::ItemModifyJob(item, this);
    modifyJob->setIgnorePayload(true);
    connect(modifyJob, &KJob::result, this, &TagMailToolJob::slotItemModifyResult);
    setCurrentJob(modifyJob);
}

void TagMailToolJob::slotItemModifyResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Mail tag modification failed: %1"))) {
        return;
    }
    finish(i18n("Tags of mail %1 modified", mItemId));
}

#include "moc_tagmailtooljob.cpp"
