# mwm — the Motif window manager.
#
# Based on emwm by Alexandr V. Shadchin (https://github.com/alx210/emwm,
# MIT for the parts he wrote, LGPL-2.1 for the Motif-derived code),
# vendored into this tree and renamed to mwm.  It adds Xrandr and
# Xinerama multi-monitor support, UTF-8/Xft window decorations through
# the Xft-capable libXm render tables, built-in workspaces and EWMH
# support.  MIT-SHM is used at runtime when the server provides it.

set(MWM_SRCS
    WmBackdrop.c
    WmCDInfo.c
    WmCDecor.c
    WmCEvent.c
    WmCPlace.c
    WmColormap.c
    WmError.c
    WmEvent.c
    WmFeedback.c
    WmFunction.c
    WmGraphics.c
    WmIDecor.c
    WmIPlace.c
    WmIconBox.c
    WmKeyFocus.c
    WmMain.c
    WmManage.c
    WmProperty.c
    WmResCvt.c
    WmResParse.c
    WmResource.c
    WmSignal.c
    WmWinConf.c
    WmWinInfo.c
    WmWinList.c
    WmWinState.c
    WmXSMP.c
    WmImage.c
    WmInitWs.c
    WmMenu.c
    WmProtocol.c
    WmPresence.c
    WmWrkspace.c
    WmXinerama.c
    WmEwmh.c
    WmRequest.c
)

add_executable(mwm ${MWM_SRCS})

target_include_directories(mwm PRIVATE
    ${CMAKE_SOURCE_DIR}/src/lib/Xm
    ${CMAKE_BINARY_DIR}/include
    ${CMAKE_SOURCE_DIR}/include
)

target_compile_definitions(mwm PRIVATE
    UNMAP_ON_RESTART
    RCDIR="${CMAKE_INSTALL_FULL_SYSCONFDIR}/X11"
)

# The vendored sources keep their upstream warning profile: their
# int/unsigned comparison style trips -Wsign-compare at ~130 sites, all
# in safe-range value comparisons.  Everything else is held to the
# tree-wide standard.  The suppression is set per source file so that
# it is emitted last on the compile line and wins over the flags
# Xm propagates from motif_build_flags (which include -Werror).
set_source_files_properties(${MWM_SRCS} PROPERTIES
    COMPILE_OPTIONS "-Wno-sign-compare;-Wno-error=sign-compare")

target_link_libraries(mwm
    Xm
    PkgConfig::MOTIF_XT
    PkgConfig::MOTIF_XEXT
    PkgConfig::MOTIF_XRANDR
    PkgConfig::MOTIF_XINERAMA
    # WmEwmh.c uses floorf()/ceilf(); the distributions still ship libm
    # separately from libc and enforce listing it (DSO missing from
    # command line).
    m
)

install(TARGETS mwm
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# The app-defaults file must be named after the application class (Mwm).
install(FILES Mwm.ad
    DESTINATION ${CMAKE_INSTALL_DATADIR}/X11/app-defaults
    RENAME Mwm
)

# The system-wide window menu; users copy it to $HOME/.mwmrc to customize.
install(FILES system.mwmrc
    DESTINATION ${CMAKE_INSTALL_FULL_SYSCONFDIR}/X11
)

install(FILES mwm.1
    DESTINATION ${CMAKE_INSTALL_MANDIR}/man1
)
install(FILES mwmrc.4
    DESTINATION ${CMAKE_INSTALL_MANDIR}/man4
)
