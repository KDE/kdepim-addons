/*
   SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "autogenerateconfigureaskinfo.h"

#include <QAbstractListModel>
#include <cstdint>

class AutogenerateConfigureAskModel : public QAbstractListModel
{
    Q_OBJECT
public:
    enum AskRoles : uint16_t {
        TitleRole = Qt::UserRole + 1,
        TextRole,
        EnabledRole,
        OrderRole,
    };

    explicit AutogenerateConfigureAskModel(QObject *parent = nullptr);
    ~AutogenerateConfigureAskModel() override;

    [[nodiscard]] int rowCount(const QModelIndex & = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override;
    [[nodiscard]] bool setData(const QModelIndex &index, const QVariant &value, int role) override;
    [[nodiscard]] bool moveRows(const QModelIndex &sourceParent, int sourceRow, int count, const QModelIndex &destinationParent, int destinationChild) override;
    [[nodiscard]] Qt::ItemFlags flags(const QModelIndex &index) const override;
    [[nodiscard]] Qt::DropActions supportedDropActions() const override;
    [[nodiscard]] Qt::DropActions supportedDragActions() const override;

    [[nodiscard]] QStringList mimeTypes() const override;

    [[nodiscard]] QList<AutogenerateConfigureAskInfo> askInfos() const;
    void setAskInfos(const QList<AutogenerateConfigureAskInfo> &newAskItems);

    void addItem(const AutogenerateConfigureAskInfo &msg);
    void removeItem(int index);

private:
    QList<AutogenerateConfigureAskInfo> mAskInfos;
};
