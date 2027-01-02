/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "akonadirenametagtool.h"
#include "akonadirenametagtooljob.h"
#include "common/toolutils.h"
#include <KLocalizedString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolToolAnnotations>

using namespace Qt::Literals::StringLiterals;
AkonadiRenameTagTool::AkonadiRenameTagTool() = default;
AkonadiRenameTagTool::~AkonadiRenameTagTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool AkonadiRenameTagTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"akonadi_tag_rename"_s,
        i18n("Akonadi Rename Tag"),
        u"Rename an Akonadi tag. The items which have this tag keep it"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Modify,
        QMap<QString, QJsonObject>{{u"id"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier of the tag (see akonadi_list_tags)"_s)},
                                   {u"name"_s, McpProtocolServerTool::schemaProperty(u"string"_s, u"New name of the tag"_s)}},
        {u"id"_s, u"name"_s});
    TextAutoGenerateTextMcpProtocolCore::McpProtocolToolAnnotations annotation = tool.annotations().value();
    annotation.setIdempotentHint(true);
    tool.setAnnotations(annotation);
    ToolUtils::addToolMeta(tool, ToolUtils::Akonadi);
    return tool;
}

void AkonadiRenameTagTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const auto arguments = call->arguments();
    const std::optional<qint64> tagId = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(arguments.value(u"id"_s));
    if (!tagId || *tagId < 0) {
        call->finishWithText(i18n("Argument id must be a positive integer"), true);
        return;
    }

    std::optional<QString> name;
    if (!TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::readOptionalString(arguments, u"name"_s, name)) {
        call->finishWithText(i18n("Argument name must be a string"), true);
        return;
    }
    if (!name || name->trimmed().isEmpty()) {
        call->finishWithText(i18n("Argument name must not be empty"), true);
        return;
    }

    auto job = new AkonadiRenameTagToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->setTagId(*tagId);
    job->setName(name->trimmed());
    job->start();
}
