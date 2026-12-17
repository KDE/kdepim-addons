/*
  SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "kaichataddressbookplugin.h"
#include "kaichataddressbookplugindialog.h"
#include "kaichataddressbookpluginjob.h"
#include "kaichataddressbookpluginutils.h"
#include <KLocalizedString>
#include <KPluginFactory>
K_PLUGIN_CLASS_WITH_JSON(KAIChatAddressBookPlugin, "kaichat_addressbook.json")

using namespace Qt::Literals::StringLiterals;
KAIChatAddressBookPlugin::KAIChatAddressBookPlugin(QObject *parent, const QVariantList &)
    : TextAutoGenerateTextToolPlugin{parent}
{
    mToolNameId = "addressbook_plugin"_ba;
    {
        TextAutoGenerateText::TextAutoGenerateTextToolPluginProperty prop;
        prop.setDescription(kli18n("AddressBook info"));
        prop.setName(KAIChatAddressBookPluginUtils::convertAddressBookPropertyNameEnumToString(
            KAIChatAddressBookPluginUtils::AddressBookPropertyNameEnum::AddressBookInfo));
        prop.setTypeElements({KAIChatAddressBookPluginUtils::convertAddressBookEnumToString(KAIChatAddressBookPluginUtils::Email),
                              KAIChatAddressBookPluginUtils::convertAddressBookEnumToString(KAIChatAddressBookPluginUtils::Birthday),
                              KAIChatAddressBookPluginUtils::convertAddressBookEnumToString(KAIChatAddressBookPluginUtils::Address)});
        mProperties.append(std::move(prop));
    }
    {
        TextAutoGenerateText::TextAutoGenerateTextToolPluginProperty prop;
        prop.setDescription(kli18n("Name of user"));
        prop.setName(
            KAIChatAddressBookPluginUtils::convertAddressBookPropertyNameEnumToString(KAIChatAddressBookPluginUtils::AddressBookPropertyNameEnum::UserName));
        mProperties.append(std::move(prop));
    }
    mRequired = {
        KAIChatAddressBookPluginUtils::convertAddressBookPropertyNameEnumToString(KAIChatAddressBookPluginUtils::AddressBookPropertyNameEnum::AddressBookInfo),
        KAIChatAddressBookPluginUtils::convertAddressBookPropertyNameEnumToString(KAIChatAddressBookPluginUtils::AddressBookPropertyNameEnum::UserName)};
}

KAIChatAddressBookPlugin::~KAIChatAddressBookPlugin() = default;

QString KAIChatAddressBookPlugin::displayName() const
{
    return i18n("Get Info From AddressBook");
}

QString KAIChatAddressBookPlugin::description() const
{
    return i18n("Use this tool to get user info from akonadi database");
}

QString KAIChatAddressBookPlugin::iconName() const
{
    return u"office-address-book"_s;
}

int KAIChatAddressBookPlugin::order() const
{
    return 25;
}

void KAIChatAddressBookPlugin::showConfigureDialog(QWidget *parent)
{
    KAIChatAddressBookPluginDialog dlg(this, parent);
    dlg.exec();
}

TextAutoGenerateText::TextAutoGenerateTextToolPluginJob *KAIChatAddressBookPlugin::callTool()
{
    return new KAIChatAddressBookPluginJob(this);
}

#if TEXTAUTOGENERATETEXT_VERSION >= QT_VERSION_CHECK(2, 3, 63)
TextAutoGenerateText::TextAutoGenerateTextToolPlugin::TextToolCategory KAIChatAddressBookPlugin::toolCategory() const
{
    return TextToolCategory::Pim;
}
#endif

#include "kaichataddressbookplugin.moc"
#include "moc_kaichataddressbookplugin.cpp"
