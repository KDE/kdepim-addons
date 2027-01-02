/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "common/tooljobbase.h"
#include <Akonadi/Collection>

class AkonadiRenameCollectionToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    explicit AkonadiRenameCollectionToolJob(QObject *parent = nullptr);
    ~AkonadiRenameCollectionToolJob() override;

    [[nodiscard]] bool canStart() const override;

    void setCollectionId(Akonadi::Collection::Id id);
    void setName(const QString &name);

protected:
    void startJob() override;
    [[nodiscard]] QString invalidArgumentsMessage() const override;

private:
    void slotCollectionFetchResult(KJob *job);
    void slotCollectionModifyResult(KJob *job);
    QString mName;
    QString mOldName;
    Akonadi::Collection::Id mCollectionId = -1;
};
