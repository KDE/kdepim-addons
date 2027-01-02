/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "akonadideletetagtool.h"
#include "akonadideletetagtooljob.h"
#include "common/toolutils.h"
#include <KLocalizedString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolToolAnnotations>

using namespace Qt::Literals::StringLiterals;
AkonadiDeleteTagTool::AkonadiDeleteTagTool() = default;
AkonadiDeleteTagTool::~AkonadiDeleteTagTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool AkonadiDeleteTagTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"akonadi_tag_delete"_s,
        i18n("Akonadi Delete Tag"),
        u"Delete an Akonadi tag. The tag is removed from all the items which have it. This cannot be undone"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Destructive,
        QMap<QString, QJsonObject>{{u"id"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier of the tag (see akonadi_list_tags)"_s)}},
        {u"id"_s});
    TextAutoGenerateTextMcpProtocolCore::McpProtocolToolAnnotations annotation = tool.annotations().value();
    annotation.setIdempotentHint(true);
    tool.setAnnotations(annotation);
    ToolUtils::addToolMeta(tool, ToolUtils::Akonadi);
    return tool;
}

void AkonadiDeleteTagTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const std::optional<qint64> tagId = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(call->arguments().value(u"id"_s));
    if (!tagId || *tagId < 0) {
        call->finishWithText(i18n("Argument id must be a positive integer"), true);
        return;
    }

    auto job = new AkonadiDeleteTagToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->setTagId(*tagId);
    job->start();
}
