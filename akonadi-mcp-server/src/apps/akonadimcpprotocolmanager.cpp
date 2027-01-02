/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "akonadimcpprotocolmanager.h"
#include "akonadicreatecollection/akonadicreatecollectiontool.h"
#include "akonadicreatetag/akonadicreatetagtool.h"
#include "akonadideletecollection/akonadideletecollectiontool.h"
#include "akonadideletetag/akonadideletetagtool.h"
#include "akonadilisttags/akonadilisttagstool.h"
#include "akonadimovecollection/akonadimovecollectiontool.h"
#include "akonadirenamecollection/akonadirenamecollectiontool.h"
#include "akonadirenametag/akonadirenametagtool.h"
#include "akonadiresourcesstatus/akonadiresourcesstatustool.h"
#include "akonadisetresourceonline/akonadisetresourceonlinetool.h"
#include "akonadisynccollection/akonadisynccollectiontool.h"
#include "akonadisyncresource/akonadisyncresourcetool.h"
#include "calendareventstool/calendareventstool.h"
#include "contactgroupexpandtool/contactgroupexpandtool.h"
#include "contactsearchtool/contactsearchtool.h"
#include "copymailtool/copymailtool.h"
#include "createcontactgrouptool/createcontactgrouptool.h"
#include "createcontacttool/createcontacttool.h"
#include "createeventtool/createeventtool.h"
#include "createidentitytool/createidentitytool.h"
#include "createjournaltool/createjournaltool.h"
#include "createmailtool/createmailtool.h"
#include "createtodotool/createtodotool.h"
#include "createtransporttool/createtransporttool.h"
#include "deletecontactgrouptool/deletecontactgrouptool.h"
#include "deletecontacttool/deletecontacttool.h"
#include "deleteidentitytool/deleteidentitytool.h"
#include "deleteincidencetool/deleteincidencetool.h"
#include "editmailtool/editmailtool.h"
#include "forwardmailtool/forwardmailtool.h"
#include "freebusytool/freebusytool.h"
#include "listaddressbooks/listaddressbookstool.h"
#include "listcalendars/listcalendarstool.h"
#include "listidentities/listidentitiestool.h"
#include "listmailfolders/listmailfolderstool.h"
#include "listmails/listmailstool.h"
#include "listmailtransporttool/listmailtransporttool.h"
#include "mailattachmentstool/mailattachmentstool.h"
#include "mailsearch/searchmailtool.h"
#include "markmailtool/markmailtool.h"
#include "modifyidentitytool/modifyidentitytool.h"
#include "movemailtool/movemailtool.h"
#include "openmailtool/openmailtool.h"
#include "readmailtool/readmailtool.h"
#include "replymailtool/replymailtool.h"
#include "tagmailtool/tagmailtool.h"
#include "todolisttool/todolisttool.h"
#include "upcomingbirthdaystool/upcomingbirthdaystool.h"
#include "updatecontactgrouptool/updatecontactgrouptool.h"
#include "updatecontacttool/updatecontacttool.h"
#include "updateincidencetool/updateincidencetool.h"
#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>
#include <QCoreApplication>
#include <QUrl>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerUtils>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolSettings>
namespace
{
constexpr int toolsPageSize = 50;
}
using namespace Qt::Literals::StringLiterals;
AkonadiMcpProtocolManager::AkonadiMcpProtocolManager(QObject *parent)
    : TextAutoGenerateTextMcpProtocolCore::McpProtocolServerProtocolManager{
          TextAutoGenerateTextMcpProtocolCore::McpProtocolPlugin::TransportType::StreamableHttp,
          parent}
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolImplementation serverInfo;
    serverInfo.setName(u"akonadi_mcp_protocol"_s);
    serverInfo.setVersion(u"1.0"_s);
    setServerInfo(serverInfo);
    setInstructions(i18n("Manage information from Akonadi"));
    setToolsPageSize(toolsPageSize);

    addTool(std::make_unique<ContactSearchTool>());
    addTool(std::make_unique<ContactGroupExpandTool>());
    addTool(std::make_unique<ListAddressBooksTool>());
    addTool(std::make_unique<UpcomingBirthdaysTool>());
    addTool(std::make_unique<CalendarEventsTool>());
    addTool(std::make_unique<FreeBusyTool>());
    addTool(std::make_unique<TodoListTool>());
    addTool(std::make_unique<AkonadiResourcesStatusTool>());
    addTool(std::make_unique<CreateContactTool>());
    addTool(std::make_unique<SearchMailTool>());
    addTool(std::make_unique<CreateMailTool>());
    addTool(std::make_unique<OpenMailTool>());
    addTool(std::make_unique<ReadMailTool>());
    addTool(std::make_unique<MailAttachmentsTool>());
    addTool(std::make_unique<ReplyMailTool>());
    addTool(std::make_unique<ForwardMailTool>());
    addTool(std::make_unique<EditMailTool>());
    addTool(std::make_unique<CreateEventTool>());
    addTool(std::make_unique<CreateTodoTool>());
    addTool(std::make_unique<CreateJournalTool>());
    addTool(std::make_unique<ListCalendarsTool>());
    addTool(std::make_unique<ListIdentitiesTool>());
    addTool(std::make_unique<MarkMailTool>());
    addTool(std::make_unique<UpdateContactTool>());
    addTool(std::make_unique<UpdateIncidenceTool>());
    addTool(std::make_unique<DeleteContactTool>());
    addTool(std::make_unique<DeleteIncidenceTool>());
    addTool(std::make_unique<MoveMailTool>());
    addTool(std::make_unique<CopyMailTool>());
    addTool(std::make_unique<CreateContactGroupTool>());
    addTool(std::make_unique<CreateTransportTool>());
    addTool(std::make_unique<CreateIdentityTool>());
    addTool(std::make_unique<ModifyIdentityTool>());
    addTool(std::make_unique<DeleteIdentityTool>());
    addTool(std::make_unique<ListMailTransportTool>());
    addTool(std::make_unique<ListMailFoldersTool>());
    addTool(std::make_unique<AkonadiSyncResourceTool>());
    addTool(std::make_unique<AkonadiSyncCollectionTool>());
    addTool(std::make_unique<AkonadiCreateCollectionTool>());
    addTool(std::make_unique<AkonadiRenameCollectionTool>());
    addTool(std::make_unique<AkonadiMoveCollectionTool>());
    addTool(std::make_unique<AkonadiDeleteCollectionTool>());
    addTool(std::make_unique<AkonadiSetResourceOnlineTool>());
    addTool(std::make_unique<ListMailsTool>());
    addTool(std::make_unique<AkonadiListTagsTool>());
    addTool(std::make_unique<AkonadiCreateTagTool>());
    addTool(std::make_unique<AkonadiRenameTagTool>());
    addTool(std::make_unique<AkonadiDeleteTagTool>());
    addTool(std::make_unique<TagMailTool>());
    addTool(std::make_unique<UpdateContactGroupTool>());
    addTool(std::make_unique<DeleteContactGroupTool>());
}

AkonadiMcpProtocolManager::~AkonadiMcpProtocolManager() = default;

bool AkonadiMcpProtocolManager::start(const QString &url)
{
    if (url.isEmpty()) {
        const KConfigGroup group(KSharedConfig::openConfig(u"akonadimcpprotocolrc"_s), u"General"_s);
        if (!group.readEntry("Enabled", false)) {
            return false;
        }
        loadSettingsAndStart();
    } else {
        mUrlFromCommandLine = true;
        TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings settings;
        settings.setServerUrl(QUrl(url));
        setSettings(settings);
        McpProtocolServerProtocolManager::start();
    }
    return true;
}

void AkonadiMcpProtocolManager::loadSettingsAndStart()
{
    const KSharedConfigPtr config = KSharedConfig::openConfig(u"akonadimcpprotocolrc"_s);
    TextAutoGenerateTextMcpProtocolCore::McpProtocolServerUtils::loadSettings(config,
                                                                              this,
                                                                              [this](const TextAutoGenerateTextMcpProtocolCore::McpProtocolSettings &settings) {
                                                                                  setSettings(settings);
                                                                                  McpProtocolServerProtocolManager::start();
                                                                              });
}

void AkonadiMcpProtocolManager::reload()
{
    // --url given on command line: config file is not used
    if (mUrlFromCommandLine) {
        return;
    }
    const KSharedConfigPtr config = KSharedConfig::openConfig(u"akonadimcpprotocolrc"_s);
    config->reparseConfiguration();
    const KConfigGroup group(config, u"General"_s);
    stop();
    if (!group.readEntry("Enabled", false)) {
        QCoreApplication::quit();
        return;
    }
    loadSettingsAndStart();
}
#include "moc_akonadimcpprotocolmanager.cpp"
