/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "updatecontactgrouptooljob.h"
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/ItemModifyJob>
#include <KContacts/Addressee>
#include <KContacts/ContactGroup>
#include <KLocalizedString>
#include <algorithm>

namespace
{
// Returns the email part of "Name <email>" or of a bare email
[[nodiscard]] QString emailFromString(const QString &rawEmail, QString *fullName = nullptr)
{
    QString name;
    QString email;
    KContacts::Addressee::parseEmailAddress(rawEmail, name, email);
    if (fullName) {
        *fullName = name;
    }
    return email;
}

[[nodiscard]] int contactReferenceIndex(const KContacts::ContactGroup &contactGroup, Akonadi::Item::Id id)
{
    // Akonadi stores the item id as uid of the reference (see Akonadi::ContactGroupExpandJob)
    const QString uid = QString::number(id);
    for (int i = 0, total = contactGroup.contactReferenceCount(); i < total; ++i) {
        if (contactGroup.contactReference(i).uid() == uid) {
            return i;
        }
    }
    return -1;
}

[[nodiscard]] int dataIndex(const KContacts::ContactGroup &contactGroup, const QString &email)
{
    for (int i = 0, total = contactGroup.dataCount(); i < total; ++i) {
        if (contactGroup.data(i).email().compare(email, Qt::CaseInsensitive) == 0) {
            return i;
        }
    }
    return -1;
}
}

bool UpdateContactGroupToolJob::ContactGroupChanges::isEmpty() const
{
    return !name && addContactIds.isEmpty() && removeContactIds.isEmpty() && addEmails.isEmpty() && removeEmails.isEmpty();
}

UpdateContactGroupToolJob::UpdateContactGroupToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

UpdateContactGroupToolJob::~UpdateContactGroupToolJob() = default;

bool UpdateContactGroupToolJob::canStart() const
{
    return ToolJobBase::canStart() && mItemId >= 0 && !mChanges.isEmpty();
}

void UpdateContactGroupToolJob::setItemId(Akonadi::Item::Id itemId)
{
    mItemId = itemId;
}

void UpdateContactGroupToolJob::setChanges(const ContactGroupChanges &changes)
{
    mChanges = changes;
}

QString UpdateContactGroupToolJob::invalidArgumentsMessage() const
{
    if (mItemId < 0) {
        return i18n("Contact group id must be a positive integer");
    }
    return i18n("No field to update");
}

void UpdateContactGroupToolJob::startJob()
{
    const QStringList emails = mChanges.addEmails + mChanges.removeEmails;
    for (const QString &rawEmail : emails) {
        if (emailFromString(rawEmail).isEmpty()) {
            finish(i18n("Invalid email address “%1”", rawEmail), true);
            return;
        }
    }

    if (mChanges.addContactIds.isEmpty()) {
        fetchContactGroup();
        return;
    }
    // Fetch the new members first to make sure that they are contacts
    Akonadi::Item::List items;
    items.reserve(mChanges.addContactIds.count());
    for (const Akonadi::Item::Id id : std::as_const(mChanges.addContactIds)) {
        items.append(Akonadi::Item(id));
    }
    auto fetchJob = new Akonadi::ItemFetchJob(items, this);
    fetchJob->fetchScope().fetchFullPayload();
    connect(fetchJob, &KJob::result, this, &UpdateContactGroupToolJob::slotContactFetchResult);
    setCurrentJob(fetchJob);
}

void UpdateContactGroupToolJob::slotContactFetchResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Contact fetch failed: %1"))) {
        return;
    }
    const Akonadi::Item::List items = qobject_cast<Akonadi::ItemFetchJob *>(job)->items();
    for (const Akonadi::Item::Id id : std::as_const(mChanges.addContactIds)) {
        const auto it = std::find_if(items.cbegin(), items.cend(), [id](const Akonadi::Item &item) {
            return item.id() == id;
        });
        if (it == items.cend()) {
            finish(i18n("Contact %1 not found", id), true);
            return;
        }
        if (!it->hasPayload<KContacts::Addressee>()) {
            finish(i18n("Item %1 is not a contact", id), true);
            return;
        }
    }
    fetchContactGroup();
}

void UpdateContactGroupToolJob::fetchContactGroup()
{
    auto fetchJob = new Akonadi::ItemFetchJob(Akonadi::Item(mItemId), this);
    fetchJob->fetchScope().fetchFullPayload();
    connect(fetchJob, &KJob::result, this, &UpdateContactGroupToolJob::slotContactGroupFetchResult);
    setCurrentJob(fetchJob);
}

void UpdateContactGroupToolJob::slotContactGroupFetchResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Contact group fetch failed: %1"))) {
        return;
    }
    const Akonadi::Item::List items = qobject_cast<Akonadi::ItemFetchJob *>(job)->items();
    if (items.isEmpty()) {
        finish(i18n("Contact group %1 not found", mItemId), true);
        return;
    }
    Akonadi::Item item = items.at(0);
    if (!item.hasPayload<KContacts::ContactGroup>()) {
        finish(i18n("Item %1 is not a contact group", mItemId), true);
        return;
    }
    auto contactGroup = item.payload<KContacts::ContactGroup>();
    if (!applyChanges(contactGroup)) {
        return;
    }
    item.setPayload<KContacts::ContactGroup>(contactGroup);

    auto modifyJob = new Akonadi::ItemModifyJob(item, this);
    modifyJob->setProperty("contactGroupName", contactGroup.name());
    modifyJob->setProperty("memberCount", contactGroup.count());
    connect(modifyJob, &KJob::result, this, &UpdateContactGroupToolJob::slotItemModifyResult);
    setCurrentJob(modifyJob);
}

void UpdateContactGroupToolJob::slotItemModifyResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Contact group modification failed: %1"))) {
        return;
    }
    finish(i18np("Contact group “%2” with %1 member updated (item id: %3)",
                 "Contact group “%2” with %1 members updated (item id: %3)",
                 job->property("memberCount").toInt(),
                 job->property("contactGroupName").toString(),
                 QString::number(mItemId)));
}

bool UpdateContactGroupToolJob::applyChanges(KContacts::ContactGroup &contactGroup)
{
    if (mChanges.name) {
        contactGroup.setName(*mChanges.name);
    }
    // Removals are applied first so that a member can be replaced in one call
    for (const Akonadi::Item::Id id : std::as_const(mChanges.removeContactIds)) {
        const int index = contactReferenceIndex(contactGroup, id);
        if (index < 0) {
            finish(i18n("Contact %1 is not a member of the contact group", id), true);
            return false;
        }
        contactGroup.remove(contactGroup.contactReference(index));
    }
    for (const QString &rawEmail : std::as_const(mChanges.removeEmails)) {
        const int index = dataIndex(contactGroup, emailFromString(rawEmail));
        if (index < 0) {
            finish(i18n("Email address “%1” is not a member of the contact group", rawEmail), true);
            return false;
        }
        contactGroup.remove(contactGroup.data(index));
    }
    // Members which are already in the group are skipped
    for (const Akonadi::Item::Id id : std::as_const(mChanges.addContactIds)) {
        if (contactReferenceIndex(contactGroup, id) < 0) {
            contactGroup.append(KContacts::ContactGroup::ContactReference(QString::number(id)));
        }
    }
    for (const QString &rawEmail : std::as_const(mChanges.addEmails)) {
        QString fullName;
        const QString email = emailFromString(rawEmail, &fullName);
        if (dataIndex(contactGroup, email) < 0) {
            contactGroup.append(KContacts::ContactGroup::Data(fullName, email));
        }
    }
    return true;
}

#include "moc_updatecontactgrouptooljob.cpp"
