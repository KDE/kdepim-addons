/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "common/tooljobbase.h"
#include <Akonadi/Item>

namespace Akonadi
{
class Collection;
}

class ReadMailToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    explicit ReadMailToolJob(QObject *parent = nullptr);
    ~ReadMailToolJob() override;

    [[nodiscard]] bool canStart() const override;

    void setItemId(qint64 newItemId);
    void setMaximumLength(int length);

    [[nodiscard]] static QString htmlToPlainText(const QString &html);

protected:
    void startJob() override;
    [[nodiscard]] QString invalidArgumentsMessage() const override;

private:
    void slotItemFetchResult(KJob *job);
    void slotCollectionFetchResult(KJob *job);
    [[nodiscard]] QString formatMail(const Akonadi::Collection &collection) const;
    Akonadi::Item mItem;
    qint64 mItemId = -1;
    int mMaximumLength = 0;
};
