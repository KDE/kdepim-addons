/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "readmailtool.h"
#include "common/toolutils.h"
#include "readmailtooljob.h"
#include <KLocalizedString>
#include <QJsonValue>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

using namespace Qt::Literals::StringLiterals;

namespace
{
constexpr int defaultMaximumBodyLength = 20000;
constexpr int minimumBodyLength = 100;
constexpr int maximumBodyLength = 100000;
}

ReadMailTool::ReadMailTool() = default;
ReadMailTool::~ReadMailTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool ReadMailTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"mail_read"_s,
        i18n("Read Mail"),
        u"Return the headers, the list of attachments and the plain text body of a mail. HTML only mails are converted to plain text. "
        u"The mail is not marked as read, use mail_mark for that. Use mail_attachments to extract the text of an attachment"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::ReadOnly,
        QMap<QString, QJsonObject>{
            {u"id"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier of the mail item (see mail_search or mail_create)"_s)},
            {u"max_length"_s,
             McpProtocolServerTool::schemaProperty(u"integer"_s,
                                                   u"Maximum number of characters of the body to return, from 100 to 100000 (default 20000). "
                                                   u"A longer body is truncated"_s)}},
        {u"id"_s});
    ToolUtils::addToolMeta(tool, ToolUtils::Mail);
    return tool;
}

void ReadMailTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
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

    int maxLength = defaultMaximumBodyLength;
    if (const QJsonValue maxLengthValue = arguments.value(u"max_length"_s); !maxLengthValue.isUndefined() && !maxLengthValue.isNull()) {
        const std::optional<qint64> maxLengthArgument = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(maxLengthValue);
        if (!maxLengthArgument || *maxLengthArgument < minimumBodyLength || *maxLengthArgument > maximumBodyLength) {
            call->finishWithText(i18n("Argument max_length must be an integer between %1 and %2", minimumBodyLength, maximumBodyLength), true);
            return;
        }
        maxLength = static_cast<int>(*maxLengthArgument);
    }

    auto job = new ReadMailToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->setItemId(itemId);
    job->setMaximumLength(maxLength);
    job->start();
}
