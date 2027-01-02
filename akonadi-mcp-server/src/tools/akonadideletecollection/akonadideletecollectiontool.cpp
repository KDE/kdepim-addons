/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "akonadideletecollectiontool.h"
#include "akonadideletecollectiontooljob.h"
#include "common/toolutils.h"
#include <KLocalizedString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolToolAnnotations>

using namespace Qt::Literals::StringLiterals;
AkonadiDeleteCollectionTool::AkonadiDeleteCollectionTool() = default;
AkonadiDeleteCollectionTool::~AkonadiDeleteCollectionTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool AkonadiDeleteCollectionTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"akonadi_collection_delete"_s,
        i18n("Akonadi Delete Collection"),
        u"Delete an Akonadi collection (mail folder, calendar or address book) with all its sub-collections and items. This cannot be undone"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Destructive,
        QMap<QString, QJsonObject>{
            {u"id"_s,
             McpProtocolServerTool::schemaProperty(u"integer"_s,
                                                   u"Identifier of the collection (see mail_list_folders, calendar_list and contact_list_address_books)"_s)}},
        {u"id"_s});
    TextAutoGenerateTextMcpProtocolCore::McpProtocolToolAnnotations annotation = tool.annotations().value();
    annotation.setIdempotentHint(true);
    tool.setAnnotations(annotation);
    ToolUtils::addToolMeta(tool, ToolUtils::Akonadi);
    return tool;
}

void AkonadiDeleteCollectionTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const std::optional<qint64> collectionId = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(call->arguments().value(u"id"_s));
    if (!collectionId || *collectionId < 0) {
        call->finishWithText(i18n("Argument id must be a positive integer"), true);
        return;
    }

    auto job = new AkonadiDeleteCollectionToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->setCollectionId(*collectionId);
    job->start();
}
