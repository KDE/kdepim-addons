/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once
#include "textautogeneratetext_version.h"

#include <QVariant>
#include <TextAutoGenerateText/TextAutoGenerateTextToolPlugin>
class KAIChatAddressBookPlugin : public TextAutoGenerateText::TextAutoGenerateTextToolPlugin
{
    Q_OBJECT
public:
    explicit KAIChatAddressBookPlugin(QObject *parent = nullptr, const QVariantList & = {});
    ~KAIChatAddressBookPlugin() override;

    [[nodiscard]] QString displayName() const override;
    [[nodiscard]] QString description() const override;

    void showConfigureDialog(QWidget *parent) override;

    [[nodiscard]] TextAutoGenerateText::TextAutoGenerateTextToolPluginJob *callTool() override;

    [[nodiscard]] QString iconName() const override;
    [[nodiscard]] int order() const override;
#if TEXTAUTOGENERATETEXT_VERSION >= QT_VERSION_CHECK(2, 3, 63)
    [[nodiscard]] TextAutoGenerateText::TextAutoGenerateTextToolPlugin::TextToolCategory toolCategory() const override;
#endif
};
