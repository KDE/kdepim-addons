/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <Akonadi/Collection>
#include <QHash>
#include <QList>
#include <QString>
#include <cstdint>
class QJsonValue;
namespace TextAutoGenerateTextMcpProtocolCore
{
class McpProtocolMeta;
class McpProtocolServerToolCall;
class McpProtocolTool;
}
namespace ToolUtils
{
enum TitleType : uint8_t {
    Mail,
    Contact,
    Calendar,
    Akonadi,
};

void addToolMeta(TextAutoGenerateTextMcpProtocolCore::McpProtocolMeta &meta, TitleType type);
// Add group meta to the tool, existing meta values are kept.
void addToolMeta(TextAutoGenerateTextMcpProtocolCore::McpProtocolTool &tool, TitleType type);
[[nodiscard]] QString groupFromType(TitleType type);
[[nodiscard]] QString groupTitleFromType(TitleType type);
// Path of the collection from its top-level (resource) collection, separated by '/'
[[nodiscard]] QString collectionPath(const Akonadi::Collection &collection, const QHash<Akonadi::Collection::Id, Akonadi::Collection> &collections);
// Appends the ids of a JSON array of non-negative integers to ids, an undefined or null value adds none.
// Returns false if value is not such an array; ids may then hold part of them.
[[nodiscard]] bool readIdList(const QJsonValue &value, QList<qint64> &ids);
// Sets value from the boolean argument name, left unchanged when the argument is absent.
// Returns false and finishes the call when the argument is not a boolean.
[[nodiscard]] bool readOptionalBoolean(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call, const QString &name, bool &value);
}
