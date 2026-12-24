# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause

kcoreaddons_add_plugin(mailappimporterplugin INSTALL_NAMESPACE pim6/importwizard)
if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        mailappimporterplugin
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()
target_sources(mailappimporterplugin PRIVATE mailappimportdata.cpp)

target_link_libraries(
    mailappimporterplugin
    KPim6::ImportWizard
    KF6::I18n
    KPim6::MailCommon
    KPim6::MailImporterAkonadi
)
