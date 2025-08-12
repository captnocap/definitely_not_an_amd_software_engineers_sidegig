# Build and installation scripts

# Configure installation script
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/install.sh.in
    ${CMAKE_CURRENT_BINARY_DIR}/install.sh
    @ONLY
)

# Configure uninstall script
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/uninstall.sh.in
    ${CMAKE_CURRENT_BINARY_DIR}/uninstall.sh
    @ONLY
)

# Configure DKMS configuration
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/dkms.conf.in
    ${CMAKE_CURRENT_BINARY_DIR}/dkms.conf
    @ONLY
)

# Make scripts executable
file(CHMOD ${CMAKE_CURRENT_BINARY_DIR}/install.sh
    PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE
                GROUP_READ GROUP_EXECUTE
                WORLD_READ WORLD_EXECUTE
)

file(CHMOD ${CMAKE_CURRENT_BINARY_DIR}/uninstall.sh
    PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE
                GROUP_READ GROUP_EXECUTE
                WORLD_READ WORLD_EXECUTE
)

# Install scripts
install(PROGRAMS
    ${CMAKE_CURRENT_BINARY_DIR}/install.sh
    ${CMAKE_CURRENT_BINARY_DIR}/uninstall.sh
    build/build-all.sh
    build/cross-compile.sh
    packaging/create-deb.sh
    packaging/create-rpm.sh
    DESTINATION share/rocm-rdna3-drivers/scripts
)

# Install DKMS configuration
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/dkms.conf
    DESTINATION src/rocm-rdna3-drivers-${PROJECT_VERSION}
)