# SPDX-FileCopyrightText: 2015-2026 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause
add_library(
    kitinerary_ktexttemplate_extension
    MODULE
    ktexttemplateextension.cpp
    ktexttemplateextension.h
)
if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        kitinerary_ktexttemplate_extension
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()
target_link_libraries(
    kitinerary_ktexttemplate_extension
    KPim6::Itinerary
    KF6::Contacts
    KF6::TextTemplate
)
install(
    TARGETS
        kitinerary_ktexttemplate_extension
    DESTINATION ${KDE_INSTALL_PLUGINDIR}/pim6/messageviewer/kf6/ktexttemplate
)
