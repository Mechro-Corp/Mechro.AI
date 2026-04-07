# Mechro x McElroy — Windows Build Guide (MSVC)

## Prerequisites

Install these in order:

### 1. Visual Studio 2022 (Community is free)
https://visualstudio.microsoft.com/vs/community/
- Select: "Desktop development with C++"

### 2. vcpkg (Windows package manager for C++)
```powershell
git clone https://github.com/microsoft/vcpkg.git C:\vcpkg
cd C:\vcpkg
.\bootstrap-vcpkg.bat
.\vcpkg integrate install
```

### 3. Install dependencies via vcpkg
```powershell
cd C:\vcpkg
.\vcpkg install curl:x64-windows
.\vcpkg install nlohmann-json:x64-windows
.\vcpkg install openssl:x64-windows
.\vcpkg install asio:x64-windows
.\vcpkg install boost-system:x64-windows
```

### 4. Crow (header-only — no install needed)
```powershell
git clone --depth=1 --branch v1.0+5 https://github.com/CrowCpp/Crow.git C:\crow-src
```

---

## Build

### Option A — CMake (recommended)

Create `CMakeLists.txt` in the `mechro\` folder:

```cmake
cmake_minimum_required(VERSION 3.20)
project(mechro_server)
set(CMAKE_CXX_STANDARD 17)

find_package(CURL REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(OpenSSL REQUIRED)

include_directories(
    C:/crow-src/include
    ${CURL_INCLUDE_DIRS}
)

add_executable(mechro_server main.cpp)

target_compile_definitions(mechro_server PRIVATE CROW_ENABLE_SSL)

target_link_libraries(mechro_server
    ${CURL_LIBRARIES}
    OpenSSL::SSL
    OpenSSL::Crypto
    nlohmann_json::nlohmann_json
    ws2_32
    mswsock
)
```

Then build:
```powershell
cd mechro\
cmake -B build -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake -A x64
cmake --build build --config Release
```

Binary: `build\Release\mechro_server.exe`

### Option B — Direct MSVC (cl.exe)

Open "Developer Command Prompt for VS 2022":
```bat
set VCPKG=C:\vcpkg\installed\x64-windows

cl.exe /std:c++17 /EHsc /O2 ^
  /I "C:\crow-src\include" ^
  /I "%VCPKG%\include" ^
  /DCROW_ENABLE_SSL ^
  main.cpp ^
  /link /LIBPATH:"%VCPKG%\lib" ^
  libcurl.lib libssl.lib libcrypto.lib ws2_32.lib mswsock.lib ^
  /OUT:mechro_server.exe
```

---

## Run

```powershell
set ANTHROPIC_API_KEY=sk-ant-YOUR-KEY-HERE
.\mechro_server.exe

# Custom port:
set PORT=3000
.\mechro_server.exe
```

Server starts on port 8080 (or $PORT).

---

## Firewall (if testing from another machine on same network)

```powershell
# Allow inbound on port 8080
netsh advfirewall firewall add rule name="Mechro API" dir=in action=allow protocol=TCP localport=8080
```

---

## Quick test (PowerShell)

```powershell
# Health check
Invoke-RestMethod http://localhost:8080/api/health

# Submit a case
$body = @{
    machine = "TracStar 500"
    serial = "TS500-2847"
    phase = "cooling"
    description = "Pressure drops during cooling hold — joint failing inspection on 12-inch HDPE"
    technician = "Field Tech 1"
    pipe_size = "12 inch"
    location = "Tulsa, OK"
} | ConvertTo-Json

$case = Invoke-RestMethod -Method POST http://localhost:8080/api/cases `
    -ContentType "application/json" -Body $body

$caseId = $case.case.id
Write-Host "Case ID: $caseId"

# Run AI diagnosis
$diag = Invoke-RestMethod -Method POST http://localhost:8080/api/diagnose `
    -ContentType "application/json" `
    -Body (@{ case_id = $caseId } | ConvertTo-Json)

$diag.diagnosis | ConvertTo-Json -Depth 5

# View dashboard
Invoke-RestMethod http://localhost:8080/api/dashboard
```

---

## DLL distribution (if deploying to another Windows machine)

Copy these DLLs alongside `mechro_server.exe`:
```
C:\vcpkg\installed\x64-windows\bin\libcurl.dll
C:\vcpkg\installed\x64-windows\bin\libssl-3-x64.dll
C:\vcpkg\installed\x64-windows\bin\libcrypto-3-x64.dll
```
