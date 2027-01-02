/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "common/tooljobbase.h"

class AkonadiListTagsToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    explicit AkonadiListTagsToolJob(QObject *parent = nullptr);
    ~AkonadiListTagsToolJob() override;

protected:
    void startJob() override;

private:
    void slotResult(KJob *job);
};
