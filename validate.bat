@echo off
setlocal

pushd "%~dp0"

set "MSBUILD=C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe"
set "APP=x64\Debug\SFML3.exe"

echo [validate] Building Debug x64...
"%MSBUILD%" SFML3.sln /p:Configuration=Debug /p:Platform=x64 /m /nologo
if errorlevel 1 (
    echo [validate] Build failed.
    popd
    exit /b 1
)

echo [validate] Running map validation...
"%APP%" --validate-map
if errorlevel 1 (
    echo [validate] Map validation failed.
    popd
    exit /b 1
)

echo [validate] Running runtime validation...
"%APP%" --validate-runtime
if errorlevel 1 (
    echo [validate] Runtime validation failed.
    popd
    exit /b 1
)

echo [validate] Running terrain sort validation...
"%APP%" --validate-terrain-sort
if errorlevel 1 (
    echo [validate] Terrain sort validation failed.
    popd
    exit /b 1
)

echo [validate] Running frame sort validation...
"%APP%" --validate-frame-sort
if errorlevel 1 (
    echo [validate] Frame sort validation failed.
    popd
    exit /b 1
)

echo [validate] All checks passed.
popd
exit /b 0
