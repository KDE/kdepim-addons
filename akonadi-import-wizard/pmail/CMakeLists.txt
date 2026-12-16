# SPDX-FileCopyrightText: 2019-2026 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause
set(pmailimporter_SRCS
    pmailimportdata.cpp
    pmailsettings.cpp
)

kcoreaddons_add_plugin(pmailimporterplugin SOURCES
    ${pmailimporter_SRCS} INSTALL_NAMESPACE pim6/importwizard
)

target_link_libraries(
    pmailimporterplugin
    KPim6::ImportWizard
    KF6::I18n
    KPim6::IdentityManagementCore
    KPim6::MailCommon
    KPim6::MailImporterAkonadi
)
