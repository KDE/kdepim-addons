# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause

kcoreaddons_add_plugin(mailappimporterplugin INSTALL_NAMESPACE pim6/importwizard)
target_sources(mailappimporterplugin PRIVATE mailappimportdata.cpp)

target_link_libraries(
    mailappimporterplugin
    KPim6::ImportWizard
    KF6::I18n
)
