/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <Akonadi/Item>
#include <QDateTime>
#include <QString>
#include <optional>

namespace KMime
{
class Content;
}

namespace MailToolUtils
{
struct MailSummary {
    QDateTime date;
    QString text;
};

// Summary (subject, from, to, cc, date, status, folder, id) of a mail item fetched with its envelope.
// Returns std::nullopt when the item has no mail payload.
[[nodiscard]] std::optional<MailSummary> mailSummary(const Akonadi::Item &item, bool includeFolder);
// Sort by date, most recent first, keep at most limit entries and join them
[[nodiscard]] QString formatMailSummaries(QList<MailSummary> &summaries, int limit);
// File name of an attachment, from its Content-Disposition or Content-Type header
[[nodiscard]] QString attachmentName(const KMime::Content *content);
}
