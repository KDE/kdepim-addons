/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "common/tooljobbase.h"
#include <Akonadi/Collection>
#include <QDateTime>

class ListMailsToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    explicit ListMailsToolJob(QObject *parent = nullptr);
    ~ListMailsToolJob() override;

    [[nodiscard]] bool canStart() const override;

    void setFolderId(Akonadi::Collection::Id id);
    void setUnreadOnly(bool unreadOnly);
    void setImportantOnly(bool importantOnly);
    void setLimit(int limit);
    void setSince(const QDateTime &since);

protected:
    void startJob() override;
    [[nodiscard]] QString invalidArgumentsMessage() const override;

private:
    void slotFlagsFetchResult(KJob *job);
    void slotEnvelopeFetchResult(KJob *job);
    [[nodiscard]] QString noMatchingMailMessage() const;
    QDateTime mSince;
    Akonadi::Collection::Id mFolderId = -1;
    int mLimit = 20;
    int mMailCount = 0;
    int mUnreadCount = 0;
    int mMatchingCount = 0;
    bool mUnreadOnly = false;
    bool mImportantOnly = false;
};
