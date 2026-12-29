@ECHO OFF

REM Copyright libOpenCOR contributors.
REM
REM Licensed under the Apache License, Version 2.0 (the "License");
REM you may not use this file except in compliance with the License.
REM You may obtain a copy of the License at
REM
REM     http://www.apache.org/licenses/LICENSE-2.0
REM
REM Unless required by applicable law or agreed to in writing, software
REM distributed under the License is distributed on an "AS IS" BASIS,
REM WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
REM See the License for the specific language governing permissions and
REM limitations under the License.

SETLOCAL ENABLEDELAYEDEXPANSION

IF "%1" == "all" (
    TITLE Cleaning all of libOpenCOR...
) ELSE (
    TITLE Cleaning libOpenCOR...
)

SET AppDir=%~dp0..\
SET OrigDir=!CD!

FOR /R "%AppDir%" %%d IN (.pytest_cache __pycache__ _skbuild build) DO (
    IF EXIST "%%d" RMDIR /S /Q "%%d"
)

IF "%1" == "all" (
    IF EXIST !AppDir!prebuilt (
        CD !AppDir!prebuilt

        FOR /D %%I IN (*.*) DO RMDIR /S /Q %%I
        FOR    %%I IN (*.*) DO IF NOT "%%I" == ".gitignore" DEL /Q "%%I"
    )
)

CD !OrigDir!
