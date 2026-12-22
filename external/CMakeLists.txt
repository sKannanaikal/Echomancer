set(BOOST_INCLUDE_LIBRARIES program_options)
add_subdirectory(boost EXCLUDE_FROM_ALL)

if(BUILD_TESTING)
  set(BUILD_GMOCK OFF)
  set(INSTALL_GTEST OFF)
  add_subdirectory(googletest EXCLUDE_FROM_ALL)
endif()
