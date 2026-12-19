# SPDX-FileCopyrightText: 2019-2026 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause

set(oeimporter_SRCS oeimportdata.cpp)

kcoreaddons_add_plugin(oeimporterplugin SOURCES
    ${oeimporter_SRCS} INSTALL_NAMESPACE pim6/importwizard
)
if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        oeimporterplugin
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()

target_link_libraries(
    oeimporterplugin
    KPim6::ImportWizard
    KF6::I18n
    KPim6::MailCommon
    KPim6::MailImporterAkonadi
)
