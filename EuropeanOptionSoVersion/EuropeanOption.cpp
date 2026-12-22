// [빌드 명령어] 이 파일이 있는 폴더(EuropeanOptionSoVersion)에서 실행
//
// *.cpp 는 이 폴더의 .cpp 파일 전부를 뜻한다. .cpp 를 새로 만들어도 명령어는 그대로 쓴다.
// .h 는 #include 로 들어가므로 명령어에 적지 않는다.
//
// ■ Mac 에서 빌드할 때 (터미널)
//   1) .so (Mac 용)
//      clang++ -std=c++17 -O2 -shared -fPIC *.cpp -o EuropeanOption.so
//
//   2) .dll (Windows 64비트용, 최초 1회 설치: brew install mingw-w64)
//      x86_64-w64-mingw32-g++ -std=c++17 -O2 -shared -static *.cpp -o EuropeanOption.dll
//
// ■ Windows 에서 빌드할 때 (MSYS2 의 "UCRT64" 터미널, 최초 1회 설치: pacman -S mingw-w64-ucrt-x86_64-gcc)
//   1) .dll (Windows 64비트용)
//      g++ -std=c++17 -O2 -shared -static *.cpp -o EuropeanOption.dll
//
//   2) .so : Windows 에서는 쓰지 않는다. Mac 용 .so 는 Mac 에서 빌드한다.
//
// [파일을 나눠 쓰는 방법] 예: 할인계수 계산을 Discount.h / Discount.cpp 로 분리
//   1) 이 폴더에 Discount.h (선언) 와 Discount.cpp (구현) 를 만든다.
//   2) 이 파일에서 #include "Discount.h" 한다. (.cpp 를 #include 하지 않는다)
//   3) 위 빌드 명령어를 그대로 실행한다.

#include "EuropeanOption.h"

#include <cmath>

// extern "C": 함수 이름이 바뀌지 않아 외부에서 "EuropeanOptionPricer" 로 찾을 수 있다.
extern "C" __attribute__((visibility("default")))
double EuropeanOptionPricer(int valuationDate, double *tenors, double *riskfreeRates, int n_riskfreerates)
{
    // TODO: 내부 로직 작성

    return NAN; // 구현 전 임시 반환값
}
