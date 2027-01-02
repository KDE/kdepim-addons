/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "common/tooljobbase.h"
#include <Akonadi/Collection>

class AkonadiMoveCollectionToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    explicit AkonadiMoveCollectionToolJob(QObject *parent = nullptr);
    ~AkonadiMoveCollectionToolJob() override;

    [[nodiscard]] bool canStart() const override;

    void setCollectionId(Akonadi::Collection::Id id);
    void setParentId(Akonadi::Collection::Id id);

protected:
    void startJob() override;
    [[nodiscard]] QString invalidArgumentsMessage() const override;

private:
    void slotCollectionFetchResult(KJob *job);
    void slotCollectionMoveResult(KJob *job);
    QString mName;
    QString mParentName;
    Akonadi::Collection::Id mCollectionId = -1;
    Akonadi::Collection::Id mParentId = -1;
};
