/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "akonadilisttagstool.h"
#include "akonadilisttagstooljob.h"
#include "common/toolutils.h"
#include <KLocalizedString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

using namespace Qt::Literals::StringLiterals;
AkonadiListTagsTool::AkonadiListTagsTool() = default;
AkonadiListTagsTool::~AkonadiListTagsTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool AkonadiListTagsTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool =
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(u"akonadi_list_tags"_s,
                                                                               i18n("Akonadi List Tags"),
                                                                               u"List the Akonadi tags"_s,
                                                                               TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::ReadOnly);
    ToolUtils::addToolMeta(tool, ToolUtils::Akonadi);
    return tool;
}

void AkonadiListTagsTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    auto job = new AkonadiListTagsToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->start();
}
