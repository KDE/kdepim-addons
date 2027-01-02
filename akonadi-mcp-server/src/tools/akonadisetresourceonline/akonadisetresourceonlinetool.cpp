/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "akonadisetresourceonlinetool.h"
#include "common/toolutils.h"
#include <Akonadi/AgentInstance>
#include <Akonadi/AgentManager>
#include <Akonadi/AgentType>
#include <KLocalizedString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

using namespace Qt::Literals::StringLiterals;
AkonadiSetResourceOnlineTool::AkonadiSetResourceOnlineTool() = default;
AkonadiSetResourceOnlineTool::~AkonadiSetResourceOnlineTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool AkonadiSetResourceOnlineTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"akonadi_set_resource_online"_s,
        i18n("Akonadi Set Resource Online"),
        u"Switch an Akonadi resource online or offline. An offline resource does not contact its server"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Modify,
        QMap<QString, QJsonObject>{
            {u"id"_s, McpProtocolServerTool::schemaProperty(u"string"_s, u"Identifier of the resource (see akonadi_resources_status)"_s)},
            {u"online"_s, McpProtocolServerTool::schemaProperty(u"boolean"_s, u"True to switch the resource online, false to switch it offline"_s)}},
        {u"id"_s, u"online"_s});
    TextAutoGenerateTextMcpProtocolCore::McpProtocolToolAnnotations annotation = tool.annotations().value();
    annotation.setIdempotentHint(true);
    tool.setAnnotations(annotation);
    ToolUtils::addToolMeta(tool, ToolUtils::Akonadi);
    return tool;
}

void AkonadiSetResourceOnlineTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const auto arguments = call->arguments();
    const QJsonValue idValue = arguments.value(u"id"_s);
    const QString identifier = idValue.toString().trimmed();
    if (!idValue.isString() || identifier.isEmpty()) {
        call->finishWithText(i18n("Argument id must be a non-empty string"), true);
        return;
    }
    const std::optional<bool> online = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::boolean(arguments.value(u"online"_s));
    if (!online) {
        call->finishWithText(i18n("Argument online must be a boolean"), true);
        return;
    }

    Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(identifier);
    if (!instance.isValid() || !instance.type().capabilities().contains(u"Resource"_s)) {
        call->finishWithText(i18n("No Akonadi resource %1 found", identifier), true);
        return;
    }
    if (instance.isOnline() == *online) {
        call->finishWithText(*online ? i18n("Akonadi resource %1 is already online", identifier) : i18n("Akonadi resource %1 is already offline", identifier));
        return;
    }
    instance.setIsOnline(*online);
    call->finishWithText(*online ? i18n("Akonadi resource %1 switched online", identifier) : i18n("Akonadi resource %1 switched offline", identifier));
}
