# CppModule 전체 빌드: Makefile 이 있는 하위 상품 폴더를 모두 빌드한다.
#   make          모든 상품 .so 빌드
#   make test     모든 상품 테스트
#   make install  모든 상품 .so 를 Rust 프로젝트 CppModule/{상품명}/{상품명}.so 로 복사
#   make clean
# 상품 하나만: make -C EuropeanOption

PRODUCTS := $(patsubst %/Makefile,%,$(wildcard */Makefile))

.PHONY: all test install clean $(PRODUCTS)
all: $(PRODUCTS)

$(PRODUCTS):
	$(MAKE) -C $@

test:
	@set -e; for p in $(PRODUCTS); do $(MAKE) -C $$p test; done

install:
	@set -e; for p in $(PRODUCTS); do $(MAKE) -C $$p install; done

clean:
	@for p in $(PRODUCTS); do $(MAKE) -C $$p clean; done
