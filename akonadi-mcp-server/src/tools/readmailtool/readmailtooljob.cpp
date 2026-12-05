/*
   SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "readmailtooljob.h"
#include <Akonadi/CollectionFetchJob>
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/MessageFlags>
#include <KLocalizedString>
#include <KMime/Message>
#include <QDateTime>
#include <QLocale>
#include <QRegularExpression>

using namespace Qt::Literals::StringLiterals;

namespace
{
[[nodiscard]] QString decodeHtmlEntities(const QString &text)
{
    static const QRegularExpression entityRegularExpression(u"&(#[0-9]+|#[xX][0-9a-fA-F]+|[a-zA-Z]+);"_s);
    QString result;
    result.reserve(text.size());
    qsizetype position = 0;
    auto it = entityRegularExpression.globalMatch(text);
    while (it.hasNext()) {
        const QRegularExpressionMatch match = it.next();
        result += QStringView(text).mid(position, match.capturedStart() - position);
        position = match.capturedEnd();
        const QString entity = match.captured(1);
        if (entity.startsWith(u'#')) {
            bool ok = false;
            const bool hexadecimal = entity.size() > 1 && (entity.at(1) == u'x' || entity.at(1) == u'X');
            const uint codePoint = QStringView(entity).mid(hexadecimal ? 2 : 1).toUInt(&ok, hexadecimal ? 16 : 10);
            if (ok && codePoint > 0 && codePoint <= 0x10FFFF) {
                result += QString::fromUcs4(reinterpret_cast<const char32_t *>(&codePoint), 1);
                continue;
            }
        } else if (entity == "nbsp"_L1) {
            result += u' ';
            continue;
        } else if (entity == "amp"_L1) {
            result += u'&';
            continue;
        } else if (entity == "lt"_L1) {
            result += u'<';
            continue;
        } else if (entity == "gt"_L1) {
            result += u'>';
            continue;
        } else if (entity == "quot"_L1) {
            result += u'"';
            continue;
        } else if (entity == "apos"_L1) {
            result += u'\'';
            continue;
        }
        result += match.captured(0);
    }
    result += QStringView(text).mid(position);
    return result;
}

[[nodiscard]] QString attachmentName(KMime::Content *content)
{
    if (const auto disposition = content->contentDisposition(KMime::DontCreate)) {
        if (const QString fileName = disposition->filename(); !fileName.isEmpty()) {
            return fileName;
        }
    }
    if (const auto contentType = content->contentType(KMime::DontCreate)) {
        if (const QString name = contentType->name(); !name.isEmpty()) {
            return name;
        }
    }
    return i18n("(Unnamed)");
}
}

ReadMailToolJob::ReadMailToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

ReadMailToolJob::~ReadMailToolJob() = default;

bool ReadMailToolJob::canStart() const
{
    return ToolJobBase::canStart() && mItemId >= 0 && mMaximumLength > 0;
}

void ReadMailToolJob::setItemId(qint64 newItemId)
{
    mItemId = newItemId;
}

void ReadMailToolJob::setMaximumLength(int length)
{
    mMaximumLength = length;
}

QString ReadMailToolJob::invalidArgumentsMessage() const
{
    return i18n("Mail id must be a positive integer");
}

QString ReadMailToolJob::htmlToPlainText(const QString &html)
{
    static const QRegularExpression hiddenBlocksRegularExpression(u"<(head|style|script)\\b[^>]*>.*?</\\1\\s*>"_s,
                                                                  QRegularExpression::CaseInsensitiveOption | QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression commentRegularExpression(u"<!--.*?-->"_s, QRegularExpression::DotMatchesEverythingOption);
    static const QRegularExpression lineBreakRegularExpression(u"<(br|hr)\\b[^>]*>|</(p|div|tr|ul|ol|h[1-6]|blockquote|table|pre)\\s*>"_s,
                                                               QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression listItemRegularExpression(u"<li\\b[^>]*>"_s, QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression cellRegularExpression(u"</t[dh]\\s*>"_s, QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression tagRegularExpression(u"<[^>]*>"_s);
    static const QRegularExpression horizontalSpacesRegularExpression(u"[ \\t\\r\\f]+"_s);
    static const QRegularExpression spacesAroundNewLineRegularExpression(u" *\\n *"_s);
    static const QRegularExpression emptyLinesRegularExpression(u"\\n{3,}"_s);

    QString text = html;
    text.remove(hiddenBlocksRegularExpression);
    text.remove(commentRegularExpression);
    // Source line breaks are not significant in HTML
    text.replace(u'\n', u' ');
    text.replace(listItemRegularExpression, u"\n- "_s);
    text.replace(lineBreakRegularExpression, u"\n"_s);
    text.replace(cellRegularExpression, u"\t"_s);
    text.remove(tagRegularExpression);
    text = decodeHtmlEntities(text);
    text.replace(horizontalSpacesRegularExpression, u" "_s);
    text.replace(spacesAroundNewLineRegularExpression, u"\n"_s);
    text.replace(emptyLinesRegularExpression, u"\n\n"_s);
    return text.trimmed();
}

void ReadMailToolJob::startJob()
{
    auto fetchJob = new Akonadi::ItemFetchJob(Akonadi::Item(mItemId), this);
    fetchJob->fetchScope().fetchFullPayload(true);
    fetchJob->fetchScope().setAncestorRetrieval(Akonadi::ItemFetchScope::Parent);
    connect(fetchJob, &KJob::result, this, &ReadMailToolJob::slotItemFetchResult);
    setCurrentJob(fetchJob);
}

void ReadMailToolJob::slotItemFetchResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Mail fetch failed: %1"))) {
        return;
    }
    const Akonadi::Item::List items = qobject_cast<Akonadi::ItemFetchJob *>(job)->items();
    if (items.isEmpty() || !items.at(0).hasPayload<std::shared_ptr<KMime::Message>>()) {
        finish(i18n("Mail %1 not found", mItemId), true);
        return;
    }
    mItem = items.at(0);
    const Akonadi::Collection parentCollection = mItem.parentCollection();
    if (!parentCollection.isValid()) {
        finish(formatMail(Akonadi::Collection()));
        return;
    }
    auto collectionFetchJob = new Akonadi::CollectionFetchJob(parentCollection, Akonadi::CollectionFetchJob::Base, this);
    connect(collectionFetchJob, &KJob::result, this, &ReadMailToolJob::slotCollectionFetchResult);
    setCurrentJob(collectionFetchJob);
}

void ReadMailToolJob::slotCollectionFetchResult(KJob *job)
{
    if (!hasToolCall()) {
        deleteLater();
        return;
    }
    // The folder is optional information, the mail is returned even if its folder can't be fetched
    Akonadi::Collection collection;
    if (!job->error()) {
        if (const Akonadi::Collection::List collections = qobject_cast<Akonadi::CollectionFetchJob *>(job)->collections(); !collections.isEmpty()) {
            collection = collections.at(0);
        }
    }
    finish(formatMail(collection));
}

QString ReadMailToolJob::formatMail(const Akonadi::Collection &collection) const
{
    const std::shared_ptr<KMime::Message> message = mItem.payload<std::shared_ptr<KMime::Message>>();
    QStringList lines;
    if (const auto subject = message->subject(KMime::DontCreate); subject && !subject->isEmpty()) {
        lines.append(u"Subject: "_s + subject->asUnicodeString());
    } else {
        lines.append(u"Subject: "_s + i18n("(No subject)"));
    }
    if (const auto from = message->from(KMime::DontCreate); from && !from->isEmpty()) {
        lines.append(u"From: "_s + from->asUnicodeString());
    }
    if (const auto to = message->to(KMime::DontCreate); to && !to->isEmpty()) {
        lines.append(u"To: "_s + to->asUnicodeString());
    }
    if (const auto cc = message->cc(KMime::DontCreate); cc && !cc->isEmpty()) {
        lines.append(u"Cc: "_s + cc->asUnicodeString());
    }
    if (const auto replyTo = message->replyTo(KMime::DontCreate); replyTo && !replyTo->isEmpty()) {
        lines.append(u"Reply-To: "_s + replyTo->asUnicodeString());
    }
    if (const auto date = message->date(KMime::DontCreate); date && !date->isEmpty()) {
        lines.append(u"Date: "_s + date->dateTime().toLocalTime().toString(Qt::ISODate));
    }
    if (!collection.displayName().isEmpty()) {
        lines.append(u"Folder: %1 (folder_id: %2)"_s.arg(collection.displayName(), QString::number(collection.id())));
    }
    lines.append(u"Read: %1"_s.arg(mItem.hasFlag(Akonadi::MessageFlags::Seen) ? u"yes"_s : u"no"_s));
    lines.append(u"Important: %1"_s.arg(mItem.hasFlag(Akonadi::MessageFlags::Flagged) ? u"yes"_s : u"no"_s));
    lines.append(u"Id: %1"_s.arg(mItem.id()));

    const QList<KMime::Content *> attachments = message->attachments();
    if (!attachments.isEmpty()) {
        lines.append(u"Attachments:"_s);
        const QLocale locale;
        for (KMime::Content *attachment : attachments) {
            QString mimeType;
            if (const auto contentType = attachment->contentType(KMime::DontCreate)) {
                mimeType = QString::fromLatin1(contentType->mimeType());
            }
            lines.append(u"  - %1 (%2, %3)"_s.arg(attachmentName(attachment), mimeType, locale.formattedDataSize(attachment->size())));
        }
    }

    QString body;
    if (const KMime::Content *plainPart = message->mainBodyPart("text/plain")) {
        body = plainPart->decodedText();
    } else if (const KMime::Content *htmlPart = message->mainBodyPart("text/html")) {
        body = htmlToPlainText(htmlPart->decodedText());
    }
    body = body.trimmed();
    lines.append(QString());
    if (body.isEmpty()) {
        lines.append(i18n("(No text body)"));
    } else if (body.size() > mMaximumLength) {
        lines.append(body.left(mMaximumLength));
        lines.append(i18n("[Body truncated, %1 of %2 characters shown]", mMaximumLength, body.size()));
    } else {
        lines.append(body);
    }
    return lines.join(u'\n');
}

#include "moc_readmailtooljob.cpp"
