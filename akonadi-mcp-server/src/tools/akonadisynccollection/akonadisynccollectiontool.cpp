/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "akonadisynccollectiontool.h"
#include "akonadisynccollectiontooljob.h"
#include "common/toolutils.h"
#include <KLocalizedString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

using namespace Qt::Literals::StringLiterals;
AkonadiSyncCollectionTool::AkonadiSyncCollectionTool() = default;
AkonadiSyncCollectionTool::~AkonadiSyncCollectionTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool AkonadiSyncCollectionTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"akonadi_sync_collection"_s,
        i18n("Akonadi Sync Collection"),
        u"Synchronize an Akonadi collection (mail folder, calendar or address book) with its server"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Modify,
        QMap<QString, QJsonObject>{
            {u"id"_s,
             McpProtocolServerTool::schemaProperty(u"integer"_s,
                                                   u"Identifier of the collection (see mail_list_folders, calendar_list and contact_list_address_books)"_s)},
            {u"recursive"_s, McpProtocolServerTool::schemaProperty(u"boolean"_s, u"Also synchronize the sub-collections (default false)"_s)}},
        {u"id"_s});
    TextAutoGenerateTextMcpProtocolCore::McpProtocolToolAnnotations annotation = tool.annotations().value();
    annotation.setIdempotentHint(true);
    tool.setAnnotations(annotation);
    ToolUtils::addToolMeta(tool, ToolUtils::Akonadi);
    return tool;
}

void AkonadiSyncCollectionTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const auto arguments = call->arguments();
    const std::optional<qint64> collectionId = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(arguments.value(u"id"_s));
    if (!collectionId || *collectionId < 0) {
        call->finishWithText(i18n("Argument id must be a positive integer"), true);
        return;
    }

    bool recursive = false;
    const QJsonValue recursiveValue = arguments.value(u"recursive"_s);
    if (const std::optional<bool> recursiveBool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::boolean(recursiveValue)) {
        recursive = *recursiveBool;
    } else if (TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(recursiveValue)) {
        call->finishWithText(i18n("Argument recursive must be a boolean"), true);
        return;
    }

    auto job = new AkonadiSyncCollectionToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->setCollectionId(*collectionId);
    job->setRecursive(recursive);
    job->start();
}
