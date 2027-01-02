/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "akonadicreatecollectiontool.h"
#include "akonadicreatecollectiontooljob.h"
#include "common/toolutils.h"
#include <KLocalizedString>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

using namespace Qt::Literals::StringLiterals;
AkonadiCreateCollectionTool::AkonadiCreateCollectionTool() = default;
AkonadiCreateCollectionTool::~AkonadiCreateCollectionTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool AkonadiCreateCollectionTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"akonadi_collection_create"_s,
        i18n("Akonadi Create Collection"),
        u"Create an Akonadi collection (mail folder, calendar or address book) under a parent collection. The new collection accepts the same content types as its parent"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Modify,
        QMap<QString, QJsonObject>{{u"parent_id"_s,
                                    McpProtocolServerTool::schemaProperty(
                                        u"integer"_s,
                                        u"Identifier of the parent collection (see mail_list_folders, calendar_list and contact_list_address_books)"_s)},
                                   {u"name"_s, McpProtocolServerTool::schemaProperty(u"string"_s, u"Name of the new collection"_s)}},
        {u"parent_id"_s, u"name"_s});
    ToolUtils::addToolMeta(tool, ToolUtils::Akonadi);
    return tool;
}

void AkonadiCreateCollectionTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const auto arguments = call->arguments();
    const std::optional<qint64> parentId = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(arguments.value(u"parent_id"_s));
    if (!parentId || *parentId < 0) {
        call->finishWithText(i18n("Argument parent_id must be a positive integer"), true);
        return;
    }

    std::optional<QString> name;
    if (!TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::readOptionalString(arguments, u"name"_s, name)) {
        call->finishWithText(i18n("Argument name must be a string"), true);
        return;
    }
    if (!name || name->isEmpty()) {
        call->finishWithText(i18n("Argument name must not be empty"), true);
        return;
    }
    if (name->contains(u'/')) {
        call->finishWithText(i18n("Argument name must not contain '/'"), true);
        return;
    }

    auto job = new AkonadiCreateCollectionToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->setParentId(*parentId);
    job->setName(*name);
    job->start();
}
