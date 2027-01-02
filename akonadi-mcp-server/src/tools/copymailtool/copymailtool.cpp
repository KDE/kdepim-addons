/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "copymailtool.h"
#include "common/toolutils.h"
#include "movemailtool/movemailtooljob.h"
#include <KLocalizedString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

using namespace Qt::Literals::StringLiterals;

CopyMailTool::CopyMailTool() = default;
CopyMailTool::~CopyMailTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool CopyMailTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"mail_copy"_s,
        i18n("Copy Mail"),
        u"Copy a mail to another Akonadi mail folder, the original mail is kept. The destination is given either by folder or by folder_id. "
        u"Use mail_move to move it instead"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Modify,
        QMap<QString, QJsonObject>{
            {u"id"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier of the mail item (see mail_search)"_s)},
            {u"folder"_s,
             McpProtocolServerTool::schemaProperty(
                 u"string"_s,
                 u"Name of the destination folder (Archives) or its path from the account, separated by '/' (Local Folders/Archives). Case insensitive"_s)},
            {u"folder_id"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier of the destination folder (see mail_list_folders)"_s)}},
        {u"id"_s});
    ToolUtils::addToolMeta(tool, ToolUtils::Mail);
    return tool;
}

void CopyMailTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    if (auto job = MoveMailToolJob::createFromArguments(call)) {
        job->setCopy(true);
        job->start();
    }
}
