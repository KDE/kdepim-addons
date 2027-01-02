/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "akonadirenametagtooljob.h"
#include <Akonadi/TagAttribute>
#include <Akonadi/TagFetchJob>
#include <Akonadi/TagFetchScope>
#include <Akonadi/TagModifyJob>
#include <KJob>
#include <KLocalizedString>
#include <algorithm>

AkonadiRenameTagToolJob::AkonadiRenameTagToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

AkonadiRenameTagToolJob::~AkonadiRenameTagToolJob() = default;

bool AkonadiRenameTagToolJob::canStart() const
{
    return ToolJobBase::canStart() && mTagId >= 0 && !mName.isEmpty();
}

void AkonadiRenameTagToolJob::setTagId(Akonadi::Tag::Id id)
{
    mTagId = id;
}

void AkonadiRenameTagToolJob::setName(const QString &name)
{
    mName = name;
}

QString AkonadiRenameTagToolJob::invalidArgumentsMessage() const
{
    if (mTagId < 0) {
        return i18n("Tag id must be a positive integer");
    }
    return i18n("Tag name must not be empty");
}

void AkonadiRenameTagToolJob::startJob()
{
    // Fetch all the tags: the renamed one, and its siblings to refuse a duplicate name
    auto fetchJob = new Akonadi::TagFetchJob(this);
    fetchJob->fetchScope().fetchAttribute<Akonadi::TagAttribute>();
    connect(fetchJob, &KJob::result, this, &AkonadiRenameTagToolJob::slotTagFetchResult);
    setCurrentJob(fetchJob);
}

void AkonadiRenameTagToolJob::slotTagFetchResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Tag fetch failed: %1"))) {
        return;
    }
    const Akonadi::Tag::List tags = qobject_cast<Akonadi::TagFetchJob *>(job)->tags();
    const auto it = std::find_if(tags.cbegin(), tags.cend(), [this](const Akonadi::Tag &tag) {
        return tag.id() == mTagId;
    });
    if (it == tags.cend()) {
        finish(i18n("Tag %1 not found", mTagId), true);
        return;
    }
    Akonadi::Tag tag = *it;
    mOldName = tag.name();
    if (mOldName == mName) {
        finish(i18n("Tag %1 is already named “%2”", mTagId, mName));
        return;
    }
    const Akonadi::Tag::Id parentId = tag.parent().id();
    for (const Akonadi::Tag &other : tags) {
        if (other.id() != mTagId && other.parent().id() == parentId && other.name() == mName) {
            finish(i18n("Tag “%1” already exists (id: %2)", mName, other.id()), true);
            return;
        }
    }

    tag.setName(mName);
    auto modifyJob = new Akonadi::TagModifyJob(tag, this);
    connect(modifyJob, &KJob::result, this, &AkonadiRenameTagToolJob::slotTagModifyResult);
    setCurrentJob(modifyJob);
}

void AkonadiRenameTagToolJob::slotTagModifyResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Tag rename failed: %1"))) {
        return;
    }
    finish(i18n("Tag %1 renamed from “%2” to “%3”", mTagId, mOldName, mName));
}

#include "moc_akonadirenametagtooljob.cpp"
