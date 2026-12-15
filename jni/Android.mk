LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE     := GangOverflowProbe
LOCAL_SRC_FILES  := main.cpp probe.cpp \
                    $(wildcard $(AML_INCLUDE)/mod/logger.cpp) \
                    $(wildcard $(AML_INCLUDE)/mod/config.cpp)
# AML_INCLUDE is passed in by the build (folder that contains mod/amlmod.h)
LOCAL_C_INCLUDES += $(AML_INCLUDE)
LOCAL_CPPFLAGS   += -std=c++17 -O2
LOCAL_LDLIBS     := -llog
include $(BUILD_SHARED_LIBRARY)
