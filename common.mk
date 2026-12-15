# 상품 모듈 공통 빌드 규칙 (macOS / Linux).
#
# 상품 폴더의 Makefile 에서:
#   MODULE := EuropeanOption           # 결과 파일: build/EuropeanOption.so (폴더 이름과 같게)
#   SRCS   := price.cpp c_api.cpp
#   TEST_SRCS := test/test_main.cpp    # 선택: make test (자동 검사)
#   RUN_SRCS  := test/manual_test.cpp  # 선택: make run (직접 값을 넣어 계산)
#   include ../common.mk
#
# 대상:
#   make            .so 빌드 (release, -O2)
#   make DEBUG=1    디버그 빌드 (-O0 -g)
#   make test       .so 를 dlopen 해서 공개 C 함수를 호출하는 테스트 실행
#   make run        직접 값을 넣어 계산 (값을 물어봄). 인자로 주려면 make run ARGS="spot=105 strike=100"
#   make install    $(INSTALL_DIR)/{MODULE}/{MODULE}.so 로 복사 (Rust 서버가 읽는 위치)
#   make clean
#
# INSTALL_DIR 기본값: 이 폴더 옆의 RustValuationProgram4SecuritiesCompany/CppModule
#   다른 곳으로: make install INSTALL_DIR=/path/to/CppModule
#
# macOS 에서도 확장자는 .so 로 만든다 (형식은 Mach-O, 서버는 확장자와 무관하게 로드).
# Apple Silicon 이면 기본으로 arm64 로 빌드됨. 다른 아키텍처가 필요하면 ARCH=x86_64.

CXX      ?= c++
CXXSTD   ?= -std=c++17
BUILD    := build
LIB      := $(BUILD)/$(MODULE).so
ROOT     := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
COMMON   := $(ROOT)/common
INSTALL_DIR ?= $(abspath $(ROOT)/../RustValuationProgram4SecuritiesCompany/CppModule)
UNAME_S  := $(shell uname -s)

ifeq ($(DEBUG),1)
  OPTFLAGS := -O0 -g
else
  OPTFLAGS := -O2
endif

# 공개 심볼은 상품의 공개 헤더({상품}_api.h)에 선언한 C 함수만 (나머지는 숨김)
CXXFLAGS += $(CXXSTD) $(OPTFLAGS) -Wall -Wextra -fPIC -fvisibility=hidden -fvisibility-inlines-hidden -I$(COMMON)

ifeq ($(UNAME_S),Darwin)
  ifneq ($(ARCH),)
    CXXFLAGS += -arch $(ARCH)
    LDFLAGS  += -arch $(ARCH)
  endif
  # install_name 을 @rpath 로 → 어느 경로에 두어도 dlopen 가능
  SHARED_LDFLAGS := -dynamiclib -install_name @rpath/$(MODULE).so
  TEST_LDLIBS :=
else
  SHARED_LDFLAGS := -shared -Wl,-soname,$(MODULE).so
  # 공유 라이브러리 안에 libstdc++ 정적 포함 → 배포 서버의 libstdc++ 버전 의존 완화
  SHARED_LDFLAGS += -static-libstdc++ -static-libgcc
  TEST_LDLIBS := -ldl
endif

OBJS      := $(SRCS:%.cpp=$(BUILD)/obj/%.o)
DEPS      := $(OBJS:.o=.d)
TEST_BIN  := $(BUILD)/test_$(MODULE)
RUN_BIN   := $(BUILD)/run_$(MODULE)

.PHONY: all test run install clean
all: $(LIB)

$(LIB): $(OBJS)
	$(CXX) $(LDFLAGS) $(SHARED_LDFLAGS) -o $@ $^
	@echo "built $@"

$(BUILD)/obj/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(TEST_BIN): $(TEST_SRCS) $(LIB)
	$(CXX) $(CXXSTD) $(OPTFLAGS) -Wall -Wextra -I. -I$(COMMON) $(LDFLAGS) -o $@ $(TEST_SRCS) $(TEST_LDLIBS)

test: $(TEST_BIN)
	./$(TEST_BIN) $(LIB)

$(RUN_BIN): $(RUN_SRCS) $(LIB)
	$(CXX) $(CXXSTD) $(OPTFLAGS) -Wall -Wextra -I. -I$(COMMON) $(LDFLAGS) -o $@ $(RUN_SRCS) $(TEST_LDLIBS)

run: $(RUN_BIN)
	@./$(RUN_BIN) $(LIB) $(ARGS)

install: $(LIB)
	@test -d "$(INSTALL_DIR)" || { echo "INSTALL_DIR 없음: $(INSTALL_DIR)"; exit 1; }
	@mkdir -p "$(INSTALL_DIR)/$(MODULE)"
	cp $(LIB) "$(INSTALL_DIR)/$(MODULE)/$(MODULE).so"
	@echo "installed $(INSTALL_DIR)/$(MODULE)/$(MODULE).so"

clean:
	rm -rf $(BUILD)

-include $(DEPS)
