/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "calendareventstool.h"
#include "calendarcommon/calendartoolutils.h"
#include "calendareventstooljob.h"
#include "common/toolutils.h"
#include <KLocalizedString>
#include <QJsonValue>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

using namespace Qt::Literals::StringLiterals;
namespace
{
constexpr int defaultEventDays = 7;
constexpr int maximumEventDays = 366;
}
CalendarEventsTool::CalendarEventsTool() = default;
CalendarEventsTool::~CalendarEventsTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool CalendarEventsTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"calendar_events"_s,
        i18n("Calendar Events"),
        u"List the events of the Akonadi calendars in a period, including the occurrences of recurring events"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::ReadOnly,
        QMap<QString, QJsonObject>{
            {u"start"_s,
             TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::schemaProperty(
                 u"string"_s,
                 u"Start of the period, as ISO 8601 date (2026-10-14) or local date-time (2026-10-14T14:00). Default: today"_s)},
            {u"end"_s,
             TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::schemaProperty(
                 u"string"_s,
                 u"End of the period, as ISO 8601 date or local date-time. A date includes the whole day. Default: 7 days after start, maximum 366 days"_s)}});
    ToolUtils::addToolMeta(tool, ToolUtils::Calendar);
    return tool;
}

void CalendarEventsTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    QDateTime start = QDate::currentDate().startOfDay();
    if (const QJsonValue startValue = call->arguments().value(u"start"_s);
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(startValue)) {
        const std::optional<QDateTime> dateTime = CalendarToolUtils::parseDateTime(startValue.toString(), CalendarToolUtils::DateBound::Start);
        if (!dateTime) {
            call->finishWithText(i18n("Argument start must be an ISO 8601 date or date-time"), true);
            return;
        }
        start = *dateTime;
    }
    QDateTime end = start.addDays(defaultEventDays);
    if (const QJsonValue endValue = call->arguments().value(u"end"_s);
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(endValue)) {
        const std::optional<QDateTime> dateTime = CalendarToolUtils::parseDateTime(endValue.toString(), CalendarToolUtils::DateBound::End);
        if (!dateTime) {
            call->finishWithText(i18n("Argument end must be an ISO 8601 date or date-time"), true);
            return;
        }
        end = *dateTime;
    }
    if (end <= start) {
        call->finishWithText(i18n("Argument end must be after start"), true);
        return;
    }
    if (start.daysTo(end) > maximumEventDays) {
        call->finishWithText(i18np("Period must not exceed %1 day", "Period must not exceed %1 days", maximumEventDays), true);
        return;
    }

    auto job = new CalendarEventsToolJob(call);
    job->setMcpProtocolServerToolCall(call);
    job->setStart(start);
    job->setEnd(end);
    job->start();
}
