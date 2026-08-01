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

echo [validate] Running render-order validation...
"%APP%" --validate-render
if errorlevel 1 (
    echo [validate] Render-order validation failed.
    popd
    exit /b 1
)

echo [validate] Running traversal validation...
"%APP%" --validate-traversal
if errorlevel 1 (
    echo [validate] Traversal validation failed.
    popd
    exit /b 1
)

echo [validate] All checks passed.
popd
exit /b 0
