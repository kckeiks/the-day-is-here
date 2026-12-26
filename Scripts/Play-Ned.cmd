@echo off
setlocal
set "Editor=F:\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%Editor%" (
    echo Unreal Engine 5.9 was not found at %Editor%.
    pause
    exit /b 1
)
pushd "%~dp0.."
start "" "%Editor%" "%CD%\TheDayIsHere.uproject" -game -NoSteam -windowed -ResX=1280 -ResY=720 -NoSplash -DDC=(InstalledEnginePak,ZenLocal,Local) -LocalDataCachePath="%CD%\DerivedDataCache\Ned" -abslog="%CD%\Saved\Logs\PlayNed.log"
popd
