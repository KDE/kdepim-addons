/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mailattachmentstooljob.h"
#include "mailcommon/mailtoolutils.h"
#include "readmailtool/readmailtooljob.h"
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>
#include <KLocalizedString>
#include <KMime/Message>
#include <QLocale>
#include <QMimeDatabase>
#include <QStringDecoder>

using namespace Qt::Literals::StringLiterals;

namespace
{
[[nodiscard]] QString contentMimeType(const KMime::Content *content)
{
    if (const auto contentType = content->contentType()) {
        return QString::fromLatin1(contentType->mimeType()).toLower();
    }
    return u"text/plain"_s;
}

// Type of the attachment, guessed from its file name when the mail only says application/octet-stream
[[nodiscard]] QMimeType attachmentMimeType(const KMime::Content *content)
{
    const QMimeDatabase database;
    const QMimeType declaredType = database.mimeTypeForName(contentMimeType(content));
    if (declaredType.isValid() && !declaredType.isDefault()) {
        return declaredType;
    }
    return database.mimeTypeForFile(MailToolUtils::attachmentName(content), QMimeDatabase::MatchExtension);
}

[[nodiscard]] bool isTextMimeType(const QMimeType &mimeType)
{
    return mimeType.name().startsWith("text/"_L1) || mimeType.inherits(u"text/plain"_s);
}

[[nodiscard]] bool isMessage(const KMime::Content *content)
{
    return content->bodyIsMessage() || contentMimeType(content) == "message/rfc822"_L1;
}

[[nodiscard]] QString decodeBody(const KMime::Content *content)
{
    // decodedText() only handles text/* contents
    if (contentMimeType(content).startsWith("text/"_L1)) {
        return content->decodedText();
    }
    const QByteArray body = content->decodedBody();
    if (const auto contentType = content->contentType(); contentType && contentType->hasParameter("charset")) {
        if (QStringDecoder decoder(contentType->parameter("charset").toLatin1().constData()); decoder.isValid()) {
            return decoder.decode(body);
        }
    }
    return QString::fromUtf8(body);
}

[[nodiscard]] QString messageText(const std::shared_ptr<KMime::Message> &message)
{
    QStringList lines;
    if (const auto subject = message->subject(); subject && !subject->isEmpty()) {
        lines.append(u"Subject: "_s + subject->asUnicodeString());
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
        lines.append(u"Date: "_s + date->dateTime().toLocalTime().toString(Qt::ISODate));
    }
    const QList<KMime::Content *> attachments = message->attachments();
    if (!attachments.isEmpty()) {
        QStringList names;
        names.reserve(attachments.count());
        for (const KMime::Content *attachment : attachments) {
            names.append(MailToolUtils::attachmentName(attachment));
        }
        lines.append(u"Attachments: "_s + names.join(u", "_s));
    }
    QString body;
    if (const KMime::Content *plainPart = message->mainBodyPart("text/plain")) {
        body = plainPart->decodedText();
    } else if (const KMime::Content *htmlPart = message->mainBodyPart("text/html")) {
        body = ReadMailToolJob::htmlToPlainText(htmlPart->decodedText());
    }
    lines.append(QString());
    lines.append(body.trimmed());
    return lines.join(u'\n');
}
}

MailAttachmentsToolJob::MailAttachmentsToolJob(QObject *parent)
    : ToolJobBase{parent}
{
}

MailAttachmentsToolJob::~MailAttachmentsToolJob() = default;

bool MailAttachmentsToolJob::canStart() const
{
    return ToolJobBase::canStart() && mItemId >= 0 && mAttachmentIndex >= 0 && mMaximumLength > 0;
}

void MailAttachmentsToolJob::setItemId(qint64 newItemId)
{
    mItemId = newItemId;
}

void MailAttachmentsToolJob::setAttachmentIndex(int index)
{
    mAttachmentIndex = index;
}

void MailAttachmentsToolJob::setMaximumLength(int length)
{
    mMaximumLength = length;
}

QString MailAttachmentsToolJob::invalidArgumentsMessage() const
{
    return i18n("Mail id must be a positive integer");
}

std::optional<QString> MailAttachmentsToolJob::attachmentText(KMime::Content *attachment)
{
    if (isMessage(attachment)) {
        if (const std::shared_ptr<KMime::Message> message = attachment->bodyAsMessage()) {
            return messageText(message);
        }
        return decodeBody(attachment);
    }
    const QMimeType mimeType = attachmentMimeType(attachment);
    if (mimeType.inherits(u"text/html"_s)) {
        return ReadMailToolJob::htmlToPlainText(decodeBody(attachment));
    }
    if (isTextMimeType(mimeType)) {
        return decodeBody(attachment);
    }
    return std::nullopt;
}

void MailAttachmentsToolJob::startJob()
{
    auto fetchJob = new Akonadi::ItemFetchJob(Akonadi::Item(mItemId), this);
    fetchJob->fetchScope().fetchFullPayload(true);
    connect(fetchJob, &KJob::result, this, &MailAttachmentsToolJob::slotItemFetchResult);
    setCurrentJob(fetchJob);
}

void MailAttachmentsToolJob::slotItemFetchResult(KJob *job)
{
    if (!checkJobResult(job, ki18n("Mail fetch failed: %1"))) {
        return;
    }
    const Akonadi::Item::List items = qobject_cast<Akonadi::ItemFetchJob *>(job)->items();
    if (items.isEmpty() || !items.at(0).hasPayload<std::shared_ptr<KMime::Message>>()) {
        finish(i18n("Mail %1 not found", mItemId), true);
        return;
    }
    const std::shared_ptr<KMime::Message> message = items.at(0).payload<std::shared_ptr<KMime::Message>>();
    if (mAttachmentIndex == 0) {
        finish(listAttachments(message));
        return;
    }
    const auto [text, isError] = extractAttachment(message);
    finish(text, isError);
}

QString MailAttachmentsToolJob::listAttachments(const std::shared_ptr<KMime::Message> &message) const
{
    const QList<KMime::Content *> attachments = message->attachments();
    if (attachments.isEmpty()) {
        return i18n("Mail %1 has no attachment", mItemId);
    }
    QStringList lines;
    lines.reserve(attachments.count() + 1);
    lines.append(u"Attachments of mail %1:"_s.arg(mItemId));
    const QLocale locale;
    int index = 1;
    for (KMime::Content *attachment : attachments) {
        const bool extractable = isMessage(attachment) || isTextMimeType(attachmentMimeType(attachment));
        lines.append(u"  %1. %2 (%3, %4)%5"_s.arg(QString::number(index),
                                                  MailToolUtils::attachmentName(attachment),
                                                  contentMimeType(attachment),
                                                  locale.formattedDataSize(attachment->size()),
                                                  extractable ? u" - text can be extracted"_s : QString()));
        ++index;
    }
    return lines.join(u'\n');
}

std::pair<QString, bool> MailAttachmentsToolJob::extractAttachment(const std::shared_ptr<KMime::Message> &message) const
{
    const QList<KMime::Content *> attachments = message->attachments();
    if (mAttachmentIndex > attachments.count()) {
        if (attachments.isEmpty()) {
            return {i18n("Mail %1 has no attachment", mItemId), true};
        }
        return {i18np("Mail %2 has only one attachment", "Mail %2 has only %1 attachments", attachments.count(), mItemId), true};
    }
    KMime::Content *attachment = attachments.at(mAttachmentIndex - 1);
    const QString name = MailToolUtils::attachmentName(attachment);
    const std::optional<QString> extractedText = attachmentText(attachment);
    if (!extractedText) {
        return {i18n("Attachment %1 (%2) is not a text attachment, its text can't be extracted", name, contentMimeType(attachment)), true};
    }
    const QString text = extractedText->trimmed();
    QStringList lines;
    lines.append(u"Attachment: %1 (%2)"_s.arg(name, contentMimeType(attachment)));
    lines.append(QString());
    if (text.isEmpty()) {
        lines.append(i18n("(Empty attachment)"));
    } else if (text.size() > mMaximumLength) {
        lines.append(text.left(mMaximumLength));
        lines.append(i18n("[Text truncated, %1 of %2 characters shown]", mMaximumLength, text.size()));
    } else {
        lines.append(text);
    }
    return {lines.join(u'\n'), false};
}

#include "moc_mailattachmentstooljob.cpp"
