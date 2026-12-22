# Offscreen widget gallery used to review the style without installing it.
add_executable(vitro-gallery main.cpp)
target_link_libraries(vitro-gallery PRIVATE Qt6::Widgets KF6::ColorScheme KF6::ConfigCore)
