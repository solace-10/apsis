project(game)
set(CMAKE_CXX_STANDARD 20)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_LIST_DIR}/cmake)

file(GLOB_RECURSE SOURCE_FILES CONFIGURE_DEPENDS src/*.cpp src/*.hpp)
source_group(TREE ${CMAKE_CURRENT_LIST_DIR}/src FILES ${SOURCE_FILES})

# Everything except the entry point goes into a library, so that the test suite can reach it
# without a second, hand-maintained list of which sources are testable. main.cpp is the only
# thing the executable adds - see game/tests/CMakeLists.txt.
list(REMOVE_ITEM SOURCE_FILES "${CMAKE_CURRENT_LIST_DIR}/src/main.cpp")

find_package(pandora REQUIRED)

add_library(game_lib STATIC ${SOURCE_FILES})

# PUBLIC rather than PRIVATE throughout: anything linking game_lib - the game itself, the tests -
# needs the same include paths and the same engine behind it.
target_include_directories(
    game_lib PUBLIC
    src/
    ${PANDORA_INCLUDE_DIRS}
)

target_link_directories(game_lib PUBLIC ${PANDORA_LIBRARY_DIRS})
target_link_libraries(game_lib PUBLIC pandora)

if(TARGET_PLATFORM_NATIVE)
    # libcurl, for the native Database (sector/private/native/database_native.cpp). Web builds use
    # emscripten_fetch instead. It lives here rather than in pandora because the game is its only
    # consumer, and like Catch2 in game/tests it is fetched into the build directory.
    #
    # A static, HTTP(S)-only build, on the platform's TLS: Schannel on Windows, so that nothing
    # beyond the Windows SDK is needed, and the system OpenSSL on Linux. zlib lets
    # CURLOPT_ACCEPT_ENCODING decode a gzip response; Linux uses the system zlib, Windows picks one
    # up only if find_package(ZLIB) finds it and otherwise just doesn't ask for compression.
    #
    # Normal variables rather than cache entries, so that none of this leaks out of this directory
    # (curl requires CMake 3.18, so its option() calls honour them - CMP0077). Its AUTO/ON/OFF
    # dependency switches (CURL_ZLIB, CURL_BROTLI...) are set(CACHE) calls instead, which under the
    # OLD CMP0126 discard the normal variable on a first configure, so that policy is set NEW too.
    include(FetchContent)
    set(CMAKE_POLICY_DEFAULT_CMP0126 NEW)
    set(BUILD_SHARED_LIBS OFF)
    set(BUILD_STATIC_LIBS ON)
    set(BUILD_CURL_EXE OFF)
    set(BUILD_TESTING OFF)
    set(BUILD_EXAMPLES OFF)
    set(BUILD_LIBCURL_DOCS OFF)
    set(BUILD_MISC_DOCS OFF)
    set(ENABLE_CURL_MANUAL OFF)
    set(CURL_DISABLE_INSTALL ON)
    set(CURL_ENABLE_EXPORT_TARGET OFF)
    set(PICKY_COMPILER OFF)
    foreach(_protocol DICT FILE FTP GOPHER IMAP IPFS LDAP LDAPS MQTT POP3 RTSP SMTP TELNET TFTP WEBSOCKETS)
        set(CURL_DISABLE_${_protocol} ON)
    endforeach()
    set(USE_NGHTTP2 OFF)
    set(USE_LIBIDN2 OFF)
    set(CURL_USE_LIBPSL OFF)
    set(CURL_USE_LIBSSH2 OFF)
    set(CURL_BROTLI OFF)
    set(CURL_ZSTD OFF)
    if(TARGET_PLATFORM_WINDOWS)
        set(CURL_USE_SCHANNEL ON)
        set(CURL_ZLIB AUTO)
    else()
        set(CURL_USE_OPENSSL ON)
        set(CURL_ZLIB ON)
    endif()
    FetchContent_Declare(
        curl
        URL https://curl.se/download/curl-8.24.0.tar.gz
        URL_HASH SHA256=879678355aba249bff88332d297dae28c606dbd435720faa52d166c2abf15ef4
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        EXCLUDE_FROM_ALL
    )
    FetchContent_MakeAvailable(curl)
    target_link_libraries(game_lib PUBLIC CURL::libcurl)
endif()

add_executable(game src/main.cpp)

# WHOLE_ARCHIVE restores exactly what the executable had before game_lib existed: every object,
# whether or not anything references a symbol in it.
#
# This is not an optimisation detail, it is a correctness one. A static library only yields the
# objects needed to resolve undefined symbols, so a translation unit whose entire purpose is a
# static initialiser gets dropped - and it fails silently, because nothing was ever named.
# REGISTER_COMPONENT registrars and EMSCRIPTEN_BINDINGS blocks are both static initialisers.
#
# The tests link game_lib normally, so they stay lean and pull in only what they touch.
target_link_libraries(game PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,game_lib>")

if(TARGET_PLATFORM_NATIVE)
    add_custom_command(TARGET game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:game> ${CMAKE_CURRENT_LIST_DIR}/bin
    )

    # The web UI: CEF and its helper next to the game, and the webapp's static build in bin/ui. The
    # webapp isn't built here (that needs Node): run `npm run build` in webapp/ first, or the game
    # runs without its UI.
    if(PANDORA_WEB_UI)
        pandora_deploy_web_ui(game "${CMAKE_CURRENT_LIST_DIR}/bin")
        # Runs on every build, as it can't see when the webapp was rebuilt. It's a few MB.
        add_custom_target(copy_web_ui
            COMMAND ${CMAKE_COMMAND} -DSOURCE=${CMAKE_SOURCE_DIR}/webapp/build -DDESTINATION=${CMAKE_CURRENT_LIST_DIR}/bin/ui -P ${CMAKE_CURRENT_LIST_DIR}/cmake/CopyWebUI.cmake
        )
        add_dependencies(game copy_web_ui)
    endif()
elseif(TARGET_PLATFORM_WEB)
    target_link_options(game PRIVATE
        "--shell-file=${CMAKE_CURRENT_SOURCE_DIR}/src/emscripten/shell.html"
    )

    # Generate asset manifest using forge tool
if(CMAKE_HOST_WIN32)
    set(FORGE_EXECUTABLE "${CMAKE_SOURCE_DIR}/pandora/tools/forge/bin/forge-windows-amd64.exe")
elseif(CMAKE_HOST_APPLE)
    set(FORGE_EXECUTABLE "${CMAKE_SOURCE_DIR}/pandora/tools/forge/bin/forge-darwin-arm64")
else()
    set(FORGE_EXECUTABLE "${CMAKE_SOURCE_DIR}/pandora/tools/forge/bin/forge-linux-amd64")
endif()
    set(MANIFEST_OUTPUT "${CMAKE_CURRENT_LIST_DIR}/bin/manifest.json")

    add_custom_command(
        OUTPUT "${MANIFEST_OUTPUT}"
        COMMAND "${FORGE_EXECUTABLE}" manifest
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        COMMENT "Generating asset manifest..."
        DEPENDS "${FORGE_EXECUTABLE}"
    )

    add_custom_target(generate_manifest DEPENDS "${MANIFEST_OUTPUT}")
    add_dependencies(game generate_manifest)

    # Assets have to be compiled before they can be hashed into the manifest.
    add_dependencies(generate_manifest forge_compile_assets)

    set_target_properties(game PROPERTIES
        SUFFIX ".html"
        LINK_DEPENDS "${MANIFEST_OUTPUT}"
    )
    add_custom_command(TARGET game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE_DIR:game>/$<TARGET_FILE_BASE_NAME:game>.js ${CMAKE_CURRENT_LIST_DIR}/../webapp/static
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE_DIR:game>/$<TARGET_FILE_BASE_NAME:game>.wasm ${CMAKE_CURRENT_LIST_DIR}/../webapp/static
    )
endif()
