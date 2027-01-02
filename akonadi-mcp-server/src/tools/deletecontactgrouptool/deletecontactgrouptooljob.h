/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "common/tooljobbase.h"
#include <Akonadi/Item>

class DeleteContactGroupToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    explicit DeleteContactGroupToolJob(QObject *parent = nullptr);
    ~DeleteContactGroupToolJob() override;

    [[nodiscard]] bool canStart() const override;

    void setItemId(Akonadi::Item::Id itemId);

protected:
    void startJob() override;
    [[nodiscard]] QString invalidArgumentsMessage() const override;

private:
    void slotItemFetchResult(KJob *job);
    void slotItemDeleteResult(KJob *job);
    Akonadi::Item::Id mItemId = -1;
};
