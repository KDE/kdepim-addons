# SPDX-FileCopyrightText: 2015-2026 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause
add_definitions(-DTRANSLATION_DOMAIN=\"messageviewer_text_vcard_plugin\")
add_library(messageviewer_bodypartformatter_text_vcard MODULE)
if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        messageviewer_bodypartformatter_text_vcard
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()

target_sources(
    messageviewer_bodypartformatter_text_vcard
    PRIVATE
        text_vcard.cpp
        vcardmemento.cpp
        updatecontactjob.cpp
        vcardmemento.h
        updatecontactjob.h
)
ecm_qt_declare_logging_category(messageviewer_bodypartformatter_text_vcard HEADER vcard_debug.h IDENTIFIER VCARD_LOG CATEGORY_NAME org.kde.pim.vcard
    DESCRIPTION "kdepim-addons (vcard)"
    OLD_CATEGORY_NAMES log_vcard
    EXPORT KDEPIMADDONS
)

target_link_libraries(
    messageviewer_bodypartformatter_text_vcard
    KF6::Contacts
    KPim6::MessageViewer
    KF6::IconThemes
    KF6::I18n
    KPim6::AkonadiContactWidgets
    KF6::KIOCore
)
install(
    TARGETS
        messageviewer_bodypartformatter_text_vcard
    DESTINATION ${KDE_INSTALL_PLUGINDIR}/pim6/messageviewer/bodypartformatter
)
