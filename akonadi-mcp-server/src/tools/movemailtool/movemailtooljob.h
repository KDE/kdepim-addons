/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "common/tooljobbase.h"
#include <Akonadi/Collection>
#include <Akonadi/Item>

// Moves a mail, or copies it when setCopy(true) is called
class MoveMailToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    explicit MoveMailToolJob(QObject *parent = nullptr);
    ~MoveMailToolJob() override;

    // Reads the id, folder and folder_id arguments of the call. On invalid arguments, finishes the call with an error and returns nullptr
    [[nodiscard]] static MoveMailToolJob *createFromArguments(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call);

    [[nodiscard]] bool canStart() const override;

    void setItemId(qint64 itemId);
    // Destination given by id, otherwise by folder name or path
    void setFolderId(qint64 folderId);
    void setFolder(const QString &folder);
    void setCopy(bool copy);

protected:
    void startJob() override;
    [[nodiscard]] QString invalidArgumentsMessage() const override;

private:
    void slotItemFetchResult(KJob *job);
    void slotCollectionFetchResult(KJob *job);
    void slotTransferResult(KJob *job);
    void transferItem(const Akonadi::Collection &destination, const QString &destinationName);
    qint64 mItemId = -1;
    qint64 mFolderId = -1;
    QString mFolder;
    bool mCopy = false;
    Akonadi::Item mItem;
};
