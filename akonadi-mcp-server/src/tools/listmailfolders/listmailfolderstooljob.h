/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "common/tooljobbase.h"

class ListMailFoldersToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    explicit ListMailFoldersToolJob(QObject *parent = nullptr);
    ~ListMailFoldersToolJob() override;

protected:
    void startJob() override;

private:
    void slotResult(KJob *job);
};
