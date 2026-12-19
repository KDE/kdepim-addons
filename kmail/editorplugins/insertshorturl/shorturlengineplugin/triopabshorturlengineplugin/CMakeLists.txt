set(pimcommon_triopabshorturlengineplugin_SRCS
    triopabshorturlengineplugin.cpp
    triopabshorturlengineinterface.cpp
    triopabshorturlengineplugin.h
    triopabshorturlengineinterface.h
)

kcoreaddons_add_plugin(pimcommon_triopabshorturlengineplugin SOURCES
    ${pimcommon_triopabshorturlengineplugin_SRCS} INSTALL_NAMESPACE pim6/pimcommon/shorturlengine
)
if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        pimcommon_triopabshorturlengineplugin
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()

target_link_libraries(
    pimcommon_triopabshorturlengineplugin
    Qt::Network
    KF6::CoreAddons
    shorturlpluginprivate
    Qt::Gui
)
