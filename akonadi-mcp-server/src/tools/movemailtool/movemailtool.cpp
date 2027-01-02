/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "movemailtool.h"
#include "common/toolutils.h"
#include "movemailtooljob.h"
#include <KLocalizedString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolToolAnnotations>

using namespace Qt::Literals::StringLiterals;

MoveMailTool::MoveMailTool() = default;
MoveMailTool::~MoveMailTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool MoveMailTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"mail_move"_s,
        i18n("Move Mail"),
        u"Move a mail to another Akonadi mail folder. The destination is given either by folder or by folder_id"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Modify,
        QMap<QString, QJsonObject>{
            {u"id"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier of the mail item (see mail_search)"_s)},
            {u"folder"_s,
             McpProtocolServerTool::schemaProperty(
                 u"string"_s,
                 u"Name of the destination folder (Archives) or its path from the account, separated by '/' (Local Folders/Archives). Case insensitive"_s)},
            {u"folder_id"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier of the destination folder (see mail_list_folders)"_s)}},
        {u"id"_s});
    TextAutoGenerateTextMcpProtocolCore::McpProtocolToolAnnotations annotation = tool.annotations().value();
    annotation.setIdempotentHint(true);
    tool.setAnnotations(annotation);
    ToolUtils::addToolMeta(tool, ToolUtils::Mail);
    return tool;
}

void MoveMailTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    if (auto job = MoveMailToolJob::createFromArguments(call)) {
        job->start();
    }
}
