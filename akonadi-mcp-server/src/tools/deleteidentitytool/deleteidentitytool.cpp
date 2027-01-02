/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "deleteidentitytool.h"
#include "common/toolutils.h"
#include <KIdentityManagementCore/Identity>
#include <KIdentityManagementCore/IdentityManager>
#include <KLocalizedString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolToolAnnotations>

using namespace Qt::Literals::StringLiterals;

DeleteIdentityTool::DeleteIdentityTool() = default;
DeleteIdentityTool::~DeleteIdentityTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool DeleteIdentityTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"mail_delete_identity"_s,
        i18n("Delete Identity"),
        u"Delete a mail identity. The last identity cannot be deleted. When the default identity is deleted, another one becomes the default. "
        u"This cannot be undone"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Destructive,
        QMap<QString, QJsonObject>{
            {u"identity_id"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier (uoid) of the identity (see mail_list_identities)"_s)}},
        {u"identity_id"_s});
    TextAutoGenerateTextMcpProtocolCore::McpProtocolToolAnnotations annotation = tool.annotations().value();
    annotation.setIdempotentHint(true);
    tool.setAnnotations(annotation);
    ToolUtils::addToolMeta(tool, ToolUtils::Mail);
    return tool;
}

void DeleteIdentityTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const std::optional<qint64> uoidArgument =
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(call->arguments().value(u"identity_id"_s));
    if (!uoidArgument || *uoidArgument < 0) {
        call->finishWithText(i18n("Argument identity_id must be a non-negative integer"), true);
        return;
    }
    const uint uoid = static_cast<uint>(*uoidArgument);
    auto manager = KIdentityManagementCore::IdentityManager::self();
    const KIdentityManagementCore::Identity &identity = manager->identityForUoid(uoid);
    if (identity.isNull()) {
        call->finishWithText(i18n("No identity found with id %1", QString::number(uoid)), true);
        return;
    }
    const QString identityName = identity.identityName();
    // removeIdentity() refuses to remove the last identity
    if (!manager->removeIdentity(identityName)) {
        call->finishWithText(i18n("Identity “%1” cannot be deleted: it is the last identity", identityName), true);
        return;
    }
    manager->commit();

    call->finishWithText(
        i18n("Identity “%1” deleted (uoid %2). Default identity: “%3”", identityName, QString::number(uoid), manager->defaultIdentity().identityName()));
}
