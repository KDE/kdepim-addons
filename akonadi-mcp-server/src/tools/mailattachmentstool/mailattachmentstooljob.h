/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include "common/tooljobbase.h"
#include <QString>
#include <memory>
#include <optional>

namespace KMime
{
class Content;
class Message;
}

class MailAttachmentsToolJob : public ToolJobBase
{
    Q_OBJECT
public:
    explicit MailAttachmentsToolJob(QObject *parent = nullptr);
    ~MailAttachmentsToolJob() override;

    [[nodiscard]] bool canStart() const override;

    void setItemId(qint64 newItemId);
    // 1-based index of the attachment to extract, 0 lists the attachments
    void setAttachmentIndex(int index);
    void setMaximumLength(int length);

    // Text of an attachment, std::nullopt when its type is not a text type
    [[nodiscard]] static std::optional<QString> attachmentText(KMime::Content *attachment);

protected:
    void startJob() override;
    [[nodiscard]] QString invalidArgumentsMessage() const override;

private:
    void slotItemFetchResult(KJob *job);
    [[nodiscard]] QString listAttachments(const std::shared_ptr<KMime::Message> &message) const;
    [[nodiscard]] std::pair<QString, bool> extractAttachment(const std::shared_ptr<KMime::Message> &message) const;
    qint64 mItemId = -1;
    int mAttachmentIndex = 0;
    int mMaximumLength = 0;
};
