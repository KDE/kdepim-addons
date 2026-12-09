/*
   SPDX-FileCopyrightText: 2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "updatecontactgrouptool.h"
#include "common/toolutils.h"
#include "updatecontactgrouptooljob.h"
#include <KLocalizedString>
#include <QJsonArray>
#include <QJsonValue>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolToolAnnotations>

using namespace Qt::Literals::StringLiterals;

namespace
{
// An undefined or null value is accepted, returns false if value is not an array of positive integers
[[nodiscard]] bool readIdList(const QJsonValue &value, QList<Akonadi::Item::Id> &ids)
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

UpdateContactGroupTool::UpdateContactGroupTool() = default;
UpdateContactGroupTool::~UpdateContactGroupTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool UpdateContactGroupTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"contact_group_update"_s,
        i18n("Update Contact Group"),
        u"Update an existing contact group (distribution list) in an Akonadi address book: rename it, add or remove members. Only the provided fields are modified, removals are applied before additions"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Destructive,
        QMap<QString, QJsonObject>{
            {u"id"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier of the contact group item (see contact_group_create)"_s)},
            {u"name"_s, McpProtocolServerTool::schemaProperty(u"string"_s, u"New name of the contact group"_s)},
            {u"add_contact_ids"_s,
             McpProtocolServerTool::schemaArrayProperty(McpProtocolServerTool::schemaProperty(u"integer"_s, {}),
                                                        u"Identifiers of existing contacts to add to the group (see contact_search)"_s)},
            {u"remove_contact_ids"_s,
             McpProtocolServerTool::schemaArrayProperty(McpProtocolServerTool::schemaProperty(u"integer"_s, {}),
                                                        u"Identifiers of contacts to remove from the group"_s)},
            {u"add_emails"_s,
             McpProtocolServerTool::schemaArrayProperty(McpProtocolServerTool::schemaProperty(u"string"_s, {}),
                                                        u"Email addresses of members which are not in an address book, as \"Name <email>\" or a bare email"_s)},
            {u"remove_emails"_s,
             McpProtocolServerTool::schemaArrayProperty(McpProtocolServerTool::schemaProperty(u"string"_s, {}),
                                                        u"Email addresses of members which are not in an address book to remove from the group"_s)}},
        {u"id"_s});
    TextAutoGenerateTextMcpProtocolCore::McpProtocolToolAnnotations annotation = tool.annotations().value();
    annotation.setIdempotentHint(true);
    tool.setAnnotations(annotation);
    ToolUtils::addToolMeta(tool, ToolUtils::Contact);
    return tool;
}

void UpdateContactGroupTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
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

    UpdateContactGroupToolJob::ContactGroupChanges changes;

    if (const QJsonValue nameValue = arguments.value(u"name"_s); TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(nameValue)) {
        const QString name = nameValue.toString().trimmed();
        if (!nameValue.isString() || name.isEmpty()) {
            call->finishWithText(i18n("Argument name must be a non-empty string"), true);
            return;
        }
        changes.name = name;
    }

    if (!readIdList(arguments.value(u"add_contact_ids"_s), changes.addContactIds)) {
        call->finishWithText(i18n("Argument add_contact_ids must be an array of positive integers"), true);
        return;
    }
    if (!readIdList(arguments.value(u"remove_contact_ids"_s), changes.removeContactIds)) {
        call->finishWithText(i18n("Argument remove_contact_ids must be an array of positive integers"), true);
        return;
    }
    if (!TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::readStringList(arguments.value(u"add_emails"_s), changes.addEmails)) {
        call->finishWithText(i18n("Argument add_emails must be an array of strings"), true);
        return;
    }
    if (!TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::readStringList(arguments.value(u"remove_emails"_s), changes.removeEmails)) {
        call->finishWithText(i18n("Argument remove_emails must be an array of strings"), true);
        return;
    }

    if (changes.isEmpty()) {
        call->finishWithText(i18n("No field to update"), true);
        return;
    }

    auto job = new UpdateContactGroupToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->setItemId(itemId);
    job->setChanges(changes);
    job->start();
}
