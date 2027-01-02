/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "common/tooljobbase.h"
#include <Akonadi/Item>
#include <QStringList>
#include <optional>

namespace KContacts
{
class ContactGroup;
}

class UpdateContactGroupToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    struct ContactGroupChanges {
        std::optional<QString> name;
        // Members which are stored in an address book, handled as references
        QList<Akonadi::Item::Id> addContactIds;
        QList<Akonadi::Item::Id> removeContactIds;
        // Members which are not in an address book, handled as data
        QStringList addEmails;
        QStringList removeEmails;
        [[nodiscard]] bool isEmpty() const;
    };

    explicit UpdateContactGroupToolJob(QObject *parent = nullptr);
    ~UpdateContactGroupToolJob() override;

    [[nodiscard]] bool canStart() const override;

    void setItemId(Akonadi::Item::Id itemId);
    void setChanges(const ContactGroupChanges &changes);

protected:
    void startJob() override;
    [[nodiscard]] QString invalidArgumentsMessage() const override;

private:
    void slotContactFetchResult(KJob *job);
    void fetchContactGroup();
    void slotContactGroupFetchResult(KJob *job);
    void slotItemModifyResult(KJob *job);
    [[nodiscard]] bool applyChanges(KContacts::ContactGroup &contactGroup);
    Akonadi::Item::Id mItemId = -1;
    ContactGroupChanges mChanges;
};
