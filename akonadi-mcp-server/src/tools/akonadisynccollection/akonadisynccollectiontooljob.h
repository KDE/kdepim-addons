/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "common/tooljobbase.h"
#include <Akonadi/Collection>

class AkonadiSyncCollectionToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    explicit AkonadiSyncCollectionToolJob(QObject *parent = nullptr);
    ~AkonadiSyncCollectionToolJob() override;

    [[nodiscard]] bool canStart() const override;

    void setCollectionId(Akonadi::Collection::Id id);
    void setRecursive(bool recursive);

protected:
    void startJob() override;
    [[nodiscard]] QString invalidArgumentsMessage() const override;

private:
    void slotCollectionFetchResult(KJob *job);
    Akonadi::Collection::Id mCollectionId = -1;
    bool mRecursive = false;
};
