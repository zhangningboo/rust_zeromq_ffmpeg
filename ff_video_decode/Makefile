DEBUG        ?= 0
CHIP         ?= bm1684
SUBTYPE      ?= asic
PRODUCTFORM  ?= soc

INSTALL_DIR    ?= release

NATIVE_SDK_DIR ?= ../../install/$(PRODUCTFORM)_$(CHIP)_$(SUBTYPE)/decode
VPU_SDK_DIR    ?= $(NATIVE_SDK_DIR)
JPU_SDK_DIR    ?= $(NATIVE_SDK_DIR)
YUV_SDK_DIR    ?= $(NATIVE_SDK_DIR)
VPP_SDK_DIR    ?= $(NATIVE_SDK_DIR)
ION_SDK_DIR    ?= $(NATIVE_SDK_DIR)

FF_SDK_DIR     ?= ../../install/$(PRODUCTFORM)_$(CHIP)_$(SUBTYPE)/ffmpeg/usr/local
#TODO
BMLIB_DIR      ?= ../../bm_opencv/3rdparty/libbmcv/
BMCV_SDK_DIR   ?= ../../install/$(PRODUCTFORM)_$(CHIP)_$(SUBTYPE)/bmcv

ifeq ($(PRODUCTFORM),pcie) # pcie mode
    CROSS_CC_PREFIX =
endif

ifeq ($(PRODUCTFORM),soc)
    CROSS_CC_PREFIX = aarch64-linux-gnu-
endif

ifeq ($(PRODUCTFORM),pcie_arm64)
    CROSS_CC_PREFIX = aarch64-linux-gnu-
endif

ifeq ($(PRODUCTFORM),pcie_loongarch64)
    CROSS_CC_PREFIX = loongarch64-linux-gnu-
endif

ifeq ($(PRODUCTFORM),pcie_mips64)
    CROSS_CC_PREFIX = mips-linux-gnu-
    CPPFLAGS += -mips64r2 -mabi=64 -march=gs464e -D_GLIBCXX_USE_CXX11_ABI=0
endif

ifeq ($(PRODUCTFORM),pcie_sw64)
    CROSS_CC_PREFIX = sw_64-sunway-linux-gnu-
    NATIVE_SDK_LDLIBS+=-lstdc++
endif

CC  = $(CROSS_CC_PREFIX)gcc
CXX = $(CROSS_CC_PREFIX)g++

CPPFLAGS += -fPIC -Wall -Wl,--fatal-warning
ifeq ($(DEBUG), 0)
    CPPFLAGS += -O2
else
    CPPFLAGS += -g
endif

ifneq ($(PRODUCTFORM),soc)
    CPPFLAGS += -DBM_PCIE_MODE
endif

# NATIVE API SDK
NATIVE_SDK_HEADERS:=-I$(JPU_SDK_DIR)/include/ -I$(VPU_SDK_DIR)/include/ -I$(YUV_SDK_DIR)/include/ -I$(VPP_SDK_DIR)/include/ -I$(ION_SDK_DIR)/include/ -I$(NATIVE_SDK_DIR)/include/
NATIVE_SDK_LDFLAGS:=-L$(JPU_SDK_DIR)/lib/ -L$(VPU_SDK_DIR)/lib/ -L$(YUV_SDK_DIR)/lib/ -L$(VPP_SDK_DIR)/lib/ -L$(ION_SDK_DIR)/lib/ -L$(NATIVE_SDK_DIR)/lib/
NATIVE_SDK_LDLIBS :=-lbmion -lbmjpulite -lbmjpuapi -lbmvpulite -lbmvpuapi -lbmvideo -lbmcv -lvpp_cmodel
#ifneq ($(PRODUCTFORM),soc) # for pcie x86_64 or pcie aarch64
    NATIVE_SDK_HEADERS += -I$(BMLIB_DIR)/include/ -I$(BMCV_SDK_DIR)/include/
    NATIVE_SDK_LDFLAGS += -L$(BMLIB_DIR)/lib/$(PRODUCTFORM) -L$(BMCV_SDK_DIR)/lib
    NATIVE_SDK_LDLIBS  += -lbmlib
#endif

# FFMPEG SDK
FF_SDK_HEADERS := -I$(FF_SDK_DIR)/include/
FF_SDK_LDFLAGS := -L$(FF_SDK_DIR)/lib/
FF_SDK_LDLIBS  := -lavfilter -lavformat -lavcodec -lswscale -lavutil -lswresample

# For linking static libraries of ffmpeg
#FF_SDK_LDLIBS += -losip -lssl -lcrypto -lm -ldl -lpthread -lrt -lfreetype -lz -lresolv

CPPFLAGS += $(NATIVE_SDK_HEADERS) $(FF_SDK_HEADERS)
LDFLAGS  := $(NATIVE_SDK_LDFLAGS) $(FF_SDK_LDFLAGS)
LDLIBS   := $(FF_SDK_LDLIBS) $(NATIVE_SDK_LDLIBS) -lstdc++ -lpthread

ifeq ($(PRODUCTFORM),pcie_loongarch64)
LDLIBS   += -lm -lpthread  -lresolv  -lrt  -ldl -lstdc++
endif


TARGET=test_bm_restart
MAKEFILE=Makefile
ALLOBJS=*.o
ALLDEPS=*.dep
RM=rm -rf
CP=cp -f

SOURCES := ff_video_decode.cpp test_ff_video_decode.cpp

OBJECTPATHS:=$(patsubst %.cpp,%.o,$(SOURCES))

.phony: all clean

all: $(TARGET)

$(TARGET): $(OBJECTPATHS)
	$(CC) -o $@ $(OBJECTPATHS) $(LDFLAGS) $(LDLIBS) $(CPPFLAGS)

install: $(TARGET)
	install -d $(INSTALL_DIR)/bin
	install $(TARGET) $(INSTALL_DIR)/bin

uninstall:
	$(RM) $(INSTALL_DIR)/bin/$(TARGET)

clean:
	$(RM) $(TARGET)
	$(RM) $(ALLDEPS)
	$(RM) $(ALLOBJS)

test_ff_video_decode.o : test_ff_video_decode.cpp $(MAKEFILE)
	$(CXX) $(CPPFLAGS) -c $< -o $@ -MD -MF $(@:.o=.dep)
