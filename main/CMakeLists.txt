# Generate the bundled public identity using only checked-in source files.
# ESP-IDF also evaluates this file in script mode to discover dependencies.
# Generate files only during the real configure pass, inside the build tree.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    set(shared_identity_json "${PROJECT_DIR}/config/shared-go-plus.json")
    set(shared_identity_generator "${PROJECT_DIR}/tools/generate_shared_credentials.py")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${shared_identity_json}" "${shared_identity_generator}" "${PROJECT_DIR}/tools/provision.py")
    execute_process(COMMAND "${PYTHON}" "${shared_identity_generator}"
        "${shared_identity_json}" "${CMAKE_CURRENT_BINARY_DIR}/shared_go_plus.h"
        RESULT_VARIABLE shared_identity_result)
    if(NOT shared_identity_result EQUAL 0)
        message(FATAL_ERROR "Could not validate and generate the bundled public GO Plus identity")
    endif()
endif()

idf_component_register(SRCS app_main.cpp paper_display.cpp paper_ui.cpp paper_credentials.c protocol_bridge.c
    paper_diagnostics.c diag_store.c paper_leds.cpp paper_audio.cpp
    INCLUDE_DIRS . "${CMAKE_CURRENT_BINARY_DIR}" REQUIRES pgpemu M5Unified M5GFX esp_pm esp_driver_usb_serial_jtag
    EMBED_FILES "../assets/audio/pokemon.wav" "../assets/audio/stop.wav" "../assets/audio/sent.wav"
        "../assets/audio/caught.wav" "../assets/audio/items.wav" "../assets/audio/fled.wav" "../assets/audio/warning.wav")

target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
