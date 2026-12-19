set(pimcommon_tinyplugin_SRCS
    tinyurlengineplugin.cpp
    tinyurlengineinterface.cpp
    tinyurlengineplugin.h
    tinyurlengineinterface.h
)

kcoreaddons_add_plugin(pimcommon_tinyurlengineplugin SOURCES
    ${pimcommon_tinyplugin_SRCS} INSTALL_NAMESPACE pim6/pimcommon/shorturlengine
)
if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        pimcommon_tinyurlengineplugin
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()

target_link_libraries(
    pimcommon_tinyurlengineplugin
    KF6::I18n
    Qt::Network
    KF6::CoreAddons
    shorturlpluginprivate
    Qt::Gui
)
