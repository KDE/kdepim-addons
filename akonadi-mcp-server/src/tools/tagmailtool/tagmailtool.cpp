/*
   SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "tagmailtool.h"
#include "common/toolutils.h"
#include "tagmailtooljob.h"
#include <KLocalizedString>
#include <QJsonArray>
#include <QJsonValue>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolToolAnnotations>

using namespace Qt::Literals::StringLiterals;

TagMailTool::TagMailTool() = default;
TagMailTool::~TagMailTool() = default;

namespace
{
// An undefined or null value is accepted, returns false if value is not an array of positive integers
[[nodiscard]] bool readIdList(const QJsonValue &value, QList<Akonadi::Tag::Id> &ids)
{
    if (!TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(value)) {
        return true;
    }
    if (!value.isArray()) {
        return false;
    }
    const QJsonArray array = value.toArray();
    for (const QJsonValue &element : array) {
        const std::optional<qint64> id = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(element);
        if (!id || *id < 0) {
            return false;
        }
        ids.append(*id);
    }
    return true;
}
}

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool TagMailTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"mail_tag"_s,
        i18n("Tag Mail"),
        u"Add tags to or remove tags from a mail"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Modify,
        QMap<QString, QJsonObject>{{u"id"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier of the mail item (see mail_search)"_s)},
                                   {u"add_tag_ids"_s,
                                    McpProtocolServerTool::schemaArrayProperty(McpProtocolServerTool::schemaProperty(u"integer"_s, {}),
                                                                               u"Identifiers of the tags to add to the mail (see akonadi_list_tags)"_s)},
                                   {u"remove_tag_ids"_s,
                                    McpProtocolServerTool::schemaArrayProperty(McpProtocolServerTool::schemaProperty(u"integer"_s, {}),
                                                                               u"Identifiers of the tags to remove from the mail (see akonadi_list_tags)"_s)}},
        {u"id"_s});
    TextAutoGenerateTextMcpProtocolCore::McpProtocolToolAnnotations annotation = tool.annotations().value();
    annotation.setIdempotentHint(true);
    tool.setAnnotations(annotation);
    ToolUtils::addToolMeta(tool, ToolUtils::Mail);
    return tool;
}

void TagMailTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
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

    QList<Akonadi::Tag::Id> addTagIds;
    if (!readIdList(arguments.value(u"add_tag_ids"_s), addTagIds)) {
        call->finishWithText(i18n("Argument add_tag_ids must be an array of positive integers"), true);
        return;
    }

    QList<Akonadi::Tag::Id> removeTagIds;
    if (!readIdList(arguments.value(u"remove_tag_ids"_s), removeTagIds)) {
        call->finishWithText(i18n("Argument remove_tag_ids must be an array of positive integers"), true);
        return;
    }

    if (addTagIds.isEmpty() && removeTagIds.isEmpty()) {
        call->finishWithText(i18n("At least one of add_tag_ids or remove_tag_ids must be given"), true);
        return;
    }

    for (const Akonadi::Tag::Id id : std::as_const(addTagIds)) {
        if (removeTagIds.contains(id)) {
            call->finishWithText(i18n("Tag %1 cannot be both added and removed", id), true);
            return;
        }
    }

    auto job = new TagMailToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->setItemId(itemId);
    job->setAddTagIds(addTagIds);
    job->setRemoveTagIds(removeTagIds);
    job->start();
}
