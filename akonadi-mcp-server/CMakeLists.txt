# SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause
add_definitions(-DTRANSLATION_DOMAIN=\"akonadimcpprotocol\")

# KTextAddons >= 2.3.46 provides confirmation tool and its notification event
if(KF6TextAutoGenerateTextMcpProtocolCore_VERSION VERSION_GREATER_EQUAL "2.3.46")
    set(AKONADI_MCP_HAVE_CONFIRMATION_TOOL TRUE)
    set(AKONADI_MCP_INSTALL_NOTIFYRC FALSE)
else()
    set(AKONADI_MCP_HAVE_CONFIRMATION_TOOL FALSE)
    set(AKONADI_MCP_INSTALL_NOTIFYRC TRUE)
endif()

add_subdirectory(src)
add_subdirectory(kcm)
add_subdirectory(data)
