/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "markmailtool.h"
#include "common/toolutils.h"
#include "markmailtooljob.h"
#include <KLocalizedString>
#include <QJsonValue>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolToolAnnotations>

using namespace Qt::Literals::StringLiterals;

MarkMailTool::MarkMailTool() = default;
MarkMailTool::~MarkMailTool() = default;

namespace
{
// Returns false when the value is present but isn't a boolean
[[nodiscard]] bool readOptionalBool(const QMap<QString, QJsonValue> &args, const QString &key, std::optional<bool> &result)
{
    const QJsonValue value = args.value(key);
    if (!TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(value)) {
        return true;
    }
    result = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::boolean(value);
    return result.has_value();
}
}

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool MarkMailTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"mail_mark"_s,
        i18n("Mark Mail"),
        u"Mark a mail as read or unread, important or not important, ignored or not ignored, spam or not spam, to act or not to act"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Modify,
        QMap<QString, QJsonObject>{
            {u"id"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier of the mail item (see mail_search)"_s)},
            {u"read"_s, McpProtocolServerTool::schemaProperty(u"boolean"_s, u"Mark the mail as read (true) or unread (false)"_s)},
            {u"important"_s, McpProtocolServerTool::schemaProperty(u"boolean"_s, u"Mark the mail as important (true) or not important (false)"_s)},
            {u"ignored"_s, McpProtocolServerTool::schemaProperty(u"boolean"_s, u"Mark the mail as ignored (true) or not ignored (false)"_s)},
            {u"spam"_s, McpProtocolServerTool::schemaProperty(u"boolean"_s, u"Mark the mail as spam (true) or not spam (false)"_s)},
            {u"toact"_s, McpProtocolServerTool::schemaProperty(u"boolean"_s, u"Mark the mail as action item (true) or not (false)"_s)}},
        {u"id"_s});
    TextAutoGenerateTextMcpProtocolCore::McpProtocolToolAnnotations annotation = tool.annotations().value();
    annotation.setIdempotentHint(true);
    tool.setAnnotations(annotation);
    ToolUtils::addToolMeta(tool, ToolUtils::Mail);
    return tool;
}

void MarkMailTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const QJsonValue idValue = call->arguments().value(u"id"_s);
    const std::optional<qint64> itemIdArgument = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(idValue);
    if (!itemIdArgument) {
        call->finishWithText(i18n("Argument id must be an integer"), true);
        return;
    }
    const qint64 itemId = *itemIdArgument;
    if (itemId < 0) {
        call->finishWithText(i18n("Argument id must be a positive integer"), true);
        return;
    }

    std::optional<bool> readValue;
    if (!readOptionalBool(call->arguments(), u"read"_s, readValue)) {
        call->finishWithText(i18n("Argument read must be a boolean"), true);
        return;
    }

    std::optional<bool> important;
    if (!readOptionalBool(call->arguments(), u"important"_s, important)) {
        call->finishWithText(i18n("Argument important must be a boolean"), true);
        return;
    }

    std::optional<bool> ignored;
    if (!readOptionalBool(call->arguments(), u"ignored"_s, ignored)) {
        call->finishWithText(i18n("Argument ignored must be a boolean"), true);
        return;
    }

    std::optional<bool> spam;
    if (!readOptionalBool(call->arguments(), u"spam"_s, spam)) {
        call->finishWithText(i18n("Argument spam must be a boolean"), true);
        return;
    }

    std::optional<bool> toAct;
    if (!readOptionalBool(call->arguments(), u"toact"_s, toAct)) {
        call->finishWithText(i18n("Argument toact must be a boolean"), true);
        return;
    }
    if (!readValue && !important && !ignored && !spam && !toAct) {
        call->finishWithText(i18n("At least one of read, important, ignored, spam or toact must be given"), true);
        return;
    }

    auto job = new MarkMailToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->setItemId(itemId);
    job->setRead(readValue);
    job->setImportant(important);
    job->setIgnored(ignored);
    job->setSpam(spam);
    job->setToAct(toAct);
    job->start();
}
