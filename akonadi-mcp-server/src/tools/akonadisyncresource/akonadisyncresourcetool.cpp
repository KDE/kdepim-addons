/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "akonadisyncresourcetool.h"
#include "common/toolutils.h"
#include <Akonadi/AgentInstance>
#include <Akonadi/AgentManager>
#include <Akonadi/AgentType>
#include <KLocalizedString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

using namespace Qt::Literals::StringLiterals;
AkonadiSyncResourceTool::AkonadiSyncResourceTool() = default;
AkonadiSyncResourceTool::~AkonadiSyncResourceTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool AkonadiSyncResourceTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"akonadi_sync_resource"_s,
        i18n("Akonadi Sync Resource"),
        u"Synchronize an Akonadi resource (fetch new data from its server)"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Modify,
        QMap<QString, QJsonObject>{
            {u"id"_s, McpProtocolServerTool::schemaProperty(u"string"_s, u"Identifier of the resource (see akonadi_resources_status)"_s)}},
        {u"id"_s});
    TextAutoGenerateTextMcpProtocolCore::McpProtocolToolAnnotations annotation = tool.annotations().value();
    annotation.setIdempotentHint(true);
    tool.setAnnotations(annotation);
    ToolUtils::addToolMeta(tool, ToolUtils::Akonadi);
    return tool;
}

void AkonadiSyncResourceTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const QJsonValue idValue = call->arguments().value(u"id"_s);
    const QString identifier = idValue.toString().trimmed();
    if (!idValue.isString() || identifier.isEmpty()) {
        call->finishWithText(i18n("Argument id must be a non-empty string"), true);
        return;
    }

    Akonadi::AgentInstance instance = Akonadi::AgentManager::self()->instance(identifier);
    if (!instance.isValid() || !instance.type().capabilities().contains(u"Resource"_s)) {
        call->finishWithText(i18n("No Akonadi resource %1 found", identifier), true);
        return;
    }
    if (!instance.isOnline()) {
        call->finishWithText(i18n("Akonadi resource %1 is offline", identifier), true);
        return;
    }
    instance.synchronize();
    call->finishWithText(i18n("Synchronization of Akonadi resource %1 started", identifier));
}
