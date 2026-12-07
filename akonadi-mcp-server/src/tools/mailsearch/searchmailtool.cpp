/*
   SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "searchmailtool.h"
#include "common/toolutils.h"
#include "searchmailtooljob.h"
#include <KLocalizedString>
#include <QJsonArray>
#include <QJsonValue>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

using namespace Qt::Literals::StringLiterals;
namespace
{
constexpr int defaultLimit = 20;
constexpr int maximumLimit = 100;

// An undefined or null value is accepted, returns false if value is not an array of positive integers
[[nodiscard]] bool readFolderIds(const QJsonValue &value, QList<Akonadi::Collection::Id> &ids)
{
    if (!TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(value)) {
        return true;
    }
    if (!value.isArray()) {
        return false;
    }
    const QJsonArray array = value.toArray();
    ids.reserve(array.count());
    for (const QJsonValue &element : array) {
        const std::optional<qint64> id = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(element);
        if (!id || *id < 0) {
            return false;
        }
        ids.append(*id);
    }
    return true;
}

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
SearchMailTool::SearchMailTool() = default;
SearchMailTool::~SearchMailTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool SearchMailTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"mail_search"_s,
        i18n("Search Mail"),
        u"Search mails in the Akonadi mail folders by subject, sender, recipient or body text, most recent first, optionally restricted to some folders or to "
        u"the mails which have an attachment"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::ReadOnly,
        QMap<QString, QJsonObject>{
            {u"query"_s, TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::schemaProperty(u"string"_s, u"Text to search for"_s)},
            {u"field"_s,
             TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::schemaEnumProperty({u"all"_s, u"subject"_s, u"from"_s, u"to"_s, u"body"_s},
                                                                                            u"Mail field to search in (default all)"_s)},
            {u"limit"_s,
             TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::schemaProperty(u"integer"_s,
                                                                                        u"Maximum number of mails to return, from 1 to 100 (default 20)"_s)},
            {u"folder_ids"_s,
             McpProtocolServerTool::schemaArrayProperty(
                 McpProtocolServerTool::schemaProperty(u"integer"_s, {}),
                 u"Identifiers of the mail folders to search in (see mail_list_folders). If omitted, all folders are searched"_s)},
            {u"recursive"_s, McpProtocolServerTool::schemaProperty(u"boolean"_s, u"Also search in the sub-folders of folder_ids (default false)"_s)},
            {u"has_attachment"_s, McpProtocolServerTool::schemaProperty(u"boolean"_s, u"Only return the mails which have an attachment (default false)"_s)}},
        {u"query"_s});
    ToolUtils::addToolMeta(tool, ToolUtils::Mail);
    return tool;
}

void SearchMailTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const auto arguments = call->arguments();
    const QString query = arguments.value(u"query"_s).toString().trimmed();
    if (query.isEmpty()) {
        call->finishWithText(i18n("Argument query must be a non-empty string"), true);
        return;
    }

    SearchMailToolJob::SearchField searchField = SearchMailToolJob::SearchField::All;
    const QJsonValue fieldValue = arguments.value(u"field"_s);
    if (fieldValue.isString()) {
        const QString fieldName = fieldValue.toString();
        if (fieldName == "all"_L1) {
            searchField = SearchMailToolJob::SearchField::All;
        } else if (fieldName == "subject"_L1) {
            searchField = SearchMailToolJob::SearchField::Subject;
        } else if (fieldName == "from"_L1) {
            searchField = SearchMailToolJob::SearchField::From;
        } else if (fieldName == "to"_L1) {
            searchField = SearchMailToolJob::SearchField::To;
        } else if (fieldName == "body"_L1) {
            searchField = SearchMailToolJob::SearchField::Body;
        } else {
            call->finishWithText(i18n("Unknown mail field: %1", fieldName), true);
            return;
        }
    } else if (TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(fieldValue)) {
        call->finishWithText(i18n("Argument field must be a string"), true);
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

    QList<Akonadi::Collection::Id> folderIds;
    if (!readFolderIds(arguments.value(u"folder_ids"_s), folderIds)) {
        call->finishWithText(i18n("Argument folder_ids must be an array of positive integers"), true);
        return;
    }
    bool recursive = false;
    if (!readOptionalBoolean(call, u"recursive"_s, recursive)) {
        return;
    }
    bool hasAttachment = false;
    if (!readOptionalBoolean(call, u"has_attachment"_s, hasAttachment)) {
        return;
    }

    auto job = new SearchMailToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->setSearchString(query);
    job->setSearchField(searchField);
    job->setLimit(limit);
    job->setFolderIds(folderIds);
    job->setRecursive(recursive);
    job->setHasAttachment(hasAttachment);
    job->start();
}
