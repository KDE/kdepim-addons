/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "akonadicreatetagtool.h"
#include "akonadicreatetagtooljob.h"
#include "common/toolutils.h"
#include <KLocalizedString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

using namespace Qt::Literals::StringLiterals;
AkonadiCreateTagTool::AkonadiCreateTagTool() = default;
AkonadiCreateTagTool::~AkonadiCreateTagTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool AkonadiCreateTagTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"akonadi_tag_create"_s,
        i18n("Akonadi Create Tag"),
        u"Create an Akonadi tag, optionally as a child of another tag. Use mail_tag to add it to a mail"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Modify,
        QMap<QString, QJsonObject>{
            {u"name"_s, McpProtocolServerTool::schemaProperty(u"string"_s, u"Name of the new tag"_s)},
            {u"parent_id"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier of the parent tag (see akonadi_list_tags)"_s)}},
        {u"name"_s});
    ToolUtils::addToolMeta(tool, ToolUtils::Akonadi);
    return tool;
}

void AkonadiCreateTagTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const auto arguments = call->arguments();
    std::optional<QString> name;
    if (!TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::readOptionalString(arguments, u"name"_s, name)) {
        call->finishWithText(i18n("Argument name must be a string"), true);
        return;
    }
    if (!name || name->trimmed().isEmpty()) {
        call->finishWithText(i18n("Argument name must not be empty"), true);
        return;
    }

    qint64 parentId = -1;
    if (const QJsonValue parentValue = arguments.value(u"parent_id"_s);
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(parentValue)) {
        const std::optional<qint64> parentArgument = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(parentValue);
        if (!parentArgument || *parentArgument < 0) {
            call->finishWithText(i18n("Argument parent_id must be a positive integer"), true);
            return;
        }
        parentId = *parentArgument;
    }

    auto job = new AkonadiCreateTagToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->setName(name->trimmed());
    job->setParentId(parentId);
    job->start();
}
