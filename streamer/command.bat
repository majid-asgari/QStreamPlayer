@echo off
where py >nul 2>nul
if not errorlevel 1 goto use_py
where python >nul 2>nul
if not errorlevel 1 goto use_python
echo Error: Python 3 is required to run this script. 1>&2
exit /b 127

:use_py
py -3 "%~dp0command.py" %*
exit /b %errorlevel%

:use_python
python "%~dp0command.py" %*
exit /b %errorlevel%
