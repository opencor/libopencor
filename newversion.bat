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

REM Current version from `VERSION.txt`.

SET VersionFile=%~dp0VERSION.txt

FOR /F "usebackq delims=" %%I IN ("%VersionFile%") DO SET OldVersion=%%I

FOR /F "tokens=1-3 delims=." %%A IN ("!OldVersion!") DO (
    SET OldMajorVersion=%%A
    SET OldMinorVersion=%%B
    SET OldPatchVersion=%%C
)

REM Determine the new version based on the current version and the current date.

FOR /F "usebackq delims=" %%I IN (`powershell -NoProfile -Command "[System.TimeZoneInfo]::ConvertTimeBySystemTimeZoneId([System.DateTime]::UtcNow, 'New Zealand Standard Time').ToString('yyyyMMdd')"`) DO SET Now=%%I

SET NewMajorVersion=!OldMajorVersion!
SET NewMinorVersion=!Now:~0,8!

IF !OldMinorVersion! LSS !NewMinorVersion! (
    SET NewPatchVersion=0
) ELSE (
    SET /A NewPatchVersion=!OldPatchVersion! + 1
)

SET NewVersion=!NewMajorVersion!.!NewMinorVersion!.!NewPatchVersion!

REM Update our version file.

ECHO !NewVersion! > "%VersionFile%"

REM Display the old and new versions.

ECHO Old version: !OldVersion!
ECHO New version: !NewVersion!
