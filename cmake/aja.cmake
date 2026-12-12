# AJA NTV2 SDK, built from source (the prebuilt macOS libraries in SDK 16 are Intel-only).
# Set AJA_SDK_DIR to the SDK folder (the one containing ajalibraries/). macOS only for now.
set(AJA_SDK_DIR "" CACHE PATH "AJA NTV2 SDK folder (empty = build without AJA)")
set(BACKTIMER_HAVE_AJA OFF)
if(APPLE AND AJA_SDK_DIR AND EXISTS "${AJA_SDK_DIR}/ajalibraries/ajantv2/includes/ntv2card.h")
    enable_language(C OBJCXX)
    set(_aja "${AJA_SDK_DIR}/ajalibraries")
    set(_aja_sources
        ajaanc/src/ancillarydata.cpp
        ajaanc/src/ancillarydata_cea608.cpp
        ajaanc/src/ancillarydata_cea608_line21.cpp
        ajaanc/src/ancillarydata_cea608_vanc.cpp
        ajaanc/src/ancillarydata_cea708.cpp
        ajaanc/src/ancillarydata_framestatusinfo524D.cpp
        ajaanc/src/ancillarydata_framestatusinfo5251.cpp
        ajaanc/src/ancillarydata_hdr_hdr10.cpp
        ajaanc/src/ancillarydata_hdr_hlg.cpp
        ajaanc/src/ancillarydata_hdr_sdr.cpp
        ajaanc/src/ancillarydata_timecode.cpp
        ajaanc/src/ancillarydata_timecode_atc.cpp
        ajaanc/src/ancillarydata_timecode_vitc.cpp
        ajaanc/src/ancillarydatafactory.cpp
        ajaanc/src/ancillarylist.cpp
        ajabase/common/audioutilities.cpp
        ajabase/common/buffer.cpp
        ajabase/common/common.cpp
        ajabase/common/dpx_hdr.cpp
        ajabase/common/dpxfileio.cpp
        ajabase/common/guid.cpp
        ajabase/common/options_popt.cpp
        ajabase/common/performance.cpp
        ajabase/common/pixelformat.cpp
        ajabase/common/testpatterngen.cpp
        ajabase/common/timebase.cpp
        ajabase/common/timecode.cpp
        ajabase/common/timecodeburn.cpp
        ajabase/common/timer.cpp
        ajabase/common/videoutilities.cpp
        ajabase/common/wavewriter.cpp
        ajabase/network/ip_socket.cpp
        ajabase/network/tcp_socket.cpp
        ajabase/network/udp_socket.cpp
        ajabase/persistence/persistence.cpp
        ajabase/persistence/sqlite3.c
        ajabase/pnp/mac/devicenotifier.cpp
        ajabase/pnp/mac/masterport.cpp
        ajabase/pnp/mac/pnpimpl.cpp
        ajabase/pnp/pnp.cpp
        ajabase/system/atomic.cpp
        ajabase/system/debug.cpp
        ajabase/system/diskstatus.cpp
        ajabase/system/event.cpp
        ajabase/system/file_io.cpp
        ajabase/system/info.cpp
        ajabase/system/lock.cpp
        ajabase/system/log.cpp
        ajabase/system/mac/eventimpl.cpp
        ajabase/system/mac/infoimpl.mm
        ajabase/system/mac/lockimpl.cpp
        ajabase/system/mac/processimpl.cpp
        ajabase/system/mac/pthreadsextra.cpp
        ajabase/system/mac/threadimpl.cpp
        ajabase/system/memory.cpp
        ajabase/system/process.cpp
        ajabase/system/system.cpp
        ajabase/system/systemtime.cpp
        ajabase/system/thread.cpp
        ajantv2/src/mac/ntv2macdriverinterface.cpp
        ajantv2/src/ntv2anc.cpp
        ajantv2/src/ntv2audio.cpp
        ajantv2/src/ntv2autocirculate.cpp
        ajantv2/src/ntv2bitfile.cpp
        ajantv2/src/ntv2bitfilemanager.cpp
        ajantv2/src/ntv2card.cpp
        ajantv2/src/ntv2config2022.cpp
        ajantv2/src/ntv2config2110.cpp
        ajantv2/src/ntv2configts2022.cpp
        ajantv2/src/ntv2csclut.cpp
        ajantv2/src/ntv2cscmatrix.cpp
        ajantv2/src/ntv2debug.cpp
        ajantv2/src/ntv2devicefeatures.cpp
        ajantv2/src/ntv2devicescanner.cpp
        ajantv2/src/ntv2discover.cpp
        ajantv2/src/ntv2dma.cpp
        ajantv2/src/ntv2driverinterface.cpp
        ajantv2/src/ntv2dynamicdevice.cpp
        ajantv2/src/ntv2enhancedcsc.cpp
        ajantv2/src/ntv2formatdescriptor.cpp
        ajantv2/src/ntv2hdmi.cpp
        ajantv2/src/ntv2hevc.cpp
        ajantv2/src/ntv2interrupts.cpp
        ajantv2/src/ntv2konaflashprogram.cpp
        ajantv2/src/ntv2mailbox.cpp
        ajantv2/src/ntv2mbcontroller.cpp
        ajantv2/src/ntv2mcsfile.cpp
        ajantv2/src/ntv2nubaccess.cpp
        ajantv2/src/ntv2nubpktcom.cpp
        ajantv2/src/ntv2publicinterface.cpp
        ajantv2/src/ntv2register.cpp
        ajantv2/src/ntv2registerexpert.cpp
        ajantv2/src/ntv2resample.cpp
        ajantv2/src/ntv2rp188.cpp
        ajantv2/src/ntv2rp215.cpp
        ajantv2/src/ntv2serialcontrol.cpp
        ajantv2/src/ntv2signalrouter.cpp
        ajantv2/src/ntv2spiinterface.cpp
        ajantv2/src/ntv2subscriptions.cpp
        ajantv2/src/ntv2supportlogger.cpp
        ajantv2/src/ntv2task.cpp
        ajantv2/src/ntv2testpatterngen.cpp
        ajantv2/src/ntv2transcode.cpp
        ajantv2/src/ntv2utf8.cpp
        ajantv2/src/ntv2utils.cpp
        ajantv2/src/ntv2verticalfilter.cpp
        ajantv2/src/ntv2vpid.cpp
        ajantv2/src/ntv2vpidfromspec.cpp
    )
    list(TRANSFORM _aja_sources PREPEND "${_aja}/")
    add_library(ajantv2 STATIC ${_aja_sources})
    set_target_properties(ajantv2 PROPERTIES
        AUTOMOC OFF AUTOUIC OFF AUTORCC OFF
        CXX_STANDARD 11
        CXX_STANDARD_REQUIRED ON
    )
    target_compile_definitions(ajantv2 PUBLIC AJAMac AJA_MAC AJASTATIC)
    target_include_directories(ajantv2 SYSTEM PUBLIC
        "${_aja}"
        "${_aja}/ajantv2/includes"
        "${_aja}/ajantv2/src"
        "${_aja}/ajantv2/src/mac"
        "${_aja}/ajaanc/includes"
        "${_aja}/ajabase/common"
        "${_aja}/ajabase/pnp/mac"
        "${_aja}/ajabase/system/mac"
    )
    target_compile_options(ajantv2 PRIVATE -w)
    target_link_libraries(ajantv2 PUBLIC "-framework IOKit" "-framework CoreFoundation" "-framework Foundation")
    set(BACKTIMER_HAVE_AJA ON)
    message(STATUS "AJA input: ${AJA_SDK_DIR}")
else()
    message(STATUS "AJA input: off (set AJA_SDK_DIR to enable)")
endif()
