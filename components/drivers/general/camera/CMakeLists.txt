set(srcs "")
if(CONFIG_DRONE_CAMERA_ENABLE)
    list(APPEND srcs "camera_setup.c" "camera_http.c")
endif()

# REQUIRES must be unconditional: IDF resolves component requirements before
# sdkconfig values are known. esp32-camera itself is injected by the component
# manager from idf_component.yml.
idf_component_register(SRCS ${srcs}
                       INCLUDE_DIRS "include"
                       REQUIRES esp_http_server esp_timer i2c_bus)
