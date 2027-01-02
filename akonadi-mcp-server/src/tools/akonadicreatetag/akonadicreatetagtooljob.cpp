/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "akonadicreatetagtooljob.h"
#include <Akonadi/TagAttribute>
#include <Akonadi/TagCreateJob>
#include <Akonadi/TagFetchJob>
#include <Akonadi/TagFetchScope>
#include <KJob>
#include <KLocalizedString>

AkonadiCreateTagToolJob::AkonadiCreateTagToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

AkonadiCreateTagToolJob::~AkonadiCreateTagToolJob() = default;

bool AkonadiCreateTagToolJob::canStart() const
{
    return ToolJobBase::canStart() && !mName.isEmpty();
}

void AkonadiCreateTagToolJob::setName(const QString &name)
{
    mName = name;
}

void AkonadiCreateTagToolJob::setParentId(Akonadi::Tag::Id id)
{
    mParentId = id;
}

QString AkonadiCreateTagToolJob::invalidArgumentsMessage() const
{
    return i18n("Tag name must not be empty");
}

void AkonadiCreateTagToolJob::startJob()
{
    // Fetch the existing tags to refuse a duplicate name and check the parent
    auto fetchJob = new Akonadi::TagFetchJob(this);
    fetchJob->fetchScope().fetchAttribute<Akonadi::TagAttribute>();
    connect(fetchJob, &KJob::result, this, &AkonadiCreateTagToolJob::slotTagFetchResult);
    setCurrentJob(fetchJob);
}

void AkonadiCreateTagToolJob::slotTagFetchResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Tag fetch failed: %1"))) {
        return;
    }
    const Akonadi::Tag::List tags = qobject_cast<Akonadi::TagFetchJob *>(job)->tags();
    bool parentFound = false;
    for (const Akonadi::Tag &tag : tags) {
        if (tag.id() == mParentId) {
            parentFound = true;
        }
        const Akonadi::Tag::Id tagParentId = tag.parent().id() > 0 ? tag.parent().id() : -1;
        if (tagParentId == mParentId && tag.name() == mName) {
            finish(i18n("Tag “%1” already exists (id: %2)", mName, tag.id()), true);
            return;
        }
    }
    if (mParentId >= 0 && !parentFound) {
        finish(i18n("Parent tag %1 not found", mParentId), true);
        return;
    }

    Akonadi::Tag tag = Akonadi::Tag::genericTag(mName);
    if (mParentId >= 0) {
        tag.setParent(Akonadi::Tag(mParentId));
    }
    auto createJob = new Akonadi::TagCreateJob(tag, this);
    connect(createJob, &KJob::result, this, &AkonadiCreateTagToolJob::slotTagCreateResult);
    setCurrentJob(createJob);
}

void AkonadiCreateTagToolJob::slotTagCreateResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Tag creation failed: %1"))) {
        return;
    }
    const Akonadi::Tag tag = qobject_cast<Akonadi::TagCreateJob *>(job)->tag();
    finish(i18n("Tag “%1” created (id: %2)", mName, tag.id()));
}

#include "moc_akonadicreatetagtooljob.cpp"
