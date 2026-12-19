# SPDX-FileCopyrightText: 2015-2026 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause
kcoreaddons_add_plugin(messageviewer_longheaderstyleplugin INSTALL_NAMESPACE pim6/messageviewer/headerstyle)
if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        messageviewer_longheaderstyleplugin
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()
target_sources(
    messageviewer_longheaderstyleplugin
    PRIVATE
        longheaderstyleplugin.cpp
        longheaderstyleinterface.cpp
        longheaderstyleplugin.h
        longheaderstyleinterface.h
)

target_link_libraries(
    messageviewer_longheaderstyleplugin
    KPim6::MessageViewer
    KF6::XmlGui
    KF6::I18n
)
