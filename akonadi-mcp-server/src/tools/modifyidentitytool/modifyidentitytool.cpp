/*
   SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

   SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "modifyidentitytool.h"
#include "common/toolutils.h"
#include <KEmailAddress>
#include <KIdentityManagementCore/Identity>
#include <KIdentityManagementCore/IdentityManager>
#include <KIdentityManagementCore/Signature>
#include <KLocalizedString>
#include <MailTransport/TransportManager>
#include <QJsonValue>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolArguments>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

using namespace Qt::Literals::StringLiterals;

ModifyIdentityTool::ModifyIdentityTool() = default;
ModifyIdentityTool::~ModifyIdentityTool() = default;

TextAutoGenerateTextMcpProtocolCore::McpProtocolTool ModifyIdentityTool::definition() const
{
    TextAutoGenerateTextMcpProtocolCore::McpProtocolTool tool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::createTool(
        u"mail_modify_identity"_s,
        i18n("Modify Identity"),
        u"Modify an existing mail identity. Only the provided fields are modified"_s,
        TextAutoGenerateTextMcpProtocolCore::McpProtocolServerTool::ToolKind::Destructive,
        QMap<QString, QJsonObject>{
            {u"identity_id"_s, McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier (uoid) of the identity (see mail_list_identities)"_s)},
            {u"email"_s, McpProtocolServerTool::schemaProperty(u"string"_s, u"Primary email address of the identity"_s)},
            {u"full_name"_s, McpProtocolServerTool::schemaProperty(u"string"_s, u"Full name of the sender, an empty string clears it"_s)},
            {u"identity_name"_s, McpProtocolServerTool::schemaProperty(u"string"_s, u"New name of the identity, must be unique"_s)},
            {u"organization"_s, McpProtocolServerTool::schemaProperty(u"string"_s, u"Organization, an empty string clears it"_s)},
            {u"email_aliases"_s,
             McpProtocolServerTool::schemaArrayProperty(McpProtocolServerTool::schemaProperty(u"string"_s, {}),
                                                        u"Email aliases. Replaces the existing ones, an empty array removes them all. Cannot be combined with "
                                                        u"add_email_aliases or remove_email_aliases"_s)},
            {u"add_email_aliases"_s,
             McpProtocolServerTool::schemaArrayProperty(McpProtocolServerTool::schemaProperty(u"string"_s, {}), u"Email aliases added to the existing ones"_s)},
            {u"remove_email_aliases"_s,
             McpProtocolServerTool::schemaArrayProperty(McpProtocolServerTool::schemaProperty(u"string"_s, {}),
                                                        u"Email aliases removed from the existing ones"_s)},
            {u"reply_to"_s, McpProtocolServerTool::schemaProperty(u"string"_s, u"Reply-To address, an empty string clears it"_s)},
            {u"cc"_s, McpProtocolServerTool::schemaProperty(u"string"_s, u"Address always added as Cc, an empty string clears it"_s)},
            {u"bcc"_s, McpProtocolServerTool::schemaProperty(u"string"_s, u"Address always added as Bcc, an empty string clears it"_s)},
            {u"signature"_s, McpProtocolServerTool::schemaProperty(u"string"_s, u"Plain text signature, an empty string disables it"_s)},
            {u"transport_id"_s,
             McpProtocolServerTool::schemaProperty(u"integer"_s, u"Identifier of the mail transport used to send mails (see mail_list_transports)"_s)},
            {u"set_as_default"_s, McpProtocolServerTool::schemaProperty(u"boolean"_s, u"Make this identity the default one"_s)}},
        {u"identity_id"_s});
    TextAutoGenerateTextMcpProtocolCore::McpProtocolToolAnnotations annotation = tool.annotations().value();
    annotation.setIdempotentHint(true);
    tool.setAnnotations(annotation);
    ToolUtils::addToolMeta(tool, ToolUtils::Mail);
    return tool;
}

namespace
{
// Returns false and finishes the call on error. Returns true with provided == false when the argument is absent.
bool readEmailList(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call,
                   const QJsonValue &value,
                   const QString &argumentName,
                   QStringList &list,
                   bool &provided)
{
    provided = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(value);
    if (!TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::readStringList(value, list)) {
        call->finishWithText(i18n("Argument %1 must be an array of strings", argumentName), true);
        return false;
    }
    for (QString &email : list) {
        email = email.trimmed();
        if (!KEmailAddress::isValidSimpleAddress(email)) {
            call->finishWithText(i18n("Invalid email alias “%1”", email), true);
            return false;
        }
    }
    return true;
}
}

void ModifyIdentityTool::doCall(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolCall *call)
{
    const auto arguments = call->arguments();
    const std::optional<qint64> uoidArgument = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(arguments.value(u"identity_id"_s));
    if (!uoidArgument || *uoidArgument < 0) {
        call->finishWithText(i18n("Argument identity_id must be a non-negative integer"), true);
        return;
    }
    const uint uoid = static_cast<uint>(*uoidArgument);
    auto manager = KIdentityManagementCore::IdentityManager::self();
    // Check before modifyIdentityForUoid(), which creates a new identity when the uoid is unknown
    if (manager->identityForUoid(uoid).isNull()) {
        call->finishWithText(i18n("No identity found with id %1", QString::number(uoid)), true);
        return;
    }

    std::optional<QString> email;
    std::optional<QString> identityName;
    std::optional<QString> fullName;
    std::optional<QString> organization;
    std::optional<QString> replyTo;
    std::optional<QString> cc;
    std::optional<QString> bcc;
    std::optional<QString> signatureText;
    const std::initializer_list<std::pair<QString, std::optional<QString> *>> stringArguments{{u"email"_s, &email},
                                                                                              {u"identity_name"_s, &identityName},
                                                                                              {u"full_name"_s, &fullName},
                                                                                              {u"organization"_s, &organization},
                                                                                              {u"reply_to"_s, &replyTo},
                                                                                              {u"cc"_s, &cc},
                                                                                              {u"bcc"_s, &bcc},
                                                                                              {u"signature"_s, &signatureText}};
    for (const auto &[key, result] : stringArguments) {
        if (!TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::readOptionalString(arguments, key, *result)) {
            call->finishWithText(i18n("Argument %1 must be a string", key), true);
            return;
        }
    }
    if (email && !KEmailAddress::isValidSimpleAddress(*email)) {
        call->finishWithText(i18n("Invalid email address “%1”", *email), true);
        return;
    }
    if (identityName) {
        if (identityName->isEmpty()) {
            call->finishWithText(i18n("Argument identity_name must be a non-empty string"), true);
            return;
        }
        if (*identityName != manager->identityForUoid(uoid).identityName() && !manager->isUnique(*identityName)) {
            call->finishWithText(i18n("An identity named “%1” already exists", *identityName), true);
            return;
        }
    }

    QStringList aliases;
    QStringList addedAliases;
    QStringList removedAliases;
    bool aliasesProvided = false;
    bool addedAliasesProvided = false;
    bool removedAliasesProvided = false;
    if (!readEmailList(call, arguments.value(u"email_aliases"_s), u"email_aliases"_s, aliases, aliasesProvided)
        || !readEmailList(call, arguments.value(u"add_email_aliases"_s), u"add_email_aliases"_s, addedAliases, addedAliasesProvided)
        || !readEmailList(call, arguments.value(u"remove_email_aliases"_s), u"remove_email_aliases"_s, removedAliases, removedAliasesProvided)) {
        return;
    }
    if (aliasesProvided && (addedAliasesProvided || removedAliasesProvided)) {
        call->finishWithText(i18n("Argument email_aliases cannot be combined with add_email_aliases or remove_email_aliases"), true);
        return;
    }

    QString transportId;
    const QJsonValue transportValue = arguments.value(u"transport_id"_s);
    if (const std::optional<qint64> transportInteger = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::integer(transportValue)) {
        if (!MailTransport::TransportManager::self()->transportById(static_cast<int>(*transportInteger), false)) {
            call->finishWithText(i18n("No mail transport found with id %1", QString::number(*transportInteger)), true);
            return;
        }
        transportId = QString::number(*transportInteger);
    } else if (TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(transportValue)) {
        call->finishWithText(i18n("Argument transport_id must be an integer"), true);
        return;
    }

    bool setAsDefault = false;
    const QJsonValue defaultValue = arguments.value(u"set_as_default"_s);
    if (const std::optional<bool> defaultBool = TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::boolean(defaultValue)) {
        setAsDefault = *defaultBool;
    } else if (TextAutoGenerateTextMcpProtocolCore::McpProtocolServerToolArguments::isProvided(defaultValue)) {
        call->finishWithText(i18n("Argument set_as_default must be a boolean"), true);
        return;
    }

    KIdentityManagementCore::Identity &identity = manager->modifyIdentityForUoid(uoid);
    if (identityName) {
        identity.setIdentityName(*identityName);
    }
    if (email) {
        identity.setPrimaryEmailAddress(*email);
    }
    if (aliasesProvided) {
        aliases.removeDuplicates();
        identity.setEmailAliases(aliases);
    } else if (addedAliasesProvided || removedAliasesProvided) {
        QStringList newAliases = identity.emailAliases();
        newAliases.append(addedAliases);
        newAliases.removeDuplicates();
        for (const QString &alias : std::as_const(removedAliases)) {
            newAliases.removeAll(alias);
        }
        identity.setEmailAliases(newAliases);
    }
    if (fullName) {
        identity.setFullName(*fullName);
    }
    if (organization) {
        identity.setOrganization(*organization);
    }
    if (replyTo) {
        identity.setReplyToAddr(*replyTo);
    }
    if (cc) {
        identity.setCc(*cc);
    }
    if (bcc) {
        identity.setBcc(*bcc);
    }
    if (signatureText) {
        if (signatureText->isEmpty()) {
            identity.signature().setEnabledSignature(false);
        } else {
            KIdentityManagementCore::Signature signature(*signatureText);
            signature.setEnabledSignature(true);
            identity.setSignature(signature);
        }
    }
    if (!transportId.isEmpty()) {
        identity.setTransport(transportId);
    }
    const QString finalName = identity.identityName();
    if (setAsDefault) {
        manager->setAsDefault(uoid);
    }
    manager->commit();

    call->finishWithText(i18n("Identity “%1” modified (uoid %2)", finalName, QString::number(uoid)));
}
