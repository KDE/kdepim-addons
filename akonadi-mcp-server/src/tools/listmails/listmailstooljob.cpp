/*
   SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "listmailstooljob.h"
#include "mailcommon/mailtoolutils.h"
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/MessageFlags>
#include <Akonadi/MessageParts>
#include <KJob>
#include <KLocalizedString>
#include <KMime/Message>

#include <algorithm>

ListMailsToolJob::ListMailsToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

ListMailsToolJob::~ListMailsToolJob() = default;

bool ListMailsToolJob::canStart() const
{
    return ToolJobBase::canStart() && mFolderId >= 0 && mLimit > 0;
}

void ListMailsToolJob::setFolderId(Akonadi::Collection::Id id)
{
    mFolderId = id;
}

void ListMailsToolJob::setUnreadOnly(bool unreadOnly)
{
    mUnreadOnly = unreadOnly;
}

void ListMailsToolJob::setImportantOnly(bool importantOnly)
{
    mImportantOnly = importantOnly;
}

void ListMailsToolJob::setLimit(int limit)
{
    mLimit = limit;
}

QString ListMailsToolJob::invalidArgumentsMessage() const
{
    return i18n("Folder id must be a positive integer");
}

void ListMailsToolJob::startJob()
{
    // First fetch only the flags of all the mails, the envelopes are fetched for the selected mails only
    auto fetchJob = new Akonadi::ItemFetchJob(Akonadi::Collection(mFolderId), this);
    fetchJob->fetchScope().setCacheOnly(true);
    connect(fetchJob, &KJob::result, this, &ListMailsToolJob::slotFlagsFetchResult);
    setCurrentJob(fetchJob);
}

void ListMailsToolJob::slotFlagsFetchResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Mail folder fetch failed: %1"))) {
        return;
    }
    const Akonadi::Item::List items = qobject_cast<Akonadi::ItemFetchJob *>(job)->items();
    const QString mailMimeType = KMime::Message::mimeType();
    Akonadi::Item::List selectedItems;
    for (const Akonadi::Item &item : items) {
        if (item.mimeType() != mailMimeType) {
            continue;
        }
        ++mMailCount;
        const bool unread = !item.hasFlag(Akonadi::MessageFlags::Seen);
        if (unread) {
            ++mUnreadCount;
        }
        if ((mUnreadOnly && !unread) || (mImportantOnly && !item.hasFlag(Akonadi::MessageFlags::Flagged))) {
            continue;
        }
        selectedItems.append(item);
    }
    mMatchingCount = selectedItems.count();
    if (selectedItems.isEmpty()) {
        finish(i18n("No matching mail in folder %1 (%2 mails, %3 unread)", mFolderId, mMailCount, mUnreadCount));
        return;
    }
    // A higher identifier means a more recently added mail
    std::sort(selectedItems.begin(), selectedItems.end(), [](const Akonadi::Item &left, const Akonadi::Item &right) {
        return left.id() > right.id();
    });
    if (selectedItems.count() > mLimit) {
        selectedItems.resize(mLimit);
    }

    auto fetchJob = new Akonadi::ItemFetchJob(selectedItems, this);
    fetchJob->fetchScope().fetchPayloadPart(Akonadi::MessagePart::Envelope);
    connect(fetchJob, &KJob::result, this, &ListMailsToolJob::slotEnvelopeFetchResult);
    setCurrentJob(fetchJob);
}

void ListMailsToolJob::slotEnvelopeFetchResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Mail fetch failed: %1"))) {
        return;
    }
    const Akonadi::Item::List items = qobject_cast<Akonadi::ItemFetchJob *>(job)->items();
    QList<MailToolUtils::MailSummary> summaries;
    summaries.reserve(items.count());
    for (const Akonadi::Item &item : items) {
        if (std::optional<MailToolUtils::MailSummary> summary = MailToolUtils::mailSummary(item, false)) {
            summaries.append(std::move(*summary));
        }
    }
    const QString header =
        i18n("Folder %1: %2 mails, %3 unread, %4 matching, %5 shown", mFolderId, mMailCount, mUnreadCount, mMatchingCount, summaries.count());
    finish(header + u'\n' + MailToolUtils::formatMailSummaries(summaries, mLimit));
}

#include "moc_listmailstooljob.cpp"
