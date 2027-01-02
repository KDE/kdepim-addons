/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "common/tooljobbase.h"
#include <Akonadi/Collection>

class AkonadiCreateCollectionToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    explicit AkonadiCreateCollectionToolJob(QObject *parent = nullptr);
    ~AkonadiCreateCollectionToolJob() override;

    [[nodiscard]] bool canStart() const override;

    void setParentId(Akonadi::Collection::Id id);
    void setName(const QString &name);

protected:
    void startJob() override;
    [[nodiscard]] QString invalidArgumentsMessage() const override;

private:
    void slotCollectionFetchResult(KJob *job);
    void slotCollectionCreateResult(KJob *job);
    QString mName;
    Akonadi::Collection::Id mParentId = -1;
};
