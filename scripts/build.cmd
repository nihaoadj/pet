@echo off
setlocal
pushd "%~dp0.."
if not exist build mkdir build
if not exist dist mkdir dist
if /i "%~1"=="preview" for %%f in (ffmpeg.exe) do set "FFMPEG=%%~$PATH:f"
if /i "%~2"=="preview" for %%f in (ffmpeg.exe) do set "FFMPEG=%%~$PATH:f"
if "%VSCMD_ARG_TGT_ARCH%"=="x64" goto ready
for /f "tokens=2 delims=:" %%c in ('chcp') do set "OLDCP=%%c"
chcp 65001 >nul
for /f "usebackq delims=" %%v in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -utf8 -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%v"
chcp %OLDCP% >nul
if not defined VSROOT (
  echo Visual Studio C++ Build Tools and Windows SDK are required.
  goto fail
)
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul || goto fail
:ready
set "FLAGS=/nologo /std:c++17 /EHsc /O2 /MT /W4 /utf-8 /DUNICODE /D_UNICODE /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /Fobuild\"
if /i "%~1"=="garden" goto garden
cl %FLAGS% src\drawing.cpp tools\artwork.cpp /Febuild\artwork.exe gdiplus.lib ole32.lib || goto fail
build\artwork.exe || goto fail
rc /nologo /fobuild\app.res resources\app.rc || goto fail
if /i "%~1"=="art" goto done
if /i "%~1"=="preview" goto preview
cl %FLAGS% tests\pet_tests.cpp build\drawing.obj /Febuild\pet_tests.exe gdiplus.lib || goto fail
build\pet_tests.exe || goto fail
cl %FLAGS% src\main.cpp build\drawing.obj build\app.res /Febuild\DanXiaoHei.exe gdiplus.lib gdi32.lib user32.lib ole32.lib shell32.lib uuid.lib /link /SUBSYSTEM:WINDOWS /MANIFEST:NO || goto fail
if /i not "%~1"=="stage" copy /y build\DanXiaoHei.exe dist\DanXiaoHei.exe >nul || goto fail
goto done
:preview
cl %FLAGS% tools\preview.cpp build\drawing.obj /Febuild\preview.exe gdiplus.lib || goto fail
if not defined FFMPEG goto fail
build\preview.exe | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 640x340 -r 25 -i - -filter_complex "split[a][b];[a]palettegen=stats_mode=diff[p];[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle" -loop 0 build\preview.gif || goto fail
goto done
:garden
set "GARDEN_OBJS=build\painter.obj build\model.obj build\pixel.obj"
set "GARDEN_LIBS=gdiplus.lib gdi32.lib user32.lib ole32.lib shell32.lib uuid.lib comdlg32.lib"
cl %FLAGS% src\garden\painter.cpp src\garden\model.cpp src\garden\pixel.cpp tools\garden_preview.cpp /Febuild\garden_preview.exe gdiplus.lib ole32.lib || goto fail
build\garden_preview.exe pixel || goto fail
build\garden_preview.exe idol || goto fail
build\garden_preview.exe nymph || goto fail
build\garden_preview.exe kitty || goto fail
build\garden_preview.exe wilis || goto fail
build\garden_preview.exe chuqing || goto fail
build\garden_preview.exe tulip || goto fail
build\garden_preview.exe leo || goto fail
cl %FLAGS% tools\garden_family.cpp %GARDEN_OBJS% /Febuild\garden_family.exe gdiplus.lib ole32.lib || goto fail
build\garden_family.exe || goto fail
if /i "%~2"=="family" (
  for %%f in (ffmpeg.exe) do set "FFMPEG=%%~$PATH:f"
  goto family
)
cl %FLAGS% tools\garden_feeding.cpp %GARDEN_OBJS% /Febuild\garden_feeding.exe %GARDEN_LIBS% || goto fail
build\garden_feeding.exe || goto fail
build\garden_feeding.exe snacks || goto fail
build\garden_feeding.exe cakes || goto fail
cl %FLAGS% tools\garden_study.cpp %GARDEN_OBJS% /Febuild\garden_study.exe %GARDEN_LIBS% || goto fail
build\garden_study.exe || goto fail
if /i "%~2"=="play" (
  for %%f in (ffmpeg.exe) do set "FFMPEG=%%~$PATH:f"
  goto play
)
if /i "%~2"=="study" (
  for %%f in (ffmpeg.exe) do set "FFMPEG=%%~$PATH:f"
  goto study
)
if /i "%~2"=="art" goto done
build\garden_family.exe check || goto fail
if /i "%~2"=="preview" (
  if not defined FFMPEG goto fail
  call :family_movie || goto fail
  build\garden_preview.exe leo reel | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 960x600 -r 30 -i - -an -c:v libx264 -threads 4 -preset fast -crf 14 -pix_fmt yuv420p -movflags +faststart build\gardener-leo.mp4 || goto fail
  cl %FLAGS% tools\garden_touch.cpp %GARDEN_OBJS% /Febuild\garden_touch.exe %GARDEN_LIBS% || goto fail
  build\garden_touch.exe poses || goto fail
  build\garden_touch.exe demo || goto fail
  build\garden_touch.exe guide || goto fail
  build\garden_touch.exe guide-reel | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 960x392 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 13 -pix_fmt yuv420p -movflags +faststart build\gardener-guide.mp4 || goto fail
  build\garden_touch.exe reel | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 960x504 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 13 -pix_fmt yuv420p -movflags +faststart build\gardener-touch.mp4 || goto fail
  build\garden_feeding.exe reel | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 800x800 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 15 -pix_fmt yuv420p -movflags +faststart build\gardener-feeding.mp4 || goto fail
  build\garden_feeding.exe sharing | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 768x432 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 14 -pix_fmt yuv420p -movflags +faststart build\gardener-serving.mp4 || goto fail
  build\garden_feeding.exe cake-reel | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 768x432 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 14 -pix_fmt yuv420p -movflags +faststart build\gardener-cakes.mp4 || goto fail
  build\garden_preview.exe pixel reel | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 1320x432 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 13 -pix_fmt yuv420p -movflags +faststart build\gardener-pixel.mp4 || goto fail
  build\garden_preview.exe idol reel | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 1320x432 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 13 -pix_fmt yuv420p -movflags +faststart build\gardener-idol.mp4 || goto fail
  for %%a in (entry bloom) do (
    build\garden_preview.exe idol %%a | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 600x600 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 13 -pix_fmt yuv420p -movflags +faststart build\gardener-idol-%%a.mp4 || goto fail
  )
  build\garden_preview.exe idol turn | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 600x600 -r 60 -i - -vf "crop=320:240:140:0,scale=640:480:flags=neighbor" -an -c:v libx264 -threads 4 -preset fast -crf 13 -pix_fmt yuv420p -movflags +faststart build\gardener-idol-turn.mp4 || goto fail
  build\garden_preview.exe nymph reel | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 1320x432 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 13 -pix_fmt yuv420p -movflags +faststart build\gardener-nymph.mp4 || goto fail
  for %%s in (entry swing ward) do (
    build\garden_preview.exe nymph %%s | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 600x600 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 14 -pix_fmt yuv420p -movflags +faststart build\gardener-nymph-%%s.mp4 || goto fail
  )
  build\garden_preview.exe kitty entry | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 600x600 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 14 -pix_fmt yuv420p -movflags +faststart build\gardener-kitty.mp4 || goto fail
  build\garden_preview.exe kitty turn | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 600x600 -r 60 -i - -ss 5.1 -i build\gardener-kitty.mp4 -filter_complex "[1:v]crop=304:250:148:0[l];[0:v]crop=304:250:148:0[r];[l][r]hstack=shortest=1,scale=1216:500:flags=neighbor" -an -c:v libx264 -threads 4 -preset fast -crf 15 -pix_fmt yuv420p -movflags +faststart build\gardener-kitty-turn.mp4 || goto fail
  build\garden_preview.exe wilis entry | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 600x600 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 14 -pix_fmt yuv420p -movflags +faststart build\gardener-wilis.mp4 || goto fail
  rem Native close-up of the turn and facial motion.
  build\garden_preview.exe tulip turn | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 840x680 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 13 -pix_fmt yuv420p -movflags +faststart build\gardener-tulip-turn.mp4 || goto fail
  build\garden_preview.exe tulip wings | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 840x680 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 13 -pix_fmt yuv420p -movflags +faststart build\gardener-tulip-wings.mp4 || goto fail
  build\garden_preview.exe tulip entry | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 600x600 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 14 -pix_fmt yuv420p -movflags +faststart build\gardener-tulip-entry.mp4 || goto fail
  for %%s in (entry breeze chase) do (
    build\garden_preview.exe chuqing %%s | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 600x600 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 14 -pix_fmt yuv420p -movflags +faststart build\gardener-chuqing-%%s.mp4 || goto fail
  )
  goto done
)
rc /nologo /fobuild\garden.res resources\garden.rc || goto fail
cl %FLAGS% tools\garden_interaction.cpp %GARDEN_OBJS% build\garden.res /Febuild\garden_interaction.exe %GARDEN_LIBS% /link /SUBSYSTEM:CONSOLE || goto fail
build\garden_interaction.exe || goto fail
cl %FLAGS% tests\garden_startup_tests.cpp /Febuild\garden_startup_tests.exe ole32.lib shell32.lib uuid.lib || goto fail
build\garden_startup_tests.exe || goto fail
cl %FLAGS% tests\garden_roster_tests.cpp /Febuild\garden_roster_tests.exe user32.lib || goto fail
build\garden_roster_tests.exe || goto fail
cl %FLAGS% tests\garden_tests.cpp %GARDEN_OBJS% /Febuild\garden_tests.exe gdiplus.lib || goto fail
build\garden_tests.exe || goto fail
for %%t in (menu companion archive company dispatch play tray journal study dialogue update) do (
  cl %FLAGS% tests\garden_%%t_tests.cpp /Febuild\garden_%%t_tests.exe %GARDEN_LIBS% || goto fail
  build\garden_%%t_tests.exe || goto fail
)
cl %FLAGS% tests\garden_touch_tests.cpp %GARDEN_OBJS% /Febuild\garden_touch_tests.exe %GARDEN_LIBS% || goto fail
build\garden_touch_tests.exe || goto fail
cl %FLAGS% tests\garden_feeding_tests.cpp %GARDEN_OBJS% /Febuild\garden_feeding_tests.exe %GARDEN_LIBS% || goto fail
build\garden_feeding_tests.exe || goto fail
cl %FLAGS% tests\garden_desktop_tests.cpp %GARDEN_OBJS% build\garden.res /Febuild\garden_desktop_tests.exe %GARDEN_LIBS% /link /SUBSYSTEM:CONSOLE || goto fail
cl %FLAGS% src\garden\garden_main.cpp %GARDEN_OBJS% build\garden.res /Febuild\Gardener.exe %GARDEN_LIBS% /link /SUBSYSTEM:WINDOWS /MANIFEST:NO || goto fail
if /i not "%~2"=="stage" copy /y build\Gardener.exe dist\Gardener.exe >nul || goto fail
goto done
:family
build\garden_family.exe check || goto fail
call :family_movie || goto fail
goto done
:family_movie
if not defined FFMPEG exit /b 1
build\garden_family.exe approach | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 944x424 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 14 -pix_fmt yuv420p -movflags +faststart build\gardener-hug-approach.mp4 || exit /b 1
build\garden_family.exe approach right | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 944x424 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 14 -pix_fmt yuv420p -movflags +faststart build\gardener-hug-right.mp4 || exit /b 1
build\garden_family.exe movie | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 608x608 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 14 -pix_fmt yuv420p -movflags +faststart build\gardener-hug.mp4 || exit /b 1
exit /b 0
:play
if not defined FFMPEG goto fail
rc /nologo /fobuild\garden.res resources\garden.rc || goto fail
cl %FLAGS% tools\garden_play.cpp %GARDEN_OBJS% build\garden.res /Febuild\garden_play.exe %GARDEN_LIBS% /link /SUBSYSTEM:CONSOLE || goto fail
build\garden_play.exe || goto fail
build\garden_play.exe movie | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 960x504 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 14 -pix_fmt yuv420p -movflags +faststart build\gardener-play.mp4 || goto fail
cl %FLAGS% tools\garden_gait.cpp %GARDEN_OBJS% build\garden.res /Febuild\garden_gait.exe %GARDEN_LIBS% /link /SUBSYSTEM:CONSOLE || goto fail
build\garden_gait.exe || goto fail
build\garden_gait.exe movie | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 944x292 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 14 -pix_fmt yuv420p -movflags +faststart build\gardener-gait.mp4 || goto fail
goto done
:study
if not defined FFMPEG goto fail
build\garden_study.exe diary | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 720x520 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 15 -pix_fmt yuv420p -movflags +faststart build\gardener-journal.mp4 || goto fail
build\garden_study.exe easel | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 420x540 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 15 -pix_fmt yuv420p -movflags +faststart build\gardener-easel.mp4 || goto fail
build\garden_study.exe reel | "%FFMPEG%" -v error -y -f rawvideo -pix_fmt bgra -s 720x440 -r 60 -i - -an -c:v libx264 -threads 4 -preset fast -crf 15 -pix_fmt yuv420p -movflags +faststart build\gardener-study.mp4 || goto fail
:done
popd
exit /b 0
:fail
popd
exit /b 1

