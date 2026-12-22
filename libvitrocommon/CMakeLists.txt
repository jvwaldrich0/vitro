add_library(vitrocommon${QT_MAJOR_VERSION} OBJECT vitroboxshadowrenderer.cpp)

set_target_properties(vitrocommon${QT_MAJOR_VERSION} PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_link_libraries(vitrocommon${QT_MAJOR_VERSION}
    PUBLIC
        Qt${QT_MAJOR_VERSION}::Core
        Qt${QT_MAJOR_VERSION}::Gui)
