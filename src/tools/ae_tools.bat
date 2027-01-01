@ECHO OFF
TITLE AscEmu Installation Tool
COLOR 0A

:menu
CLS
ECHO.
ECHO        .####.   #### .####. ##### ##   ## ##  ##
ECHO        ##  ## ##.    ##  ## ##    ### ### ##  ##
ECHO        ###### '####  ##     ####  ## # ## ##  ##
ECHO        ##  ##    '## ##  ## ##    ##   ## ##  ##
ECHO        ##  ## .org#  '####' ##### ##   ##  ####
ECHO                     A never ending place to work.
ECHO.
ECHO    1 - Import Maps.
ECHO    2 - Import Vmaps.
ECHO    3 - Import Mmaps.
ECHO    A - Import everything.
ECHO.
ECHO    X - Exit this tool
ECHO.
SET /p v= Enter a char:
IF %v%==* GOTO error
IF %v%==1 GOTO import_maps
IF %v%==2 GOTO import_vmaps
IF %v%==3 GOTO import_mmaps
IF /I %v%==a GOTO import_all
IF %v%==x GOTO exit
IF %v%==X GOTO exit
IF %v%=="" GOTO exit
GOTO error

:import_maps
map_extractor.exe
pause
GOTO menu

:import_vmaps
@echo off
vmap_extractor.exe
vmap_assembler.exe
pause
GOTO menu

:import_mmaps
mmaps_generator.exe
pause
GOTO menu

:import_all
map_extractor.exe < NUL
IF ERRORLEVEL 1 GOTO failed
vmap_extractor.exe
IF ERRORLEVEL 1 GOTO failed
vmap_assembler.exe
IF ERRORLEVEL 1 GOTO failed
mmaps_generator.exe --silent
pause
GOTO menu

:failed
ECHO The last step failed, the steps after it were not started.
pause
GOTO menu

:error
ECHO Please enter a correct character.
ECHO.
GOTO menu
pause

:exit
