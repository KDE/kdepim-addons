/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "common/tooljobbase.h"
#include <Akonadi/Tag>

class AkonadiRenameTagToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    explicit AkonadiRenameTagToolJob(QObject *parent = nullptr);
    ~AkonadiRenameTagToolJob() override;

    [[nodiscard]] bool canStart() const override;

    void setTagId(Akonadi::Tag::Id id);
    void setName(const QString &name);

protected:
    void startJob() override;
    [[nodiscard]] QString invalidArgumentsMessage() const override;

private:
    void slotTagFetchResult(KJob *job);
    void slotTagModifyResult(KJob *job);
    QString mName;
    QString mOldName;
    Akonadi::Tag::Id mTagId = -1;
};
