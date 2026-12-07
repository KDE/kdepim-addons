/*
   SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "listmailstool.h"
#include "calendarcommon/calendartoolutils.h"
#include "common/toolutils.h"
#include "listmailstooljob.h"
#include <KLocalizedString>
#include <QJsonValue>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

using namespace Qt::Literals::StringLiterals;
namespace
{
constexpr int defaultLimit = 20;
constexpr int maximumLimit = 100;

// Returns false and finishes the call when the argument is not a boolean
[[nodiscard]] bool readOptionalBoolean(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call, const QString &name, bool &value)
{
    const QJsonValue jsonValue = call->arguments().value(name);
    if (const std::optional<bool> boolean = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::boolean(jsonValue)) {
        value = *boolean;
    } else if (TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(jsonValue)) {
        call->finishWithText(i18n("Argument %1 must be a boolean", name), true);
        return false;
    }
    return true;
}
}
ListMailsTool::ListMailsTool() = default;
ListMailsTool::~ListMailsTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool ListMailsTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"mail_list"_s,
        i18n("List Mails"),
        u"List the most recent mails of an Akonadi mail folder, optionally only the unread or important ones, or the ones received since a date"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::ReadOnly,
        QMap<QString, QJsonObject>{
            {u"folder_id"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier of the mail folder (see mail_list_folders)"_s)},
            {u"unread_only"_s, McpProtocolServerTool::schemaProperty(u"boolean"_s, u"Only list the unread mails (default false)"_s)},
            {u"important_only"_s, McpProtocolServerTool::schemaProperty(u"boolean"_s, u"Only list the mails marked as important (default false)"_s)},
            {u"limit"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Maximum number of mails to return, from 1 to 100 (default 20)"_s)},
            {u"since"_s,
             McpProtocolServerTool::schemaProperty(u"string"_s, u"Only list the mails dated from this ISO 8601 date (start of the day) or local date-time"_s)}},
        {u"folder_id"_s});
    ToolUtils::addToolMeta(tool, ToolUtils::Mail);
    return tool;
}

void ListMailsTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const auto arguments = call->arguments();
    const std::optional<qint64> folderId = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(arguments.value(u"folder_id"_s));
    if (!folderId || *folderId < 0) {
        call->finishWithText(i18n("Argument folder_id must be a positive integer"), true);
        return;
    }

    bool unreadOnly = false;
    if (!readOptionalBoolean(call, u"unread_only"_s, unreadOnly)) {
        return;
    }
    bool importantOnly = false;
    if (!readOptionalBoolean(call, u"important_only"_s, importantOnly)) {
        return;
    }

    int limit = defaultLimit;
    const QJsonValue limitValue = arguments.value(u"limit"_s);
    if (const std::optional<qint64> limitInteger = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(limitValue)) {
        if (*limitInteger < 1 || *limitInteger > maximumLimit) {
            call->finishWithText(i18n("Argument limit must be an integer between 1 and %1", maximumLimit), true);
            return;
        }
        limit = static_cast<int>(*limitInteger);
    } else if (TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(limitValue)) {
        call->finishWithText(i18n("Argument limit must be an integer"), true);
        return;
    }

    QDateTime since;
    if (const QJsonValue sinceValue = arguments.value(u"since"_s);
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(sinceValue)) {
        const std::optional<QDateTime> dateTime = CalendarToolUtils::parseDateTime(sinceValue.toString(), CalendarToolUtils::DateBound::Start);
        if (!dateTime) {
            call->finishWithText(i18n("Argument since must be an ISO 8601 date or date-time"), true);
            return;
        }
        since = *dateTime;
    }

    auto job = new ListMailsToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->setFolderId(*folderId);
    job->setUnreadOnly(unreadOnly);
    job->setImportantOnly(importantOnly);
    job->setLimit(limit);
    job->setSince(since);
    job->start();
}
