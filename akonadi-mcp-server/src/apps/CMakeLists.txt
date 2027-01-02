# SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause

add_executable(akonadimcpprotocol)
ecm_mark_nongui_executable(akonadimcpprotocol)
if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        akonadimcpprotocol
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()

target_sources(
    akonadimcpprotocol
    PRIVATE
        main.cpp
        akonadimcpcommandlineparser.h
        akonadimcpcommandlineparser.cpp
        akonadimcpprotocolmanager.h
        akonadimcpprotocolmanager.cpp
)
target_link_libraries(
    akonadimcpprotocol
    akonadimcptools
    KF6::TextAutoGenerateTextMcpProtocolCore
    KF6::I18n
    KF6::CoreAddons
    Qt::DBus
    KF6::DBusAddons
    KF6::Crash
)

install(
    TARGETS
        akonadimcpprotocol
        ${KDE_INSTALL_TARGETS_DEFAULT_ARGS}
)
