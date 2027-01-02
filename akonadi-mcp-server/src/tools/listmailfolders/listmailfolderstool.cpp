/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "listmailfolderstool.h"
#include "common/toolutils.h"
#include "listmailfolderstooljob.h"
#include <KLocalizedString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

using namespace Qt::Literals::StringLiterals;
ListMailFoldersTool::ListMailFoldersTool() = default;
ListMailFoldersTool::~ListMailFoldersTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool ListMailFoldersTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"mail_list_folders"_s,
        i18n("List Mail Folders"),
        u"List the Akonadi mail folders with their path, identifier (folder_id) and unread count"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::ReadOnly);
    ToolUtils::addToolMeta(tool, ToolUtils::Mail);
    return tool;
}

void ListMailFoldersTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    auto job = new ListMailFoldersToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->start();
}
