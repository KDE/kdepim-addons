/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include <QCoreApplication>

#include "akonadimcpcommandlineparser.h"
#include "akonadimcpprotocol_debug.h"
#include "akonadimcpprotocolmanager.h"
#include "config-kdepim-addons.h"
#include <KAboutData>
#include <KCrash>
#include <KDBusService>
#include <KLocalizedString>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <cstdio>

#if HAVE_MCP_COMMAND_LINE_PARSER
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerCommandLineParser>
#elif HAVE_MCP_TOOL_LIST
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerUtils>
#endif

using namespace Qt::Literals::StringLiterals;

int main(int argc, char **argv)
{
    const QCoreApplication app(argc, argv);
    // KJob holds a QEventLoopLocker: don't quit when last Akonadi job finishes
    QCoreApplication::setQuitLockEnabled(false);

    KAboutData aboutData(u"akonadimcpprotocol"_s,
                         i18n("Akonadi MCP Server"),
                         u"1.0"_s,
                         i18n("Akonadi MCP Server"),
                         KAboutLicense::GPL_V2,
                         i18n("Copyright © 2026-2027 Laurent Montel"));
    aboutData.addAuthor(i18nc("@info:credit", "Laurent Montel"), i18n("Maintainer"), u"montel@kde.org"_s);
    aboutData.setOrganizationDomain("kde.org"_ba);

    KAboutData::setApplicationData(aboutData);
    KCrash::initialize();

    QCommandLineParser parser;
#if HAVE_MCP_COMMAND_LINE_PARSER
    using TextAutoGenerateTextMcpProtocolCore::McpProtocolServerCommandLineParser;
    McpProtocolServerCommandLineParser::Options options = McpProtocolServerCommandLineParser::Option::Url | McpProtocolServerCommandLineParser::Option::Replace;
#if HAVE_MCP_NO_STATELESS
    options |= McpProtocolServerCommandLineParser::Option::NoStateless;
#endif
    const McpProtocolServerCommandLineParser commandLineParser(&parser, options);
#else
    const AkonadiMcpCommandLineParser commandLineParser(&parser);
#endif
    aboutData.setupCommandLine(&parser);
    parser.process(app);
    aboutData.processCommandLine(&parser);
#if HAVE_MCP_COMMAND_LINE_PARSER
    if (commandLineParser.toolsOptionRequested()) {
        const AkonadiMcpProtocolManager manager;
        commandLineParser.printRequestedTools(manager.tools());
        return 0;
    }
    const bool replace = commandLineParser.replace();
    const QString url = commandLineParser.url();
#else
    if (parser.isSet(AkonadiMcpCommandLineParser::optionParserFromEnum(AkonadiMcpCommandLineParser::OptionParser::ListTools))) {
        const AkonadiMcpProtocolManager manager;
#if HAVE_MCP_TOOL_LIST
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerUtils::printTools(manager.tools());
#else
        AkonadiMcpCommandLineParser::printTools(manager.tools());
#endif
        return 0;
    }
#if HAVE_MCP_TOOL_LIST_WITH_ARGUMENTS
    if (parser.isSet(AkonadiMcpCommandLineParser::optionParserFromEnum(AkonadiMcpCommandLineParser::OptionParser::ListToolsWithArguments))) {
        const AkonadiMcpProtocolManager manager;
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerUtils::printToolsWithArguments(manager.tools());
        return 0;
    }
#endif
#if HAVE_MCP_TOOL_INFO
    if (const QString toolInfoOption = AkonadiMcpCommandLineParser::optionParserFromEnum(AkonadiMcpCommandLineParser::OptionParser::ToolInfo);
        parser.isSet(toolInfoOption)) {
        const AkonadiMcpProtocolManager manager;
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerUtils::printToolWithArguments(manager.tools(), parser.value(toolInfoOption));
        return 0;
    }
#endif
    const bool replace = parser.isSet(AkonadiMcpCommandLineParser::optionParserFromEnum(AkonadiMcpCommandLineParser::OptionParser::Replace));
    const QString url = parser.value(AkonadiMcpCommandLineParser::optionParserFromEnum(AkonadiMcpCommandLineParser::OptionParser::Url));
#endif

    if (!replace && QDBusConnection::sessionBus().interface()->isServiceRegistered(u"org.kde.akonadimcpprotocol"_s)) {
        fprintf(stderr, "%s\n", qPrintable(i18n("Akonadi MCP Server is already running.")));
        return 1;
    }

    const KDBusService service(KDBusService::Unique | (replace ? KDBusService::Replace : KDBusService::StartupOptions{}));
    QObject::connect(&service, &KDBusService::activateRequested, &app, [](const QStringList &arguments, const QString &workingDirectory) {
        qCInfo(AKONADI_MCP_PROTOCOL_LOG) << "Another instance tried to start, arguments:" << arguments << "working directory:" << workingDirectory;
    });

    AkonadiMcpProtocolManager manager;
#if HAVE_MCP_NO_STATELESS
    manager.setStatelessProtocolEnabled(!commandLineParser.noStateless());
#endif
    if (!manager.start(url)) {
        return 0;
    }
    QDBusConnection::sessionBus().registerObject(u"/"_s, &manager, QDBusConnection::ExportScriptableSlots);

    return app.exec();
}
