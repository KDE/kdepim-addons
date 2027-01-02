/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "mailattachmentstool.h"
#include "common/toolutils.h"
#include "mailattachmentstooljob.h"
#include <KLocalizedString>
#include <QJsonValue>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

#include <limits>

using namespace Qt::Literals::StringLiterals;

namespace
{
constexpr int defaultMaximumAttachmentLength = 20000;
constexpr int minimumAttachmentLength = 100;
constexpr int maximumAttachmentLength = 100000;
}

MailAttachmentsTool::MailAttachmentsTool() = default;
MailAttachmentsTool::~MailAttachmentsTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool MailAttachmentsTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"mail_attachments"_s,
        i18n("Mail Attachments"),
        u"Without index, list the attachments of a mail with their index, name, type and size, and whether their text can be extracted. "
        u"With index, return the text of that attachment: text files (plain text, CSV, JSON, XML, calendar, vCard, source code…), "
        u"HTML converted to plain text, and attached mails. Binary attachments (PDF, office documents, images…) can't be extracted"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::ReadOnly,
        QMap<QString, QJsonObject>{
            {u"id"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier of the mail item (see mail_search or mail_list)"_s)},
            {u"index"_s,
             McpProtocolServerTool::schemaProperty(u"integer"_s,
                                                   u"Index of the attachment to extract, starting at 1, as returned by the list. "
                                                   u"Omit it to list the attachments"_s)},
            {u"max_length"_s,
             McpProtocolServerTool::schemaProperty(u"integer"_s,
                                                   u"Maximum number of characters of the extracted text to return, from 100 to 100000 (default 20000). "
                                                   u"A longer text is truncated"_s)}},
        {u"id"_s});
    ToolUtils::addToolMeta(tool, ToolUtils::Mail);
    return tool;
}

void MailAttachmentsTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const auto arguments = call->arguments();
    const std::optional<qint64> itemIdArgument = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(arguments.value(u"id"_s));
    if (!itemIdArgument) {
        call->finishWithText(i18n("Argument id must be an integer"), true);
        return;
    }
    const qint64 itemId = *itemIdArgument;
    if (itemId < 0) {
        call->finishWithText(i18n("Argument id must be a positive integer"), true);
        return;
    }

    int attachmentIndex = 0;
    if (const QJsonValue indexValue = arguments.value(u"index"_s);
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(indexValue)) {
        const std::optional<qint64> indexArgument = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(indexValue);
        if (!indexArgument || *indexArgument < 1 || *indexArgument > std::numeric_limits<int>::max()) {
            call->finishWithText(i18n("Argument index must be an integer greater than or equal to 1"), true);
            return;
        }
        attachmentIndex = static_cast<int>(*indexArgument);
    }

    int maxLength = defaultMaximumAttachmentLength;
    if (const QJsonValue maxLengthValue = arguments.value(u"max_length"_s);
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(maxLengthValue)) {
        const std::optional<qint64> maxLengthArgument = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(maxLengthValue);
        if (!maxLengthArgument || *maxLengthArgument < minimumAttachmentLength || *maxLengthArgument > maximumAttachmentLength) {
            call->finishWithText(i18n("Argument max_length must be an integer between %1 and %2", minimumAttachmentLength, maximumAttachmentLength), true);
            return;
        }
        maxLength = static_cast<int>(*maxLengthArgument);
    }

    auto job = new MailAttachmentsToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->setItemId(itemId);
    job->setAttachmentIndex(attachmentIndex);
    job->setMaximumLength(maxLength);
    job->start();
}
