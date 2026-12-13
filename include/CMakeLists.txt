# The Xm headers are installed from the explicit lists in src/lib/Xm.

# The Dt headers are only here so that uil, wml and mwm can be built with
# CDE support (see Dt/README); CDE provides the real ones.  Do not install
# them.

# Create include directory
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/include)

# Xm/Xm.h is generated in src/lib/Xm.
