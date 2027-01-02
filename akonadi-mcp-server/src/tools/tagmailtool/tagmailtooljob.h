/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "common/tooljobbase.h"
#include <Akonadi/Tag>

class TagMailToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    explicit TagMailToolJob(QObject *parent = nullptr);
    ~TagMailToolJob() override;

    [[nodiscard]] bool canStart() const override;

    void setItemId(qint64 newItemId);
    void setAddTagIds(const QList<Akonadi::Tag::Id> &ids);
    void setRemoveTagIds(const QList<Akonadi::Tag::Id> &ids);

protected:
    void startJob() override;
    [[nodiscard]] QString invalidArgumentsMessage() const override;

private:
    void slotItemFetchResult(KJob *job);
    void slotItemModifyResult(KJob *job);
    qint64 mItemId = -1;
    QList<Akonadi::Tag::Id> mAddTagIds;
    QList<Akonadi::Tag::Id> mRemoveTagIds;
};
