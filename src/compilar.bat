@echo off
cd /d "%~dp0."
if exist "..\sce_v2.c" cd /d "%~dp0..\."

echo ========================================================
echo        COMPILADOR AUTOMATICO - MARIO SCE (SQLite)
echo ========================================================
echo.

where gcc >nul 2>&1
if %errorlevel% neq 0 (
    if exist "C:\msys64\ucrt64\bin\gcc.exe" (
        set "PATH=C:\msys64\ucrt64\bin;C:\msys64\usr\bin;%PATH%"
    ) else if exist "C:\msys64\mingw64\bin\gcc.exe" (
        set "PATH=C:\msys64\mingw64\bin;C:\msys64\usr\bin;%PATH%"
    ) else if exist "C:\MinGW\bin\gcc.exe" (
        set "PATH=C:\MinGW\bin;%PATH%"
    ) else (
        echo [ERRO] O compilador GCC nao foi encontrado no sistema.
        echo Por favor, instale o MinGW ou adicione o GCC ao PATH.
        echo.
        pause
        exit /b 1
    )
)

echo Compilador GCC detectado.
echo Compilando Mario SCE...
echo.

if exist "sqlite3.o" (
    gcc sce_v2.c db.c sqlite3.o -o sce_v2.exe -Wall -O2
) else (
    gcc sce_v2.c db.c sqlite3.c -o sce_v2.exe -Wall -O2
)

if %errorlevel% equ 0 (
    echo.
    echo ========================================================
    echo  [SUCESSO] Executavel gerado com sucesso: sce_v2.exe
    echo ========================================================
    echo.
    for /d %%D in (Scripts*) do (
        copy /y sce_v2.exe "%%~fD\sce_v2.exe" >nul
        echo Copia atualizada em: %%~nxD\sce_v2.exe
    )
) else (
    echo.
    echo [ERRO] Falha durante a compilacao.
    echo.
)

pause