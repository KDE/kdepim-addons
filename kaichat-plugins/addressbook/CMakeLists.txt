# SPDX-FileCopyrightText: 2025-2026 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause

add_definitions(-DTRANSLATION_DOMAIN=\"kaichat_addressbook\")

kcoreaddons_add_plugin(kaichat_addressbookplugin INSTALL_NAMESPACE autogeneratetext/toolplugins)
if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        kaichat_addressbookplugin
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()

ecm_qt_declare_logging_category(kaichat_addressbookplugin HEADER kaichat_addressbookplugin_debug.h IDENTIFIER KAICHAT_ADDRESSBOOK_LOG
    CATEGORY_NAME org.kde.kaichat_addressbookplugin DESCRIPTION "kaichat (addressbook)" EXPORT KDEPIMADDONS
)

target_sources(
    kaichat_addressbookplugin
    PRIVATE
        kaichataddressbookplugin.cpp
        kaichataddressbookplugin.h
        kaichataddressbookplugindialog.cpp
        kaichataddressbookplugindialog.h
        kaichataddressbookpluginwidget.cpp
        kaichataddressbookpluginwidget.h
        kaichataddressbookpluginjob.h
        kaichataddressbookpluginjob.cpp
        kaichataddressbookpluginutils.cpp
        kaichataddressbookpluginutils.h
)
target_link_libraries(
    kaichat_addressbookplugin
    KF6::TextAutoGenerateText
    KPim6::AkonadiContactCore
)
