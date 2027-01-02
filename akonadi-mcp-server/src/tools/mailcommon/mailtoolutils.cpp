/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "mailtoolutils.h"
#include <Akonadi/MessageFlags>
#include <KLocalizedString>
#include <KMime/Message>

#include <algorithm>

using namespace Qt::Literals::StringLiterals;

std::optional<MailToolUtils::MailSummary> MailToolUtils::mailSummary(const Akonadi::Item &item, bool includeFolder)
{
    if (!item.hasPayload<std::shared_ptr<KMime::Message>>()) {
        return std::nullopt;
    }
    const std::shared_ptr<const KMime::Message> message = item.payload<std::shared_ptr<KMime::Message>>();
    MailSummary summary;
    QStringList lines;
    if (const auto subject = message->subject(); subject && !subject->isEmpty()) {
        lines.append(subject->asUnicodeString());
    } else {
        lines.append(i18n("(No subject)"));
    }
    if (const auto from = message->from(); from && !from->isEmpty()) {
        lines.append(u"From: "_s + from->asUnicodeString());
    }
    if (const auto to = message->to(); to && !to->isEmpty()) {
        lines.append(u"To: "_s + to->asUnicodeString());
    }
    if (const auto cc = message->cc(); cc && !cc->isEmpty()) {
        lines.append(u"Cc: "_s + cc->asUnicodeString());
    }
    if (const auto date = message->date(); date && !date->isEmpty()) {
        summary.date = date->dateTime();
        lines.append(u"Date: "_s + summary.date.toLocalTime().toString(Qt::ISODate));
    }
    QStringList status;
    if (!item.hasFlag(Akonadi::MessageFlags::Seen)) {
        status.append(u"unread"_s);
    }
    if (item.hasFlag(Akonadi::MessageFlags::Flagged)) {
        status.append(u"important"_s);
    }
    if (!status.isEmpty()) {
        lines.append(u"Status: "_s + status.join(u", "_s));
    }
    if (includeFolder) {
        if (const Akonadi::Collection collection = item.parentCollection(); !collection.displayName().isEmpty()) {
            lines.append(u"Folder: %1 (folder_id: %2)"_s.arg(collection.displayName(), QString::number(collection.id())));
        }
    }
    lines.append(u"Id: %1"_s.arg(item.id()));
    summary.text = lines.join(u"\n  "_s);
    return summary;
}

QString MailToolUtils::formatMailSummaries(QList<MailSummary> &summaries, int limit)
{
    std::sort(summaries.begin(), summaries.end(), [](const MailSummary &left, const MailSummary &right) {
        return left.date > right.date;
    });
    if (summaries.count() > limit) {
        summaries.resize(limit);
    }
    QStringList texts;
    texts.reserve(summaries.count());
    for (const MailSummary &summary : std::as_const(summaries)) {
        texts.append(summary.text);
    }
    return texts.join(u'\n');
}

QString MailToolUtils::attachmentName(const KMime::Content *content)
{
    if (const auto disposition = content->contentDisposition()) {
        if (const QString fileName = disposition->filename(); !fileName.isEmpty()) {
            return fileName;
        }
    }
    if (const auto contentType = content->contentType()) {
        if (const QString name = contentType->name(); !name.isEmpty()) {
            return name;
        }
    }
    return i18n("(Unnamed)");
}
