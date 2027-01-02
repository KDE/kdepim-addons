/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "common/tooljobbase.h"
#include <Akonadi/Tag>

class AkonadiCreateTagToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    explicit AkonadiCreateTagToolJob(QObject *parent = nullptr);
    ~AkonadiCreateTagToolJob() override;

    [[nodiscard]] bool canStart() const override;

    void setName(const QString &name);
    // -1: top-level tag
    void setParentId(Akonadi::Tag::Id id);

protected:
    void startJob() override;
    [[nodiscard]] QString invalidArgumentsMessage() const override;

private:
    void slotTagFetchResult(KJob *job);
    void slotTagCreateResult(KJob *job);
    QString mName;
    Akonadi::Tag::Id mParentId = -1;
};
