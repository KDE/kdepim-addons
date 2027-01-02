/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "akonadirenamecollectiontool.h"
#include "akonadirenamecollectiontooljob.h"
#include "common/toolutils.h"
#include <KLocalizedString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolToolAnnotations>

using namespace Qt::Literals::StringLiterals;
AkonadiRenameCollectionTool::AkonadiRenameCollectionTool() = default;
AkonadiRenameCollectionTool::~AkonadiRenameCollectionTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool AkonadiRenameCollectionTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"akonadi_collection_rename"_s,
        i18n("Akonadi Rename Collection"),
        u"Rename an Akonadi collection (mail folder, calendar or address book)"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Modify,
        QMap<QString, QJsonObject>{
            {u"id"_s,
             McpProtocolServerTool::schemaProperty(u"integer"_s,
                                                   u"Identifier of the collection (see mail_list_folders, calendar_list and contact_list_address_books)"_s)},
            {u"name"_s, McpProtocolServerTool::schemaProperty(u"string"_s, u"New name of the collection"_s)}},
        {u"id"_s, u"name"_s});
    TextAutoGenerateTextMcpProtocolCore::McpProtocolToolAnnotations annotation = tool.annotations().value();
    annotation.setIdempotentHint(true);
    tool.setAnnotations(annotation);
    ToolUtils::addToolMeta(tool, ToolUtils::Akonadi);
    return tool;
}

void AkonadiRenameCollectionTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const auto arguments = call->arguments();
    const std::optional<qint64> collectionId = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(arguments.value(u"id"_s));
    if (!collectionId || *collectionId < 0) {
        call->finishWithText(i18n("Argument id must be a positive integer"), true);
        return;
    }

    std::optional<QString> name;
    if (!TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::readOptionalString(arguments, u"name"_s, name)) {
        call->finishWithText(i18n("Argument name must be a string"), true);
        return;
    }
    if (!name || name->isEmpty()) {
        call->finishWithText(i18n("Argument name must not be empty"), true);
        return;
    }
    if (name->contains(u'/')) {
        call->finishWithText(i18n("Argument name must not contain '/'"), true);
        return;
    }

    auto job = new AkonadiRenameCollectionToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->setCollectionId(*collectionId);
    job->setName(*name);
    job->start();
}
