if(CONFIG_CFS_PSP)
  set(CFE_SYSTEM_PSPNAME "generic-zephyr")

  # The PSP reads cFE's target_config.h (GLOBAL_CONFIGDATA). Zephyr knows
  # the directories of all modules before it adds the first one, so this
  # works although cFE is added after the PSP.
  set(CFE_SOURCE_DIR "${ZEPHYR_CFE_MODULE_DIR}" CACHE PATH
      "cFE source tree providing cmake/target/inc/target_config.h")
  if(NOT EXISTS "${CFE_SOURCE_DIR}/cmake/target/inc/target_config.h")
    message(FATAL_ERROR
      "cFS PSP: no cmake/target/inc/target_config.h in CFE_SOURCE_DIR "
      "'${CFE_SOURCE_DIR}'. Run 'west update cfe' or set CFE_SOURCE_DIR.")
  endif()

  # Normally provided by the cFE build (cmake/arch_build.cmake).
  function(add_psp_module MOD_NAME MOD_SRC_FILES)
    add_library(${MOD_NAME} STATIC ${MOD_SRC_FILES} ${ARGN})
    target_link_libraries(${MOD_NAME} PRIVATE psp_module_api zephyr_interface)
    target_compile_definitions(${MOD_NAME} PRIVATE _CFE_PSP_MODULE_)
    add_dependencies(${MOD_NAME} zephyr_generated_headers)
  endfunction()

  add_subdirectory(${ZEPHYR_CURRENT_MODULE_DIR} build)

  foreach(PSP_LIB psp-${CFE_SYSTEM_PSPNAME}-shared psp-${CFE_SYSTEM_PSPNAME})
    target_link_libraries(${PSP_LIB} PRIVATE zephyr_interface)
    add_dependencies(${PSP_LIB} zephyr_generated_headers)
  endforeach()

  # Zephyr links the PSP as a whole archive, so its OS_Application_Startup
  # replaces the OSAL BSP default in osal_bsp_defaults.
  zephyr_append_cmake_library(psp-${CFE_SYSTEM_PSPNAME})

  add_library(psp_public_api INTERFACE)
  target_include_directories(psp_public_api INTERFACE
      ${ZEPHYR_CURRENT_MODULE_DIR}/fsw/inc
      ${CMAKE_CURRENT_BINARY_DIR}/build/inc  # pspconfig.h
  )
  target_link_libraries(psp_public_api INTERFACE osal_public_api)
  set_property(GLOBAL APPEND PROPERTY ZEPHYR_INTERFACE_LIBS psp_public_api)
endif()
