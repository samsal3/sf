@echo off
setlocal
cd /D "%~dp0"

:: --- Usage ------------------------------------------------------------------
:: build            debug build of sf_main.exe and the shaders
:: build release    optimized build
:: build clean      delete the build outputs
::
:: Run from a "x64 Native Tools Command Prompt" with VULKAN_SDK set.

:: --- Unpack Arguments -------------------------------------------------------
for %%a in (%*) do set "%%a=1"
if not "%release%"=="1" set debug=1
if "%debug%"=="1"   echo [debug mode]
if "%release%"=="1" echo [release mode]

if "%clean%"=="1" (
	del /q sf_main.exe sf_main.pdb sf_main.ilk *.obj glsl\*.spv 2>nul
	echo [clean]
	exit /b 0
)

if "%VULKAN_SDK%"=="" echo [error] VULKAN_SDK is not set && exit /b 1

:: --- Compile/Link Line Definitions ------------------------------------------
set cl_common=  /nologo /FC /Z7 /D_CRT_SECURE_NO_WARNINGS /I. /Ivendor\stb /I"%VULKAN_SDK%\Include"
set cl_debug=   call cl /Od /DSF_VULKAN_ENABLE_VALIDATOIN_LAYERS %cl_common%
set cl_release= call cl /O2 /DNDEBUG %cl_common%
set cl_link=    /link /INCREMENTAL:NO /LIBPATH:"%VULKAN_SDK%\Lib" vulkan-1.lib user32.lib gdi32.lib
set glslang=    call "%VULKAN_SDK%\Bin\glslangValidator.exe"

:: --- Choose Compile Line ----------------------------------------------------
if "%debug%"=="1"   set compile=%cl_debug%
if "%release%"=="1" set compile=%cl_release%

:: --- Build Everything -------------------------------------------------------
%compile% /W0 /c vendor\stb\stb_image.c || exit /b 1
%compile% /W4 main.c sf.c sf_vulkan.c sf_win32.c stb_image.obj %cl_link% /out:sf_main.exe || exit /b 1
%glslang% -V glsl\triangle.vert -o glsl\triangle.vert.spv || exit /b 1
%glslang% -V glsl\triangle.frag -o glsl\triangle.frag.spv || exit /b 1
