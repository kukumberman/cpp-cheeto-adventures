@echo off

:: HOW TO USE
:: injector.exe "process.exe" "path to dll"

:: absolute path
injector.exe "sandbox.exe" "D:/folder/cheeto.dll"

:: relative path
::injector.exe "sandbox.exe" "./cheeto.dll"

:: does not exist
::injector.exe "sandbox.exe" "./cheeto_2.dll"

@pause
