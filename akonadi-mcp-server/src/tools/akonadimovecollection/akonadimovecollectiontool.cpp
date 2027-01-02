/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "akonadimovecollectiontool.h"
#include "akonadimovecollectiontooljob.h"
#include "common/toolutils.h"
#include <KLocalizedString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolToolAnnotations>

using namespace Qt::Literals::StringLiterals;
AkonadiMoveCollectionTool::AkonadiMoveCollectionTool() = default;
AkonadiMoveCollectionTool::~AkonadiMoveCollectionTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool AkonadiMoveCollectionTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"akonadi_collection_move"_s,
        i18n("Akonadi Move Collection"),
        u"Move an Akonadi collection (mail folder, calendar or address book) with its sub-collections and items under another parent collection"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Modify,
        QMap<QString, QJsonObject>{{u"id"_s,
                                    McpProtocolServerTool::schemaProperty(
                                        u"integer"_s,
                                        u"Identifier of the collection to move (see mail_list_folders, calendar_list and contact_list_address_books)"_s)},
                                   {u"parent_id"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier of the new parent collection"_s)}},
        {u"id"_s, u"parent_id"_s});
    TextAutoGenerateTextMcpProtocolCore::McpProtocolToolAnnotations annotation = tool.annotations().value();
    annotation.setIdempotentHint(true);
    tool.setAnnotations(annotation);
    ToolUtils::addToolMeta(tool, ToolUtils::Akonadi);
    return tool;
}

void AkonadiMoveCollectionTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const auto arguments = call->arguments();
    const std::optional<qint64> collectionId = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(arguments.value(u"id"_s));
    if (!collectionId || *collectionId < 0) {
        call->finishWithText(i18n("Argument id must be a positive integer"), true);
        return;
    }
    const std::optional<qint64> parentId = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(arguments.value(u"parent_id"_s));
    if (!parentId || *parentId < 0) {
        call->finishWithText(i18n("Argument parent_id must be a positive integer"), true);
        return;
    }
    if (*collectionId == *parentId) {
        call->finishWithText(i18n("A collection cannot be moved into itself"), true);
        return;
    }

    auto job = new AkonadiMoveCollectionToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->setCollectionId(*collectionId);
    job->setParentId(*parentId);
    job->start();
}
