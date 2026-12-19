# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause

add_definitions(-DTRANSLATION_DOMAIN=\"cryptopageplugin\")

########### next target ###############
add_library(cryptopageplugin MODULE)
if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        cryptopageplugin
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()
target_sources(
    cryptopageplugin
    PRIVATE
        cryptopageplugin.cpp
        cryptopageplugin.h
)

target_link_libraries(
    cryptopageplugin
    KF6::Contacts
    KPim6::AkonadiContactWidgets
    KPim6::Libkleo
    KF6::IconThemes
    KF6::I18n
    Gpgmepp
)

install(TARGETS cryptopageplugin DESTINATION ${KDE_INSTALL_PLUGINDIR}/pim6/contacteditor/editorpageplugins/)
