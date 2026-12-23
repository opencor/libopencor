# Copyright libOpenCOR contributors.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

file(GLOB_RECURSE CMAKE_FILE "@CMAKE_PROJECT_NAME@Targets.cmake")
file(READ ${CMAKE_FILE} FILE_CONTENTS)

# By default, the INTERFACE_LINK_LIBRARIES entry lists all of libOpenCOR's dependencies, but we don't need them since we
# embed them in our static version of libOpenCOR. However, on Windows and macOS, the INTERFACE_LINK_LIBRARIES entry
# should list some needed system libraries. So, depending on the platform, we either set the INTERFACE_LINK_LIBRARIES
# entry to those needed system libraries or remove the INTERFACE_LINK_LIBRARIES entry altogether.

if(WIN32)
    string(REGEX REPLACE "INTERFACE_LINK_LIBRARIES[^\n]*\n" "INTERFACE_LINK_LIBRARIES \"$<LINK_ONLY:bcrypt.lib>;$<LINK_ONLY:crypt32.lib>;$<LINK_ONLY:iphlpapi.lib>;$<LINK_ONLY:ntdll.lib>;$<LINK_ONLY:version.lib>;$<LINK_ONLY:wldap32.lib>;$<LINK_ONLY:ws2_32.lib>\"\n" FILE_CONTENTS "${FILE_CONTENTS}")
elseif(APPLE)
    string(REGEX REPLACE "INTERFACE_LINK_LIBRARIES[^\n]*\n" "INTERFACE_LINK_LIBRARIES \"-framework CoreFoundation;-framework Security;-framework SystemConfiguration;$<LINK_ONLY:ldap>\"\n" FILE_CONTENTS "${FILE_CONTENTS}")
else()
    string(REGEX REPLACE "\n[^\n]*INTERFACE_LINK_LIBRARIES[^\n]*\n" "\n" FILE_CONTENTS "${FILE_CONTENTS}")
endif()

file(WRITE ${CMAKE_FILE} "${FILE_CONTENTS}")
