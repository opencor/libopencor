/*
Copyright libOpenCOR contributors.

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/

#pragma once

#include <array>
#include <string_view>

namespace libOpenCOR {

// Mozilla's list of trusted certificate authorities (see src/3rdparty/cacert/README.md).
// Note: we have one string per certificate since MSVC doesn't support a string literal of more than 65,535 bytes.

// clang-format off
static constexpr std::array<std::string_view, @CA_CERTIFICATE_COUNT@> CA_CERTIFICATES {{
@CA_CERTIFICATES@}};
// clang-format on

} // namespace libOpenCOR
