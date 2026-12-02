# VesperaJDK/CMakeLists.txt
#
# Cross-builds OpenJDK 8 (Zero VM + static JNI libraries per JEP 178)
# for VesperaOS (x86_64-vespera-elf), mirroring the layer-by-layer CMake
# orchestration used for Mesa in VesperaOS/userspace/lib/mesa.
#
# Prerequisites:
#   Run ./scripts/build_host_jre.sh once on the Linux host to populate
#   VesperaJDK/host-image/ (rt.jar + generated JNI & HotSpot headers).
#
# Build layers:
#   Layer 1: hotspot_zero (libjvm.a)
#   Layer 2: libfdlibm.a, libverify.a, libjava.a, libzip.a, libjli.a
#   Layer 3: java executable (Milestone 1: `java -version` + `HelloWorld`)
#   Layer 4: libnio.a, libnet.a, libawt.a, libawt_headless.a
#   Layer 5: liblwjgl64.a (Wayland + EGL + Desktop GL 2.1 -> Minecraft 1.8.9)

cmake_minimum_required(VERSION 3.20)

set(VESPERA_TRIPLE x86_64-vespera-elf)
if(NOT CMAKE_C_COMPILER)
    find_program(VESPERA_CC  ${VESPERA_TRIPLE}-clang HINTS "$ENV{HOME}/opt/vespera-cross/bin")
    find_program(VESPERA_CXX ${VESPERA_TRIPLE}-clang++ HINTS "$ENV{HOME}/opt/vespera-cross/bin")
    if(NOT VESPERA_CC OR NOT VESPERA_CXX)
        message(FATAL_ERROR "${VESPERA_TRIPLE}-clang / -clang++ not found in PATH or ~/opt/vespera-cross/bin.")
    endif()
    set(CMAKE_C_COMPILER   ${VESPERA_CC})
    set(CMAKE_CXX_COMPILER ${VESPERA_CXX})
endif()

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

project(VesperaJDK C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 98)

# ────────────────────────────────────────────────────────────────
# Sysroot & Paths
# ────────────────────────────────────────────────────────────────
if(NOT DEFINED VESPERA_SYSROOT)
    if(DEFINED ENV{VESPERA_SYSROOT})
        set(VESPERA_SYSROOT "$ENV{VESPERA_SYSROOT}")
    else()
        set(VESPERA_SYSROOT "${CMAKE_CURRENT_SOURCE_DIR}/../VesperaSysroot")
    endif()
endif()
get_filename_component(VESPERA_SYSROOT "${VESPERA_SYSROOT}" ABSOLUTE)

set(JDK8U_ROOT      "${CMAKE_CURRENT_SOURCE_DIR}/jdk8u")
set(HOTSPOT_SRC     "${JDK8U_ROOT}/hotspot/src")
set(JDK_SRC         "${JDK8U_ROOT}/jdk/src")
set(VESPERA_PORT    "${CMAKE_CURRENT_SOURCE_DIR}/vespera")
set(HOST_IMAGE_DIR  "${CMAKE_CURRENT_SOURCE_DIR}/host-image")

if(NOT EXISTS "${HOST_IMAGE_DIR}/jre/lib/rt.jar")
    message(FATAL_ERROR
        "VesperaJDK/host-image/jre/lib/rt.jar not found.\n"
        "Run ./scripts/build_host_jre.sh once on the host before building VesperaJDK."
    )
endif()

execute_process(
    COMMAND ${CMAKE_C_COMPILER} -print-resource-dir
    OUTPUT_VARIABLE COMPILER_RESOURCE_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
set(COMPILER_BUILTIN_INCLUDE "${COMPILER_RESOURCE_DIR}/include")

# ────────────────────────────────────────────────────────────────
# Common Compiler Flags (matching VesperaOS/Mesa/VesperaApps)
# ────────────────────────────────────────────────────────────────
set(JDK_COMMON_FLAGS
    -nostdinc
    -fno-stack-protector
    -fno-omit-frame-pointer
    -fno-strict-aliasing
    -fno-delete-null-pointer-checks
    -fwrapv
    -fPIE
    -ftls-model=initial-exec
    -O2
    -g
    -Wno-deprecated-declarations
    -Wno-unused-function
    -Wno-unused-variable
    -Wno-unused-value
    -Wno-parentheses
    -Wno-switch
    -Wno-format
    -Wno-tautological-compare
    -Wno-logical-op-parentheses
    -Wno-invalid-offsetof
    -Wno-unknown-pragmas
    -Wno-dangling-else
    -Wno-register
    --sysroot=${VESPERA_SYSROOT}
    -isystem${VESPERA_SYSROOT}/usr/include
    -idirafter${COMPILER_BUILTIN_INCLUDE}
)

set(JDK_COMMON_CXX_FLAGS
    -nostdinc++
    -nostdlib++
    -fno-exceptions
    -fno-rtti
    -fno-use-cxa-atexit
    -nodefaultlibs
    -std=gnu++98
    -isystem${VESPERA_SYSROOT}/usr/include/c++
    ${JDK_COMMON_FLAGS}
)

# ────────────────────────────────────────────────────────────────
# Layer 1: HotSpot Zero (libjvm.a)
# ────────────────────────────────────────────────────────────────
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/hotspot_zero_sources.cmake")

add_library(hotspot_zero STATIC ${HOTSPOT_ZERO_SOURCES})

set_target_properties(hotspot_zero PROPERTIES
    OUTPUT_NAME "jvm"
)

target_include_directories(hotspot_zero PRIVATE
    "${VESPERA_PORT}/compat"
    "${HOST_IMAGE_DIR}/hotspot/generated"
    "${HOST_IMAGE_DIR}/hotspot/generated/jvmtifiles"
    "${HOST_IMAGE_DIR}/hotspot/generated/jfrfiles"
    "${HOTSPOT_SRC}/share/vm/prims"
    "${HOTSPOT_SRC}/share/vm"
    "${HOTSPOT_SRC}/share/vm/precompiled"
    "${HOTSPOT_SRC}/cpu/zero/vm"
    "${HOTSPOT_SRC}/os_cpu/linux_zero/vm"
    "${HOTSPOT_SRC}/os/linux/vm"
    "${HOTSPOT_SRC}/os/posix/vm"
)

target_compile_definitions(hotspot_zero PRIVATE
    __vespera__
    LINUX
    _GNU_SOURCE
    _LP64=1
    AMD64
    CC_INTERP
    ZERO
    ZERO_LIBARCH="amd64"
    PRODUCT
    STATIC_BUILD
    INCLUDE_JFR=0
    TARGET_OS_FAMILY_linux
    TARGET_ARCH_zero
    TARGET_ARCH_MODEL_zero
    TARGET_OS_ARCH_linux_zero
    TARGET_OS_ARCH_MODEL_linux_zero
    TARGET_COMPILER_gcc
    HOTSPOT_RELEASE_VERSION="25.522-b00"
    JRE_RELEASE_VERSION="1.8.0_522-vespera"
    HOTSPOT_LIB_ARCH="amd64"
    HOTSPOT_BUILD_TARGET="product"
    HOTSPOT_BUILD_USER="vespera"
    HOTSPOT_VM_DISTRO="OpenJDK"
    VM_LITTLE_ENDIAN
    _JNI_IMPLEMENTATION_
)

target_compile_options(hotspot_zero PRIVATE
    $<$<COMPILE_LANGUAGE:C>:${JDK_COMMON_FLAGS}>
    $<$<COMPILE_LANGUAGE:CXX>:${JDK_COMMON_CXX_FLAGS}>
)

set_source_files_properties(
    "${HOTSPOT_SRC}/os/linux/vm/os_linux.cpp"
    PROPERTIES COMPILE_OPTIONS "-I${VESPERA_PORT}"
)

# ────────────────────────────────────────────────────────────────
# Layer 2: Core JDK Native Libraries (Static JNI / JEP 178)
# ────────────────────────────────────────────────────────────────
set(JDK_CORE_COMMON_INCLUDES
    "${VESPERA_PORT}"
    "${VESPERA_PORT}/compat"
    "${HOST_IMAGE_DIR}/jdk/gensrc_headers"
    "${JDK_SRC}/share/javavm/export"
    "${JDK_SRC}/solaris/javavm/export"
    "${JDK_SRC}/share/native/common"
    "${JDK_SRC}/solaris/native/common"
)

set(JDK_CORE_COMMON_DEFS
    __vespera__
    __linux__
    LINUX
    _GNU_SOURCE
    _LP64=1
    AMD64
    _LITTLE_ENDIAN
    ARCH="amd64"
    RELEASE="1.8.0_522"
    STATIC_BUILD
)

# ── libzip.a (against VesperaSysroot libz.a) ────────────────────
set(LIBZIP_SOURCES
    "${JDK_SRC}/share/native/java/util/zip/Adler32.c"
    "${JDK_SRC}/share/native/java/util/zip/CRC32.c"
    "${JDK_SRC}/share/native/java/util/zip/Deflater.c"
    "${JDK_SRC}/share/native/java/util/zip/Inflater.c"
    "${JDK_SRC}/share/native/java/util/zip/ZipFile.c"
    "${JDK_SRC}/share/native/java/util/zip/zip_util.c"
)

add_library(jdk_zip STATIC ${LIBZIP_SOURCES})
set_target_properties(jdk_zip PROPERTIES OUTPUT_NAME "zip")

target_include_directories(jdk_zip PRIVATE
    ${JDK_CORE_COMMON_INCLUDES}
    "${JDK_SRC}/share/native/java/util/zip"
    "${JDK_SRC}/share/native/java/io"
    "${JDK_SRC}/solaris/native/java/io"
)

target_compile_definitions(jdk_zip PRIVATE
    ${JDK_CORE_COMMON_DEFS}
)

target_compile_options(jdk_zip PRIVATE
    ${JDK_COMMON_FLAGS}
    -UDEBUG
)

# ── libfdlibm.a (IEEE-754 StrictMath, pure C) ───────────────────
file(GLOB LIBFDLIBM_SOURCES CONFIGURE_DEPENDS
    "${JDK_SRC}/share/native/java/lang/fdlibm/src/*.c"
)

add_library(jdk_fdlibm STATIC ${LIBFDLIBM_SOURCES})
set_target_properties(jdk_fdlibm PROPERTIES OUTPUT_NAME "fdlibm")

target_include_directories(jdk_fdlibm PRIVATE
    ${JDK_CORE_COMMON_INCLUDES}
    "${JDK_SRC}/share/native/java/lang/fdlibm/include"
)

target_compile_definitions(jdk_fdlibm PRIVATE
    ${JDK_CORE_COMMON_DEFS}
)

target_compile_options(jdk_fdlibm PRIVATE
    ${JDK_COMMON_FLAGS}
    -O0
    -fno-strict-aliasing
    -ffp-contract=off
)

# ── libverify.a (bytecode verifier) ─────────────────────────────
set(LIBVERIFY_SOURCES
    "${JDK_SRC}/share/native/common/check_code.c"
    "${JDK_SRC}/share/native/common/check_format.c"
)

add_library(jdk_verify STATIC ${LIBVERIFY_SOURCES})
set_target_properties(jdk_verify PROPERTIES OUTPUT_NAME "verify")

target_include_directories(jdk_verify PRIVATE
    ${JDK_CORE_COMMON_INCLUDES}
)

target_compile_definitions(jdk_verify PRIVATE
    ${JDK_CORE_COMMON_DEFS}
)

target_compile_options(jdk_verify PRIVATE
    ${JDK_COMMON_FLAGS}
)

# ── libjava.a (core java.lang / java.io / sun.misc JNI) ─────────
set(LIBJAVA_SRC_DIRS
    "${JDK_SRC}/solaris/native/java/lang"
    "${JDK_SRC}/share/native/java/lang"
    "${JDK_SRC}/share/native/java/lang/reflect"
    "${JDK_SRC}/share/native/java/io"
    "${JDK_SRC}/solaris/native/java/io"
    "${JDK_SRC}/share/native/java/nio"
    "${JDK_SRC}/share/native/java/security"
    "${JDK_SRC}/share/native/common"
    "${JDK_SRC}/share/native/sun/misc"
    "${JDK_SRC}/share/native/sun/reflect"
    "${JDK_SRC}/share/native/java/util"
    "${JDK_SRC}/share/native/java/util/concurrent/atomic"
    "${JDK_SRC}/solaris/native/common"
    "${JDK_SRC}/solaris/native/java/util"
    "${JDK_SRC}/linux/native/jdk/internal/platform/cgroupv1"
)

set(LIBJAVA_SOURCES "")
foreach(_dir IN LISTS LIBJAVA_SRC_DIRS)
    file(GLOB _srcs CONFIGURE_DEPENDS "${_dir}/*.c")
    list(APPEND LIBJAVA_SOURCES ${_srcs})
endforeach()

# Exclude files belonging to other libraries or non-Linux platforms (jio.c duplicates libjvm.a in STATIC_BUILD)
list(FILTER LIBJAVA_SOURCES EXCLUDE REGEX "/(check_code|check_format|jio|jspawnhelper|java_props_macosx|ProcessImpl_md|WinNTFileSystem_md|dirent_md|WindowsPreferences)\\.c$")

add_library(jdk_java STATIC ${LIBJAVA_SOURCES})
set_target_properties(jdk_java PROPERTIES OUTPUT_NAME "java")

target_include_directories(jdk_java PRIVATE
    ${JDK_CORE_COMMON_INCLUDES}
    ${LIBJAVA_SRC_DIRS}
    "${JDK_SRC}/share/native/java/lang/fdlibm/include"
)

target_compile_definitions(jdk_java PRIVATE
    ${JDK_CORE_COMMON_DEFS}
    ARCHPROPNAME="amd64"
    JDK_MAJOR_VERSION="1"
    JDK_MINOR_VERSION="8"
    JDK_MICRO_VERSION="0"
    JDK_UPDATE_VERSION="522"
    JDK_BUILD_NUMBER="b00"
    VENDOR="OpenJDK"
    VENDOR_URL="https://openjdk.org/"
    VENDOR_URL_BUG="https://github.com/VesperaOS"
)

target_compile_options(jdk_java PRIVATE
    ${JDK_COMMON_FLAGS}
)

# ── libnet.a (java.net / sun.net JNI) ───────────────────────────
set(LIBNET_SRC_DIRS
    "${JDK_SRC}/share/native/java/net"
    "${JDK_SRC}/solaris/native/java/net"
    "${JDK_SRC}/solaris/native/sun/net"
    "${JDK_SRC}/solaris/native/sun/net/dns"
    "${JDK_SRC}/solaris/native/sun/net/spi"
    "${JDK_SRC}/solaris/native/sun/net/sdp"
)

set(LIBNET_SOURCES "")
foreach(_dir IN LISTS LIBNET_SRC_DIRS)
    file(GLOB _srcs CONFIGURE_DEPENDS "${_dir}/*.c")
    list(APPEND LIBNET_SOURCES ${_srcs})
endforeach()

list(FILTER LIBNET_SOURCES EXCLUDE REGEX "/(bsd_close|TwoStacksPlainSocketImpl|DualStackPlainSocketImpl|TwoStacksPlainDatagramSocketImpl|DualStackPlainDatagramSocketImpl|NTLMAuthSequence|NetworkInterface_winXP)\\.c$")

add_library(jdk_net STATIC ${LIBNET_SOURCES})
set_target_properties(jdk_net PROPERTIES OUTPUT_NAME "net")

target_include_directories(jdk_net PRIVATE
    ${JDK_CORE_COMMON_INCLUDES}
    ${LIBNET_SRC_DIRS}
)

target_compile_definitions(jdk_net PRIVATE
    ${JDK_CORE_COMMON_DEFS}
)

target_compile_options(jdk_net PRIVATE
    ${JDK_COMMON_FLAGS}
)

# ── libnio.a (java.nio / sun.nio.ch / sun.nio.fs JNI) ───────────
set(LIBNIO_SOURCES
    "${JDK_SRC}/solaris/native/java/nio/MappedByteBuffer.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/DatagramChannelImpl.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/DatagramDispatcher.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/EPoll.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/EPollArrayWrapper.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/EPollPort.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/FileChannelImpl.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/FileDispatcherImpl.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/FileKey.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/IOUtil.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/InheritedChannel.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/NativeThread.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/Net.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/PollArrayWrapper.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/ServerSocketChannelImpl.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/SocketChannelImpl.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/SocketDispatcher.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/UnixAsynchronousServerSocketChannelImpl.c"
    "${JDK_SRC}/solaris/native/sun/nio/ch/UnixAsynchronousSocketChannelImpl.c"
    "${JDK_SRC}/solaris/native/sun/nio/fs/GnomeFileTypeDetector.c"
    "${JDK_SRC}/solaris/native/sun/nio/fs/LinuxNativeDispatcher.c"
    "${JDK_SRC}/solaris/native/sun/nio/fs/LinuxWatchService.c"
    "${JDK_SRC}/solaris/native/sun/nio/fs/MagicFileTypeDetector.c"
    "${JDK_SRC}/solaris/native/sun/nio/fs/UnixCopyFile.c"
    "${JDK_SRC}/solaris/native/sun/nio/fs/UnixNativeDispatcher.c"
)

add_library(jdk_nio STATIC ${LIBNIO_SOURCES})
set_target_properties(jdk_nio PROPERTIES OUTPUT_NAME "nio")

target_include_directories(jdk_nio PRIVATE
    ${JDK_CORE_COMMON_INCLUDES}
    "${JDK_SRC}/share/native/sun/nio/ch"
    "${JDK_SRC}/solaris/native/sun/nio/ch"
    "${JDK_SRC}/solaris/native/sun/nio/fs"
    "${JDK_SRC}/share/native/java/io"
    "${JDK_SRC}/solaris/native/java/io"
    "${JDK_SRC}/share/native/java/net"
    "${JDK_SRC}/solaris/native/java/net"
)

target_compile_definitions(jdk_nio PRIVATE
    ${JDK_CORE_COMMON_DEFS}
)

target_compile_options(jdk_nio PRIVATE
    ${JDK_COMMON_FLAGS}
)

# ── libmanagement.a (java.lang.management / sun.management JNI) ─
set(LIBMANAGEMENT_SRC_DIRS
    "${JDK_SRC}/share/native/sun/management"
    "${JDK_SRC}/solaris/native/sun/management"
)

set(LIBMANAGEMENT_SOURCES "")
foreach(_dir IN LISTS LIBMANAGEMENT_SRC_DIRS)
    file(GLOB _srcs CONFIGURE_DEPENDS "${_dir}/*.c")
    list(APPEND LIBMANAGEMENT_SOURCES ${_srcs})
endforeach()

list(FILTER LIBMANAGEMENT_SOURCES EXCLUDE REGEX "/(SolarisOperatingSystem|MacosxOperatingSystem)\\.c$")

add_library(jdk_management STATIC ${LIBMANAGEMENT_SOURCES})
set_target_properties(jdk_management PROPERTIES OUTPUT_NAME "management")

target_include_directories(jdk_management PRIVATE
    ${JDK_CORE_COMMON_INCLUDES}
    ${LIBMANAGEMENT_SRC_DIRS}
)

target_compile_definitions(jdk_management PRIVATE
    ${JDK_CORE_COMMON_DEFS}
)

target_compile_options(jdk_management PRIVATE
    ${JDK_COMMON_FLAGS}
)

# ── libawt.a (core Java2D / BufferedImage / ImageIO software loops)
set(LIBAWT_INCLUDES
    ${JDK_CORE_COMMON_INCLUDES}
    "${JDK_SRC}/share/native/sun/awt"
    "${JDK_SRC}/solaris/native/sun/awt"
    "${JDK_SRC}/share/native/sun/awt/image"
    "${JDK_SRC}/share/native/sun/awt/image/gif"
    "${JDK_SRC}/share/native/sun/awt/image/cvutils"
    "${JDK_SRC}/share/native/sun/awt/medialib"
    "${JDK_SRC}/share/native/sun/awt/debug"
    "${JDK_SRC}/share/native/sun/awt/utility"
    "${JDK_SRC}/share/native/sun/java2d"
    "${JDK_SRC}/solaris/native/sun/java2d"
    "${JDK_SRC}/share/native/sun/java2d/loops"
    "${JDK_SRC}/share/native/sun/java2d/pipe"
    "${JDK_SRC}/share/native/sun/java2d/opengl"
    "${JDK_SRC}/solaris/native/sun/java2d/opengl"
    "${JDK_SRC}/solaris/native/sun/java2d/x11"
    "${JDK_SRC}/solaris/native/sun/jdga"
    "${JDK_SRC}/share/native/sun/font"
    "${JDK_SRC}/solaris/native/sun/font"
)

set(LIBAWT_SOURCES
    "${JDK_SRC}/share/native/sun/awt/image/gif/gifdecoder.c"
    "${JDK_SRC}/share/native/sun/awt/image/imageInitIDs.c"
    "${JDK_SRC}/share/native/sun/awt/image/cvutils/img_globals.c"
    "${JDK_SRC}/share/native/sun/java2d/SurfaceData.c"
    "${JDK_SRC}/share/native/sun/java2d/pipe/Region.c"
    "${JDK_SRC}/share/native/sun/awt/image/BufImgSurfaceData.c"
    "${JDK_SRC}/share/native/sun/java2d/Disposer.c"
    "${JDK_SRC}/share/native/sun/java2d/Trace.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/GraphicsPrimitiveMgr.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/Blit.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/BlitBg.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/ScaledBlit.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/FillRect.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/FillSpans.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/FillParallelogram.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/DrawParallelogram.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/DrawLine.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/DrawRect.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/DrawPolygons.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/DrawPath.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/FillPath.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/ProcessPath.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/MaskBlit.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/MaskFill.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/TransformHelper.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/AlphaMath.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/AlphaMacros.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/AnyByte.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/ByteBinary1Bit.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/ByteBinary2Bit.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/ByteBinary4Bit.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/ByteIndexed.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/ByteGray.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/Index8Gray.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/Index12Gray.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/AnyShort.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/Ushort555Rgb.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/Ushort565Rgb.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/Ushort4444Argb.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/Ushort555Rgbx.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/UshortGray.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/UshortIndexed.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/Any3Byte.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/ThreeByteBgr.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/AnyInt.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/IntArgb.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/IntArgbPre.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/IntArgbBm.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/IntRgb.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/IntBgr.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/IntRgbx.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/Any4Byte.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/FourByteAbgr.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/FourByteAbgrPre.c"
    "${JDK_SRC}/share/native/sun/java2d/pipe/BufferedMaskBlit.c"
    "${JDK_SRC}/share/native/sun/java2d/pipe/BufferedRenderPipe.c"
    "${JDK_SRC}/share/native/sun/java2d/pipe/ShapeSpanIterator.c"
    "${JDK_SRC}/share/native/sun/java2d/pipe/SpanClipRenderer.c"
    "${JDK_SRC}/share/native/sun/awt/image/awt_ImageRep.c"
    "${JDK_SRC}/share/native/sun/awt/medialib/awt_ImagingLib.c"
    "${JDK_SRC}/solaris/native/sun/awt/awt_Mlib.c"
    "${JDK_SRC}/share/native/sun/awt/image/awt_parseImage.c"
    "${JDK_SRC}/share/native/sun/awt/image/DataBufferNative.c"
    "${JDK_SRC}/share/native/sun/awt/image/dither.c"
    "${JDK_SRC}/share/native/sun/awt/debug/debug_assert.c"
    "${JDK_SRC}/share/native/sun/awt/debug/debug_mem.c"
    "${JDK_SRC}/share/native/sun/awt/debug/debug_trace.c"
    "${JDK_SRC}/share/native/sun/awt/debug/debug_util.c"
    "${JDK_SRC}/solaris/native/sun/awt/awt_LoadLibrary.c"
    "${JDK_SRC}/solaris/native/sun/awt/initIDs.c"
    "${JDK_SRC}/share/native/sun/awt/image/cvutils/img_colors.c"
    "${JDK_SRC}/share/native/sun/java2d/loops/MapAccelFunc.c"
)

add_library(jdk_awt STATIC ${LIBAWT_SOURCES})
set_target_properties(jdk_awt PROPERTIES OUTPUT_NAME "awt")

target_include_directories(jdk_awt PRIVATE ${LIBAWT_INCLUDES})
target_compile_definitions(jdk_awt PRIVATE
    ${JDK_CORE_COMMON_DEFS}
    HEADLESS=true
    __MEDIALIB_OLD_NAMES
    __USE_J2D_NAMES
    MLIB_NO_LIBSUNMATH
)
target_compile_options(jdk_awt PRIVATE ${JDK_COMMON_FLAGS})

# ── libawt_headless.a (Headless AWT toolkit, zero X11 deps) ─────
set(LIBAWT_HEADLESS_SOURCES
    "${JDK_SRC}/solaris/native/sun/awt/awt_Font.c"
    "${JDK_SRC}/solaris/native/sun/awt/HeadlessToolkit.c"
    "${JDK_SRC}/solaris/native/sun/awt/fontpath.c"
    "${JDK_SRC}/solaris/native/sun/awt/VDrawingArea.c"
    "${JDK_SRC}/solaris/native/sun/awt/X11Color.c"
    "${JDK_SRC}/solaris/native/sun/java2d/x11/X11Renderer.c"
    "${JDK_SRC}/solaris/native/sun/java2d/x11/X11PMBlitLoops.c"
    "${JDK_SRC}/solaris/native/sun/java2d/x11/X11SurfaceData.c"
    "${JDK_SRC}/solaris/native/sun/java2d/x11/X11FontScaler_md.c"
    "${JDK_SRC}/solaris/native/sun/java2d/x11/X11TextRenderer_md.c"
)

add_library(jdk_awt_headless STATIC ${LIBAWT_HEADLESS_SOURCES})
set_target_properties(jdk_awt_headless PROPERTIES OUTPUT_NAME "awt_headless")

target_include_directories(jdk_awt_headless PRIVATE ${LIBAWT_INCLUDES})
target_compile_definitions(jdk_awt_headless PRIVATE
    ${JDK_CORE_COMMON_DEFS}
    HEADLESS=true
    PACKAGE_PATH=""
)
target_compile_options(jdk_awt_headless PRIVATE ${JDK_COMMON_FLAGS})

# ────────────────────────────────────────────────────────────────
# Layer 3: Static-JNI Symbol Table + `java` Launcher Executable
# ────────────────────────────────────────────────────────────────
set(VESPERA_CRT0 "${VESPERA_SYSROOT}/usr/lib/crt0.o")
set_source_files_properties(${VESPERA_CRT0} PROPERTIES GENERATED TRUE)

set(VESPERA_JNI_TABLE_C "${CMAKE_CURRENT_BINARY_DIR}/vespera_jni_table.c")

add_custom_command(
    OUTPUT "${VESPERA_JNI_TABLE_C}"
    COMMAND python3 "${CMAKE_CURRENT_SOURCE_DIR}/scripts/gen_static_jni_table.py"
        "${VESPERA_JNI_TABLE_C}"
        "$<TARGET_FILE:jdk_java>"
        "$<TARGET_FILE:jdk_zip>"
        "$<TARGET_FILE:jdk_verify>"
        "$<TARGET_FILE:jdk_net>"
        "$<TARGET_FILE:jdk_nio>"
        "$<TARGET_FILE:jdk_management>"
        "$<TARGET_FILE:jdk_awt>"
        "$<TARGET_FILE:jdk_awt_headless>"
    DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/gen_static_jni_table.py"
        jdk_java
        jdk_zip
        jdk_verify
        jdk_net
        jdk_nio
        jdk_management
        jdk_awt
        jdk_awt_headless
    COMMENT "Generating Static-JNI lookup table (vespera_jni_table.c)"
    VERBATIM
)

add_library(vespera_jni_static STATIC
    "${VESPERA_PORT}/jni_static.c"
    "${VESPERA_JNI_TABLE_C}"
)

target_include_directories(vespera_jni_static PRIVATE
    "${VESPERA_PORT}"
    "${JDK_SRC}/share/javavm/export"
    "${JDK_SRC}/solaris/javavm/export"
)

target_compile_definitions(vespera_jni_static PRIVATE __vespera__ _LP64=1 STATIC_BUILD)
target_compile_options(vespera_jni_static PRIVATE ${JDK_COMMON_FLAGS})

set(VESPERA_JVM_LINK_LIBS
    -Wl,--start-group
    vespera_jni_static
    hotspot_zero
    jdk_java
    jdk_net
    jdk_nio
    jdk_management
    jdk_awt
    jdk_awt_headless
    jdk_zip
    jdk_verify
    jdk_fdlibm
    "${VESPERA_SYSROOT}/usr/lib/libz.a"
    "${VESPERA_SYSROOT}/usr/lib/libffi.a"
    "${VESPERA_SYSROOT}/usr/lib/libvesp++.a"
    "${VESPERA_SYSROOT}/usr/lib/libvesp.a"
    -Wl,--end-group
)

set(VESPERA_JVM_LINK_OPTS
    -nostdlib
    -fno-stack-protector
    -fPIE
    -pie
    -ftls-model=initial-exec
    -Wl,-dynamic-linker=/lib/ld-vespera.so
    --sysroot=${VESPERA_SYSROOT}
    -L${VESPERA_SYSROOT}/usr/lib
)

# ── Main `java` executable ──────────────────────────────────────
add_executable(java
    ${VESPERA_CRT0}
    "${VESPERA_PORT}/java_launcher.c"
)

target_include_directories(java PRIVATE
    "${JDK_SRC}/share/javavm/export"
    "${JDK_SRC}/solaris/javavm/export"
)

target_compile_definitions(java PRIVATE __vespera__ _LP64=1 STATIC_BUILD)
target_compile_options(java PRIVATE ${JDK_COMMON_FLAGS})
target_link_libraries(java PRIVATE ${VESPERA_JVM_LINK_LIBS})
target_link_options(java PRIVATE ${VESPERA_JVM_LINK_OPTS})

# ── Minimal link-test binary ────────────────────────────────────
add_executable(jvm_linktest
    ${VESPERA_CRT0}
    "${VESPERA_PORT}/jvm_linktest.c"
)

target_include_directories(jvm_linktest PRIVATE
    "${JDK_SRC}/share/javavm/export"
    "${JDK_SRC}/solaris/javavm/export"
)

target_compile_definitions(jvm_linktest PRIVATE __vespera__ _LP64=1)
target_compile_options(jvm_linktest PRIVATE ${JDK_COMMON_FLAGS})
target_link_libraries(jvm_linktest PRIVATE ${VESPERA_JVM_LINK_LIBS})
target_link_options(jvm_linktest PRIVATE ${VESPERA_JVM_LINK_OPTS})

# ────────────────────────────────────────────────────────────────
# Install JRE class libraries & `java` binary into sysroot
# ────────────────────────────────────────────────────────────────
set(JDK_INSTALL_PREFIX "${VESPERA_SYSROOT}/usr/lib/jvm/openjdk-8")

install(
    TARGETS java
    RUNTIME DESTINATION "${VESPERA_SYSROOT}/bin"
    COMPONENT jdk_runtime
)

install(
    DIRECTORY "${HOST_IMAGE_DIR}/jre/lib/"
    DESTINATION "${JDK_INSTALL_PREFIX}/jre/lib"
    COMPONENT jdk_jre_libs
)

message(STATUS "VesperaJDK configured:")
message(STATUS "  Sysroot    : ${VESPERA_SYSROOT}")
message(STATUS "  jdk8u      : ${JDK8U_ROOT}")
message(STATUS "  host-image : ${HOST_IMAGE_DIR}")
message(STATUS "  install    : ${JDK_INSTALL_PREFIX}")
