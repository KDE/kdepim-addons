/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "deletecontactgrouptooljob.h"
#include <Akonadi/ItemDeleteJob>
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>
#include <KContacts/ContactGroup>
#include <KLocalizedString>

DeleteContactGroupToolJob::DeleteContactGroupToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

DeleteContactGroupToolJob::~DeleteContactGroupToolJob() = default;

bool DeleteContactGroupToolJob::canStart() const
{
    return ToolJobBase::canStart() && mItemId >= 0;
}

void DeleteContactGroupToolJob::setItemId(Akonadi::Item::Id itemId)
{
    mItemId = itemId;
}

QString DeleteContactGroupToolJob::invalidArgumentsMessage() const
{
    return i18n("Contact group id must be a positive integer");
}

void DeleteContactGroupToolJob::startJob()
{
    // Fetch the item first to make sure that we only delete a contact group
    auto fetchJob = new Akonadi::ItemFetchJob(Akonadi::Item(mItemId), this);
    fetchJob->fetchScope().fetchFullPayload();
    connect(fetchJob, &KJob::result, this, &DeleteContactGroupToolJob::slotItemFetchResult);
    setCurrentJob(fetchJob);
}

void DeleteContactGroupToolJob::slotItemFetchResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Contact group fetch failed: %1"))) {
        return;
    }
    const Akonadi::Item::List items = qobject_cast<Akonadi::ItemFetchJob *>(job)->items();
    if (items.isEmpty()) {
        finish(i18n("Contact group %1 not found", mItemId), true);
        return;
    }
    const Akonadi::Item &item = items.at(0);
    if (!item.hasPayload<KContacts::ContactGroup>()) {
        finish(i18n("Item %1 is not a contact group", mItemId), true);
        return;
    }

    auto deleteJob = new Akonadi::ItemDeleteJob(item, this);
    deleteJob->setProperty("contactGroupName", item.payload<KContacts::ContactGroup>().name());
    connect(deleteJob, &KJob::result, this, &DeleteContactGroupToolJob::slotItemDeleteResult);
    setCurrentJob(deleteJob);
}

void DeleteContactGroupToolJob::slotItemDeleteResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Contact group deletion failed: %1"))) {
        return;
    }
    finish(i18n("Contact group “%1” deleted (item id: %2)", job->property("contactGroupName").toString(), QString::number(mItemId)));
}

#include "moc_deletecontactgrouptooljob.cpp"
