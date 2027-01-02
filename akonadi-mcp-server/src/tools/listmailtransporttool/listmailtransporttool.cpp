/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "listmailtransporttool.h"
#include "common/toolutils.h"
#include <KLocalizedString>
#include <MailTransport/Transport>
#include <MailTransport/TransportManager>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

using namespace Qt::Literals::StringLiterals;
ListMailTransportTool::ListMailTransportTool() = default;
ListMailTransportTool::~ListMailTransportTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool ListMailTransportTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool =
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(u"mail_list_transports"_s,
                                                                               i18n("List Mail Transports"),
                                                                               u"List the mail transports (outgoing mail server accounts)"_s,
                                                                               TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::ReadOnly);
    ToolUtils::addToolMeta(tool, ToolUtils::Mail);
    return tool;
}

void ListMailTransportTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const auto manager = MailTransport::TransportManager::self();
    const int defaultTransportId = manager->defaultTransportId();
    const auto transports = manager->transports();
    QStringList entries;
    entries.reserve(transports.count());
    for (const auto &transport : transports) {
        QString entry = u"%1 %2 (id %3)"_s.arg(transport->name(), transport->host(), QString::number(transport->id()));
        if (transport->id() == defaultTransportId) {
            entry += u" [default]";
        }
        entries.append(entry);
    }

    if (entries.isEmpty()) {
        call->finishWithText(i18n("No Mail Transport found"));
    } else {
        call->finishWithText(entries.join(u'\n'));
    }
}
