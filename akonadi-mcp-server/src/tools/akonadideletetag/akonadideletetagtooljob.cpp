/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "akonadideletetagtooljob.h"
#include <Akonadi/TagAttribute>
#include <Akonadi/TagDeleteJob>
#include <Akonadi/TagFetchJob>
#include <Akonadi/TagFetchScope>
#include <KJob>
#include <KLocalizedString>

AkonadiDeleteTagToolJob::AkonadiDeleteTagToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

AkonadiDeleteTagToolJob::~AkonadiDeleteTagToolJob() = default;

bool AkonadiDeleteTagToolJob::canStart() const
{
    return ToolJobBase::canStart() && mTagId >= 0;
}

void AkonadiDeleteTagToolJob::setTagId(Akonadi::Tag::Id id)
{
    mTagId = id;
}

QString AkonadiDeleteTagToolJob::invalidArgumentsMessage() const
{
    return i18n("Tag id must be a positive integer");
}

void AkonadiDeleteTagToolJob::startJob()
{
    // Fetch the tag first to report its name and a clear error when it doesn't exist
    auto fetchJob = new Akonadi::TagFetchJob(Akonadi::Tag(mTagId), this);
    fetchJob->fetchScope().fetchAttribute<Akonadi::TagAttribute>();
    connect(fetchJob, &KJob::result, this, &AkonadiDeleteTagToolJob::slotTagFetchResult);
    setCurrentJob(fetchJob);
}

void AkonadiDeleteTagToolJob::slotTagFetchResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Tag fetch failed: %1"))) {
        return;
    }
    const Akonadi::Tag::List tags = qobject_cast<Akonadi::TagFetchJob *>(job)->tags();
    if (tags.isEmpty()) {
        finish(i18n("Tag %1 not found", mTagId), true);
        return;
    }
    const Akonadi::Tag &tag = tags.at(0);
    mName = tag.name();
    auto deleteJob = new Akonadi::TagDeleteJob(tag, this);
    connect(deleteJob, &KJob::result, this, &AkonadiDeleteTagToolJob::slotTagDeleteResult);
    setCurrentJob(deleteJob);
}

void AkonadiDeleteTagToolJob::slotTagDeleteResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Tag deletion failed: %1"))) {
        return;
    }
    finish(i18n("Tag “%1” (id: %2) deleted", mName, mTagId));
}

#include "moc_akonadideletetagtooljob.cpp"
