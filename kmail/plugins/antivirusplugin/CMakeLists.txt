# SPDX-FileCopyrightText: 2015-2026 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause
set(kmail_antivirusplugin_SRCS)
kcoreaddons_add_plugin(kmail_antivirusplugin SOURCES
    ${kmail_antivirusplugin_SRCS} INSTALL_NAMESPACE pim6/kmail/mainview
)

target_sources(
    kmail_antivirusplugin
    PRIVATE
        antivirusplugin.cpp
        antivirusplugininterface.cpp
        ../common/antispamwizard.cpp
        ../common/antispam.qrc
        antivirusplugin.h
        antivirusplugininterface.h
        ../common/antispamwizard.h
)

target_link_libraries(
    kmail_antivirusplugin
    KPim6::PimCommonAkonadi
    KPim6::MailCommon
    KF6::XmlGui
    KF6::I18n
    KF6::GuiAddons
)
if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        kmail_antivirusplugin
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()
