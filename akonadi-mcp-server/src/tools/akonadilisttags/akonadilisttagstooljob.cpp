/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "akonadilisttagstooljob.h"
#include <Akonadi/TagAttribute>
#include <Akonadi/TagFetchJob>
#include <Akonadi/TagFetchScope>
#include <KJob>
#include <KLocalizedString>
#include <QHash>

using namespace Qt::Literals::StringLiterals;

AkonadiListTagsToolJob::AkonadiListTagsToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

AkonadiListTagsToolJob::~AkonadiListTagsToolJob() = default;

void AkonadiListTagsToolJob::startJob()
{
    auto fetchJob = new Akonadi::TagFetchJob(this);
    fetchJob->fetchScope().fetchAttribute<Akonadi::TagAttribute>();
    connect(fetchJob, &KJob::result, this, &AkonadiListTagsToolJob::slotResult);
    setCurrentJob(fetchJob);
}

void AkonadiListTagsToolJob::slotResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Tag fetch failed: %1"))) {
        return;
    }
    const Akonadi::Tag::List tags = qobject_cast<Akonadi::TagFetchJob *>(job)->tags();
    QHash<Akonadi::Tag::Id, QString> names;
    names.reserve(tags.count());
    for (const Akonadi::Tag &tag : tags) {
        names.insert(tag.id(), tag.name());
    }
    QStringList entries;
    entries.reserve(tags.count());
    for (const Akonadi::Tag &tag : tags) {
        QString entry = u"%1 (id: %2)"_s.arg(tag.name(), QString::number(tag.id()));
        if (const Akonadi::Tag::Id parentId = tag.parent().id(); parentId > 0) {
            entry += u" [parent: %1]"_s.arg(names.value(parentId, QString::number(parentId)));
        }
        entries.append(entry);
    }
    if (entries.isEmpty()) {
        finish(i18n("No tag found"));
    } else {
        finish(entries.join(u'\n'));
    }
}

#include "moc_akonadilisttagstooljob.cpp"
