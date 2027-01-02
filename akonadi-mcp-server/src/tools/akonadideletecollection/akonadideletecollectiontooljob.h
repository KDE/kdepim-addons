/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "common/tooljobbase.h"
#include <Akonadi/Collection>

class AkonadiDeleteCollectionToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    explicit AkonadiDeleteCollectionToolJob(QObject *parent = nullptr);
    ~AkonadiDeleteCollectionToolJob() override;

    [[nodiscard]] bool canStart() const override;

    void setCollectionId(Akonadi::Collection::Id id);

protected:
    void startJob() override;
    [[nodiscard]] QString invalidArgumentsMessage() const override;

private:
    void slotCollectionFetchResult(KJob *job);
    void slotCollectionDeleteResult(KJob *job);
    QString mName;
    Akonadi::Collection::Id mCollectionId = -1;
};
