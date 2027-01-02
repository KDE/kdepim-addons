/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "common/tooljobbase.h"
#include <Akonadi/Tag>

class AkonadiDeleteTagToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    explicit AkonadiDeleteTagToolJob(QObject *parent = nullptr);
    ~AkonadiDeleteTagToolJob() override;

    [[nodiscard]] bool canStart() const override;

    void setTagId(Akonadi::Tag::Id id);

protected:
    void startJob() override;
    [[nodiscard]] QString invalidArgumentsMessage() const override;

private:
    void slotTagFetchResult(KJob *job);
    void slotTagDeleteResult(KJob *job);
    QString mName;
    Akonadi::Tag::Id mTagId = -1;
};
