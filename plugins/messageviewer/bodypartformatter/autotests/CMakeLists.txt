# SPDX-FileCopyrightText: 2015-2026 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause
set(EXECUTABLE_OUTPUT_PATH ${CMAKE_CURRENT_BINARY_DIR})
add_definitions(-DMAIL_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
add_definitions(-DDIFF_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/diffdata")

set(GNUPGHOME ${CMAKE_CURRENT_BINARY_DIR}/gnupg_home)
include(${LIBKLEO_TEST_MODULE_PATH}/KleoAddGpgCryptoTest.cmake)
add_subdirectory(gnupg_home)

macro(add_kdepimaddons_crypto_unittest _source)
    set(_test ${_source})
    get_filename_component(_name ${_source} NAME_WE)
    add_executable(${_name} ${_source})
    target_link_libraries(
        ${_name}
        KPim6::MessageViewer
        Qt::Test
    )
    add_gpg_crypto_test(${_name} messageviewerplugins-${_name})
    ecm_mark_as_test(${_name})
endmacro()
add_kdepimaddons_crypto_unittest(rendertest.cpp)

add_executable(
    pgpkeymementotest
    pgpkeymementotest.cpp
    ../gnupgwks/pgpkeymemento.cpp
)
target_link_libraries(
    pgpkeymementotest
    KPim6::MessageViewer
    Gpgmepp
    KF6::I18n
    Qt::Test
)
add_gpg_crypto_test(pgpkeymementotest messageviewerplugins-pgpkeymementotest)
ecm_mark_as_test(pgpkeymementotest)

if(KDEPIM_RUN_AKONADI_TEST)
    add_akonadi_isolated_test(SOURCE rendertest-akonadi.cpp BACKENDS SQLITE LINK_LIBRARIES KPim6::MessageViewer)
    target_compile_definitions(rendertest-akonadi PRIVATE -DDATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data-akonadi")
endif()

macro(add_messageviewer_bodyformatter_class_unittest _source _additional)
    set(_test
        ${_source}
        ${_additional}
    )
    get_filename_component(_name ${_source} NAME_WE)

    ecm_add_test(${_test}
                 TEST_NAME ${_name}
                 NAME_PREFIX "messageviewerplugins-"
		 LINK_LIBRARIES KPim6::MessageViewer Qt::Test KPim6::PimTextEdit KF6::I18n KF6::Completion KPim6::PimCommonAkonadi
    )
endmacro()
add_messageviewer_bodyformatter_class_unittest(reactiontoinvitationdialogtest.cpp "../calendar/reactiontoinvitationdialog.cpp")
add_messageviewer_bodyformatter_class_unittest(delegateselectortest.cpp "../calendar/delegateselector.cpp")

macro(add_diff_bodyformatter_class_unittest _source _additional)
    set(_test
        ${_source}
        ${_additional}
    )
    get_filename_component(_name ${_source} NAME_WE)

    ecm_add_test(${_test}
                 TEST_NAME ${_name}
                 NAME_PREFIX "messageviewerplugins-"
                 LINK_LIBRARIES KPim6::MessageViewer Qt::Test KPim6::PimTextEdit KF6::I18n KF6::SyntaxHighlighting
    )
endmacro()

add_diff_bodyformatter_class_unittest(diffhighlightertest.cpp "../highlighter/highlighter.cpp")

ecm_add_test(itipformattertest.cpp ../calendar/templates.qrc ../calendar/itipformatter.cpp TEST_NAME itipformattertest
    LINK_LIBRARIES
        Qt6::Test
        KPim6::MessageViewer
        KPim6::GrantleeTheme
        KF6::TextTemplate
        KF6::CalendarCore
	KF6::TextUtils
        KF6::Codecs
)
target_compile_definitions(itipformattertest PRIVATE TRANSLATION_DOMAIN="messageviewer_text_calendar_plugin")
