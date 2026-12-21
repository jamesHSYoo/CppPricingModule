# EuropeanOption 테스트 방법

`EuropeanOption.cpp`에 로직을 작성한 뒤, 제대로 동작하는지 VS Code에서 확인하는 방법입니다.

> **1~7번은 Mac 기준입니다.** Windows에서는 [8. Windows에서 테스트하기](#8-windows에서-테스트하기)를 먼저 보세요.
> 파일 구조, 그림, 결과 읽기, 테스트 추가 방법은 Mac과 Windows가 같습니다.

## 빠른 요약

1. `EuropeanOption.cpp`에서 멈추고 싶은 줄에 중단점을 찍는다.
2. **`test_EuropeanOption.cpp`를 연다.** (이 파일이 열려 있는 상태에서 실행해야 함)
3. 오른쪽 위 ▶ 옆의 `∨` → **C/C++ 파일 디버그** → `clang++`를 고른다.
4. 터미널에서 `[성공]` / `[실패]`를 확인한다.

![작업 순서](images/02_workflow.svg)

## 1. 파일 구조

```text
EuropeanOptionSoVersion/
├── EuropeanOption.cpp            내가 로직을 작성하는 파일
└── test/
    ├── README.md                 이 문서
    ├── images/                   이 문서의 그림
    └── test_EuropeanOption.cpp   테스트 파일
```

![파일 구조](images/01_structure.svg)

테스트 파일이 `#include "../EuropeanOption.cpp"`로 원본을 통째로 가져옵니다. 그래서

- 테스트할 때 `.so`를 미리 빌드할 필요가 없습니다.
- `EuropeanOption.cpp`를 고친 뒤 테스트를 다시 실행하면 바로 반영됩니다.
- **두 파일을 함께 컴파일하면 안 됩니다.** 같은 함수가 두 번 정의되어 에러가 납니다.

## 2. VS Code에서 디버깅하기

준비물은 VS Code 확장 **C/C++** (Microsoft)입니다.

아래는 이해를 돕기 위한 그림이며, 실제 화면과 배치가 조금 다를 수 있습니다.

![VS Code 화면](images/03_vscode.svg)

### 2-1. 중단점 찍기

`EuropeanOption.cpp`를 열고 줄 번호 왼쪽을 클릭하면 빨간 점이 생깁니다. 실행 중 이 줄에서 멈춥니다. 다시 클릭하면 없어집니다.

### 2-2. 실행하기

1. `test_EuropeanOption.cpp` 탭을 클릭합니다.
2. 오른쪽 위 ▶ 옆의 `∨`를 누르고 고릅니다.
   - **C/C++ 파일 디버그**: 중단점에서 멈춤
   - **C/C++ 파일 실행**: 멈추지 않고 결과만 확인
3. 컴파일러를 물어보면 `clang++`를 고릅니다. (`clang`이 아니라 `++`가 붙은 것)

### 2-3. 멈춘 뒤에 쓰는 키

| 키 | 동작 | 언제 쓰나 |
|---|---|---|
| `F5` | 계속 | 다음 중단점까지 진행 |
| `F10` | 한 줄 실행 | 함수 안으로 들어가지 않고 다음 줄로 |
| `F11` | 함수 안으로 | 호출하는 함수의 내부를 볼 때 |
| `Shift+F11` | 함수 밖으로 | 지금 함수를 끝내고 나갈 때 |
| `Shift+F5` | 중지 | 디버깅을 끝낼 때 |
| `F9` | 중단점 켜기/끄기 | 커서가 있는 줄에 적용 |

Mac에서 F키가 밝기나 음량을 조절하면 `fn`을 함께 누르세요.

### 2-4. 배열 값 보기

`tenors`와 `riskfreeRates`는 포인터라서 변수 창에는 첫 번째 값만 보입니다. 나머지는 **조사식** 창에서 `+`를 누르고 하나씩 입력해 확인합니다.

```text
riskfreeRates[0]
riskfreeRates[1]
```

## 3. 터미널에서 실행하기 (Mac)

VS Code 버튼 대신 명령어로도 실행할 수 있습니다.

```bash
cd /Users/hsyoo/Desktop/ClaudeProject/CppModule/EuropeanOptionSoVersion/test
clang++ -std=c++17 -g -O0 test_EuropeanOption.cpp -o test_EuropeanOption && ./test_EuropeanOption
```

`-g`는 디버깅 정보를 넣는 옵션이고, `-O0`는 최적화를 꺼서 코드 순서대로 멈추게 하는 옵션입니다.

## 4. 결과 읽기

로직을 작성하기 전에는 이렇게 나옵니다.

```text
       가격: nan
[실패] 결과가 유한한 숫자
[성공] 입력 배열이 바뀌지 않음
실패한 테스트 있음 (실패 1개)
```

`EuropeanOptionPricer`가 임시값 `NAN`을 돌려주고 있으므로 **첫 번째 실패는 정상**입니다.

| 테스트 | 실패하면 의심할 것 |
|---|---|
| 결과가 유한한 숫자 | 0으로 나누기, 음수의 `log`나 `sqrt`, 아직 `return NAN`인 상태 |
| 입력 배열이 바뀌지 않음 | 함수 안에서 `tenors[i] = ...`처럼 입력을 덮어씀 |
| 알고 있는 가격과 일치 (직접 추가) | 계산식 오류, 입력값 단위 오류(5%를 `0.05`가 아닌 `5`로 넣는 등) |

앞의 두 테스트가 성공해도 **가격이 맞다는 뜻은 아닙니다.** 가격은 5번처럼 정답과 비교해야 확인됩니다.

## 5. 정답과 비교하는 테스트 켜기

책의 예제처럼 정답을 아는 값이 있을 때 사용합니다.

1. `test_known_price` 함수의 주석을 풀고 `기대값` 자리에 정답을 넣습니다.

   ```cpp
   static void test_known_price()
   {
       std::vector<double> tenors = TENORS, rates = RATES;
       check_near(run_pricer(tenors, rates), 10.1234, 1e-4, "알고 있는 가격과 일치");
   }
   ```

   `10.1234`는 자리를 보여 주는 예시입니다. `1e-4`는 허용 오차로, 차이가 0.0001 이하이면 성공입니다.

2. `main` 안의 `// test_known_price();`도 주석을 풉니다. 이것을 빠뜨리면 테스트가 실행되지 않습니다.

입력값은 파일 위쪽의 `VALUATION_DATE`, `TENORS`, `RATES`에서 바꿉니다. 지금 값은 임의로 넣은 예시입니다. `TENORS`와 `RATES`는 개수가 같아야 합니다.

## 6. 새 테스트 추가하기

1. `main` 위에 함수를 만듭니다.

   ```cpp
   static void test_price_is_not_negative()
   {
       std::vector<double> tenors = TENORS, rates = RATES;
       check(run_pricer(tenors, rates) >= 0.0, "가격이 음수가 아님");
   }
   ```

2. `main`에서 호출합니다.

   ```cpp
   test_price_is_not_negative();
   ```

| 확인 함수 | 용도 |
|---|---|
| `check(조건, "이름")` | 조건이 참이면 성공 |
| `check_near(결과, 기대값, 허용오차, "이름")` | 두 숫자가 충분히 가까우면 성공 |

소수는 아주 작은 오차가 생기므로 `==` 대신 `check_near`로 비교하세요.

**`EuropeanOptionPricer`의 인자를 바꿨다면** 테스트 파일의 `run_pricer` 안에 있는 호출도 똑같이 고쳐야 합니다.

## 7. 문제가 생겼을 때 (Mac)

| 증상 | 원인과 해결 |
|---|---|
| `Undefined symbols ... "_main"` | `EuropeanOption.cpp`를 연 채로 실행함 → `test_EuropeanOption.cpp`를 열고 실행 |
| `duplicate symbol` | 두 `.cpp`를 함께 컴파일함 → 테스트 파일 하나만 컴파일 |
| `Undefined symbols ... "std::..."` | 컴파일러로 `clang`을 고름 → `clang++` 선택 |
| `no matching function for call` | 함수 인자를 바꿈 → `run_pricer`의 호출도 수정 |
| 중단점에서 멈추지 않음 | '실행'이 아니라 '디버그'로 시작했는지 확인. 터미널에서 빌드했다면 `-g`가 있는지 확인 |
| 고친 내용이 반영되지 않음 | 파일을 저장(`Cmd+S`)하고 다시 실행 |

빌드하면 `test` 폴더에 `test_EuropeanOption` 실행 파일과 `test_EuropeanOption.dSYM` 폴더가 생길 수 있습니다. 지워도 되고, 다음 빌드 때 다시 만들어집니다.

## 8. Windows에서 테스트하기

테스트 코드는 고칠 필요가 없습니다. 컴파일러 설치와 명령어만 다릅니다.

### 8-1. Mac과 다른 점

| 항목 | Mac | Windows |
|---|---|---|
| 컴파일러 | `clang++` | `g++` (MSYS2로 설치) |
| 디버거 | `lldb` | `gdb` (MSYS2로 설치) |
| 만들어지는 파일 | `test_EuropeanOption` | `test_EuropeanOption.exe` |
| 저장 | `Cmd+S` | `Ctrl+S` |
| 문서 미리보기 | `Cmd+Shift+V` | `Ctrl+Shift+V` |
| 디버깅 키 (`F5`, `F9`, `F10`, `F11`) | 같음 | 같음 |

### 8-2. 처음 한 번만 하는 준비

1. VS Code에 확장 **C/C++** (Microsoft)를 설치합니다.
2. [MSYS2](https://www.msys2.org)를 설치합니다.
3. 시작 메뉴에서 **MSYS2 UCRT64**를 열고 컴파일러와 디버거를 설치합니다.

   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-gdb
   ```

4. Windows 검색에서 **환경 변수**를 찾아 열고, 사용자 변수 `Path`에 아래 경로를 추가합니다. (MSYS2를 기본 위치에 설치한 경우)

   ```text
   C:\msys64\ucrt64\bin
   ```

5. VS Code를 완전히 껐다 켠 뒤, VS Code 터미널에서 버전이 나오는지 확인합니다.

   ```powershell
   g++ --version
   gdb --version
   ```

### 8-3. VS Code에서 디버깅하기

[2번](#2-vs-code에서-디버깅하기)과 순서가 같고, 컴파일러만 다르게 고릅니다.

1. `EuropeanOption.cpp`에 중단점을 찍습니다.
2. `test_EuropeanOption.cpp`를 엽니다.
3. 오른쪽 위 ▶ 옆의 `∨` → **C/C++ 파일 디버그**를 누릅니다.
4. 목록에서 **`g++.exe`** 를 고릅니다. (`gcc.exe`나 `cl.exe`가 아님)

### 8-4. 터미널에서 실행하기

VS Code에서 `test` 폴더를 오른쪽 클릭하고 **통합 터미널에서 열기**를 누른 뒤, 한 줄씩 실행합니다.

```powershell
chcp 65001
g++ -std=c++17 -g -O0 test_EuropeanOption.cpp -o test_EuropeanOption.exe
.\test_EuropeanOption.exe
```

`chcp 65001`은 한글이 깨지지 않게 하는 명령으로, 터미널을 새로 열 때마다 한 번 실행합니다.

### 8-5. 문제가 생겼을 때 (Windows)

| 증상 | 원인과 해결 |
|---|---|
| `g++`를 찾을 수 없다고 나옴 | `Path`에 `C:\msys64\ucrt64\bin`이 있는지 확인하고 VS Code를 다시 시작 |
| 목록에 `g++.exe`가 없음 | 위와 같음 |
| `undefined reference to 'WinMain'` | `EuropeanOption.cpp`를 연 채로 실행함 → `test_EuropeanOption.cpp`를 열고 실행 |
| `multiple definition of 'EuropeanOptionPricer'` | 두 `.cpp`를 함께 컴파일함 → 테스트 파일 하나만 컴파일 |
| `undefined reference to 'std::...'` | 컴파일러로 `gcc.exe`를 고름 → `g++.exe` 선택 |
| `cl.exe`에서 `__attribute__` 관련 에러 | Visual Studio 컴파일러는 현재 소스를 빌드하지 못함 → `g++.exe` 선택 |
| `Permission denied` | 이전 테스트가 아직 실행 중임 → `Shift+F5`로 중지한 뒤 다시 빌드 |
| 한글이 깨짐 | 터미널에서 `chcp 65001` 실행 |
| 중단점에서 멈추지 않거나 디버거가 시작되지 않음 | 폴더 경로에 한글이나 공백이 있으면 `C:\work`처럼 영문 경로로 옮겨서 시도 |

Mac에서 만든 실행 파일과 `.so`는 Windows에서 쓸 수 없습니다. 소스 파일만 옮겨서 Windows에서 다시 빌드하세요.
