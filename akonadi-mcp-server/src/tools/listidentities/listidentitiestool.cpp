/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "listidentitiestool.h"
#include "common/toolutils.h"
#include <KIdentityManagementCore/Identity>
#include <KIdentityManagementCore/IdentityManager>
#include <KLocalizedString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

using namespace Qt::Literals::StringLiterals;
ListIdentitiesTool::ListIdentitiesTool() = default;
ListIdentitiesTool::~ListIdentitiesTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool ListIdentitiesTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool =
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(u"mail_list_identities"_s,
                                                                               i18n("List Identities"),
                                                                               u"List the identities"_s,
                                                                               TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::ReadOnly);
    ToolUtils::addToolMeta(tool, ToolUtils::Mail);
    return tool;
}

void ListIdentitiesTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const auto identities = KIdentityManagementCore::IdentityManager::self();
    QStringList entries;
    for (const auto &identity : *identities) {
        QString entry = u"%1 %2 (uoid %3)"_s.arg(identity.identityName(), identity.primaryEmailAddress(), QString::number(identity.uoid()));
        if (identity.isDefault()) {
            entry += u" [default]";
        }
        entries.append(entry);
    }

    if (entries.isEmpty()) {
        call->finishWithText(i18n("No Identity found"));
    } else {
        call->finishWithText(entries.join(u'\n'));
    }
}
