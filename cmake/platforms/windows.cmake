target_link_libraries(qv2ray_baselib wininet wsock32 ws2_32 user32 Rasapi32 Iphlpapi Dbghelp)

install(TARGETS qv2ray RUNTIME DESTINATION .)

if(NOT QV2RAY_EMBED_TRANSLATIONS)
    install(FILES ${QV2RAY_QM_FILES} DESTINATION lang)
endif()

install(DIRECTORY ${CMAKE_BINARY_DIR}/winqt/ DESTINATION .)

set(APPS "\${CMAKE_INSTALL_PREFIX}/qv2ray.exe")

include(cmake/deployment.cmake)

if(QV2RAY_AUTO_DEPLOY)
    add_custom_command(TARGET qv2ray
        POST_BUILD
        COMMAND Qt6::windeployqt "$<TARGET_FILE:qv2ray>" --compiler-runtime --verbose 2 --dir ${CMAKE_BINARY_DIR}/winqt/)
endif()
