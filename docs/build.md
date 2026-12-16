# Сборка и установка VHBitPtr

## Требования

- CMake 3.16 или выше
- Компилятор с поддержкой C++17 (GCC, Clang, MSVC)

## Сборка библиотеки и тестов

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Тесты включены по умолчанию (`BUILD_TESTS=ON`). Отключить их можно так:

```bash
cmake -S . -B build -DBUILD_TESTS=OFF
```

## Сборка с санитайзерами

Флаги ASan/UBSan доступны для GCC и Clang:

```bash
cmake -S . -B build-san -DENABLE_SANITIZERS=ON -DBUILD_TESTS=ON
cmake --build build-san
ctest --test-dir build-san --output-on-failure
```

## Установка

```bash
cmake --install build --prefix /path/to/install
```

Устанавливаются:

- статическая библиотека `libvhlib_bitptr.a`;
- заголовки `include/vhlibbitptr/VHBitPtr.hpp` и `include/vhlibbitptr/version_bitptr.h`;
- compatibility-заголовок `include/vhlibbitptr.hpp` для старого `#include <vhlibbitptr.hpp>`;
- CMake-пакет `lib/cmake/vhlibbitptr/vhlibbitptr-config.cmake`
  и `vhlibbitptr-config-version.cmake`;
- `LICENSE` и `README.md` в `share/doc/vhlibbitptr`.

## Подключение через CMake

```cmake
find_package(vhlibbitptr 0.1.0 CONFIG REQUIRED)
target_link_libraries(my_target PRIVATE vhlib_bitptr)
```

```cpp
#include <vhlibbitptr/VHBitPtr.hpp>

using namespace vhlib;
```

Пример конфигурации consumer-проекта:

```bash
cmake -S my_project -B my_project/build \
    -DCMAKE_PREFIX_PATH=/path/to/install
cmake --build my_project/build
```
