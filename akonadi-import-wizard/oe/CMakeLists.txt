# SPDX-FileCopyrightText: 2019-2026 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause

set(oeimporter_SRCS oeimportdata.cpp)

kcoreaddons_add_plugin(oeimporterplugin SOURCES
    ${oeimporter_SRCS} INSTALL_NAMESPACE pim6/importwizard
)

target_link_libraries(
    oeimporterplugin
    KPim6::ImportWizard
    KF6::I18n
    KPim6::MailCommon
    KPim6::MailImporterAkonadi
)
