add_executable (LoopyMSE
    "config.h"
    "options.h"
    "options.cpp"
    "imgwriter.h"
    "imgwriter.cpp"
    "main.cpp"
)

target_link_libraries (LoopyMSE PRIVATE
    core
    ${SDL2_TARGET}
    SDL2_image
    Boost::program_options
)

# shm_open is in librt on older glibc
if (UNIX AND NOT APPLE)
    target_link_libraries (LoopyMSE PRIVATE rt)
endif ()

target_compile_definitions (LoopyMSE PRIVATE
    PROJECT_NAME="${PROJECT_NAME}"
    PROJECT_ORG="${PROJECT_ORG}"
    PROJECT_DESCRIPTION="${PROJECT_DESCRIPTION}"
    PROJECT_VERSION="${PROJECT_VERSION}"
    BUILD_VERSION="${PROJECT_VERSION_BUILD}"
)

if (WIN32)
    target_sources (LoopyMSE PRIVATE "windows.rc")
    # fully static; winpthread is pulled in whole because std::thread needs its weak symbols
    target_link_options (LoopyMSE PRIVATE -mwindows -static -static-libgcc -static-libstdc++ -Wl,--whole-archive -lwinpthread -Wl,--no-whole-archive)
elseif (APPLE)
    set (CMAKE_OSX_DEPLOYMENT_TARGET "15.0" CACHE STRING "" FORCE)
    set (CMAKE_MACOSX_RPATH ON)
    set (ICON_NAME "macos.icns")
    set (ICON_PATH ${CMAKE_CURRENT_SOURCE_DIR}/${ICON_NAME})
    set_source_files_properties (${ICON_PATH} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties (LoopyMSE PROPERTIES 
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_ICONFILE ${ICON_NAME}
        MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/Info.plist
    )
endif ()


# INSTALLATION

install (TARGETS LoopyMSE
    RUNTIME_DEPENDENCY_SET LoopyMSEDeps
    RUNTIME DESTINATION ${DIST_DIR}
    BUNDLE DESTINATION ${DIST_DIR}
)

if (WIN32)
    install (DIRECTORY ${ASSETS_DIR}/ DESTINATION ${DIST_DIR})
elseif (APPLE)
    install (DIRECTORY ${ASSETS_DIR}/ DESTINATION ${DIST_DIR}/LoopyMSE.app/Contents/Resources)
    install (FILES ${ICON_PATH} DESTINATION ${DIST_DIR}/LoopyMSE.app/Contents/Resources)
    install (FILES ${ASSETS_DIR}/README.md DESTINATION ${DIST_DIR})

    # This copies .dylibs to Frameworks/ but the system will not find them there as it's not searching there:
    # install(RUNTIME_DEPENDENCY_SET LoopyMSEDeps
    #     DESTINATION ${DIST_DIR}/LoopyMSE.app/Contents/Frameworks)

    # This copies AND relocates the libraries
    install (CODE "
        include (BundleUtilities)
        fixup_bundle (\"${DIST_DIR}/LoopyMSE.app\" \"\" \"${sdl2_BINARY_DIR};${sdl2_image_BINARY_DIR};/opt/homebrew/lib;/opt/homebrew/opt/lib;/usr/local/lib\" \"\")
    ")
else ()
    install (DIRECTORY ${ASSETS_DIR}/ DESTINATION ${DIST_DIR})
endif ()

# Touch these files as a reminder that no IP is shipped with LoopyMSE
install (CODE "file (TOUCH \"${DIST_DIR}/__PLACE_BIOS.BIN_HERE__\")")
install (CODE "file (TOUCH \"${DIST_DIR}/__PLACE_SOUNDBIOS.BIN_HERE__\")")
