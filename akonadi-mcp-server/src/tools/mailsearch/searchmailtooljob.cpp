/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "searchmailtooljob.h"
#include "mailcommon/mailtoolutils.h"
#include <Akonadi/ItemFetchScope>
#include <Akonadi/ItemSearchJob>
#include <Akonadi/MessageFlags>
#include <Akonadi/MessageParts>
#include <Akonadi/SearchQuery>
#include <KJob>
#include <KLocalizedString>
#include <KMime/Message>

using namespace Qt::Literals::StringLiterals;

SearchMailToolJob::SearchMailToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

SearchMailToolJob::~SearchMailToolJob() = default;

void SearchMailToolJob::setSearchString(const QString &str)
{
    mSearchString = str;
}

void SearchMailToolJob::setSearchField(SearchField field)
{
    mSearchField = field;
}

void SearchMailToolJob::setLimit(int limit)
{
    mLimit = limit;
}

void SearchMailToolJob::setFolderIds(const QList<Akonadi::Collection::Id> &folderIds)
{
    mFolderIds = folderIds;
}

void SearchMailToolJob::setRecursive(bool recursive)
{
    mRecursive = recursive;
}

void SearchMailToolJob::setHasAttachment(bool hasAttachment)
{
    mHasAttachment = hasAttachment;
}

bool SearchMailToolJob::canStart() const
{
    return ToolJobBase::canStart() && !mSearchString.isEmpty() && mLimit > 0;
}

QString SearchMailToolJob::invalidArgumentsMessage() const
{
    return i18n("Search string must be a non-empty string");
}

void SearchMailToolJob::startJob()
{
    Akonadi::SearchTerm textTerm(Akonadi::SearchTerm::RelOr);
    switch (mSearchField) {
    case SearchField::All:
        textTerm.addSubTerm(Akonadi::EmailSearchTerm(Akonadi::EmailSearchTerm::Subject, mSearchString, Akonadi::SearchTerm::CondContains));
        textTerm.addSubTerm(Akonadi::EmailSearchTerm(Akonadi::EmailSearchTerm::HeaderFrom, mSearchString, Akonadi::SearchTerm::CondContains));
        textTerm.addSubTerm(Akonadi::EmailSearchTerm(Akonadi::EmailSearchTerm::HeaderTo, mSearchString, Akonadi::SearchTerm::CondContains));
        textTerm.addSubTerm(Akonadi::EmailSearchTerm(Akonadi::EmailSearchTerm::HeaderCC, mSearchString, Akonadi::SearchTerm::CondContains));
        textTerm.addSubTerm(Akonadi::EmailSearchTerm(Akonadi::EmailSearchTerm::Body, mSearchString, Akonadi::SearchTerm::CondContains));
        break;
    case SearchField::Subject:
        textTerm.addSubTerm(Akonadi::EmailSearchTerm(Akonadi::EmailSearchTerm::Subject, mSearchString, Akonadi::SearchTerm::CondContains));
        break;
    case SearchField::From:
        textTerm.addSubTerm(Akonadi::EmailSearchTerm(Akonadi::EmailSearchTerm::HeaderFrom, mSearchString, Akonadi::SearchTerm::CondContains));
        break;
    case SearchField::To:
        textTerm.addSubTerm(Akonadi::EmailSearchTerm(Akonadi::EmailSearchTerm::HeaderTo, mSearchString, Akonadi::SearchTerm::CondContains));
        textTerm.addSubTerm(Akonadi::EmailSearchTerm(Akonadi::EmailSearchTerm::HeaderCC, mSearchString, Akonadi::SearchTerm::CondContains));
        break;
    case SearchField::Body:
        textTerm.addSubTerm(Akonadi::EmailSearchTerm(Akonadi::EmailSearchTerm::Body, mSearchString, Akonadi::SearchTerm::CondContains));
        break;
    }
    Akonadi::SearchQuery query(Akonadi::SearchTerm::RelAnd);
    query.addTerm(textTerm);
    if (mHasAttachment) {
        query.addTerm(Akonadi::EmailSearchTerm(Akonadi::EmailSearchTerm::MessageStatus,
                                               QString::fromLatin1(Akonadi::MessageFlags::HasAttachment),
                                               Akonadi::SearchTerm::CondContains));
    }
    query.setLimit(mLimit);

    auto searchJob = new Akonadi::ItemSearchJob(query, this);
    searchJob->setMimeTypes({KMime::Message::mimeType()});
    if (!mFolderIds.isEmpty()) {
        Akonadi::Collection::List collections;
        collections.reserve(mFolderIds.count());
        for (const Akonadi::Collection::Id id : std::as_const(mFolderIds)) {
            collections.append(Akonadi::Collection(id));
        }
        searchJob->setSearchCollections(collections);
        searchJob->setRecursive(mRecursive);
    }
    searchJob->fetchScope().fetchPayloadPart(Akonadi::MessagePart::Envelope);
    searchJob->fetchScope().setAncestorRetrieval(Akonadi::ItemFetchScope::Parent);
    connect(searchJob, &KJob::result, this, &SearchMailToolJob::slotResult);
    setCurrentJob(searchJob);
}

void SearchMailToolJob::slotResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Mail search failed: %1"))) {
        return;
    }
    const Akonadi::Item::List items = qobject_cast<Akonadi::ItemSearchJob *>(job)->items();
    QList<MailToolUtils::MailSummary> summaries;
    summaries.reserve(items.count());
    for (const Akonadi::Item &item : items) {
        if (std::optional<MailToolUtils::MailSummary> summary = MailToolUtils::mailSummary(item, true)) {
            summaries.append(std::move(*summary));
        }
    }
    if (summaries.isEmpty()) {
        finish(i18n("No mail found for “%1”", mSearchString));
        return;
    }
    finish(MailToolUtils::formatMailSummaries(summaries, mLimit));
}

#include "moc_searchmailtooljob.cpp"
