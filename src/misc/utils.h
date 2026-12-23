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

#include "unittestingexport.h"

#include "libopencor/types.h"

#include "libxml/xmlstring.h"

#ifndef NDEBUG
#    include <cassert>
#endif
#include <filesystem>
#include <optional>
#include <unordered_map>
#include <libcellml>

#ifdef INF
#    undef INF
#endif

#ifdef NAN
#    undef NAN
#endif

namespace libOpenCOR {

static constexpr auto LIBOPENCOR_NAMESPACE {"https://opencor.ws/libopencor"};
static constexpr auto OPENCOR_NAMESPACE {"http://www.opencor.ws/"};

static constexpr auto INF {std::numeric_limits<double>::infinity()};
static constexpr auto NAN {std::numeric_limits<double>::quiet_NaN()};

using StringStringMap = std::unordered_map<std::string, std::string>;

#if defined(NDEBUG) || defined(CODE_COVERAGE_ENABLED)
#    define ASSERT_EQ(x, y) \
        ((void)x); \
        ((void)y)
#    define ASSERT_NE(x, y) \
        ((void)x); \
        ((void)y)
#    define ASSERT_GT(x, y) \
        ((void)x); \
        ((void)y)
#    define ASSERT_GE(x, y) \
        ((void)x); \
        ((void)y)
#    define ASSERT_LT(x, y) \
        ((void)x); \
        ((void)y)
#    define ASSERT_LE(x, y) \
        ((void)x); \
        ((void)y)
#else
#    define ASSERT_EQ(x, y) assert(x == y)
#    define ASSERT_NE(x, y) assert(x != y)
#    define ASSERT_GT(x, y) assert(x > y)
#    define ASSERT_GE(x, y) assert(x >= y)
#    define ASSERT_LT(x, y) assert(x < y)
#    define ASSERT_LE(x, y) assert(x <= y)
#endif

#ifndef CODE_COVERAGE_ENABLED
void LIBOPENCOR_UNIT_TESTING_EXPORT printIssues(const LoggerPtr &pLogger, const std::string &pHeader = "");
void LIBOPENCOR_UNIT_TESTING_EXPORT printHexDump(const UnsignedChars &pBytes);
void LIBOPENCOR_UNIT_TESTING_EXPORT printArray(const std::string &pName, const Doubles &pDoubles);
#endif

bool LIBOPENCOR_UNIT_TESTING_EXPORT fuzzyCompare(double pNb1, double pNb2);

bool isNonAsciiUtf8(const std::string &pString);
std::string LIBOPENCOR_UNIT_TESTING_EXPORT percentEncodeNonXmlCharacters(const std::string &pString);

std::string LIBOPENCOR_UNIT_TESTING_EXPORT encodeUrl(const std::string &pUrl);
std::string LIBOPENCOR_UNIT_TESTING_EXPORT decodeUrl(const std::string &pUrl, bool pDecodeReservedCharacters = true);

#ifdef BUILDING_ON_WINDOWS
std::string LIBOPENCOR_UNIT_TESTING_EXPORT forwardSlashPath(const std::string &pPath);
#endif

std::filesystem::path LIBOPENCOR_UNIT_TESTING_EXPORT stringToPath(const std::string &pString);
std::string LIBOPENCOR_UNIT_TESTING_EXPORT pathToString(const std::filesystem::path &pPath);

std::string LIBOPENCOR_UNIT_TESTING_EXPORT canonicalFileName(const std::string &pFileName);
std::string LIBOPENCOR_UNIT_TESTING_EXPORT canonicalUrl(const std::string &pUrl);
std::tuple<bool, std::string> LIBOPENCOR_UNIT_TESTING_EXPORT retrieveFileInfo(const std::string &pFileNameOrUrl, bool pCanonicalise = true);
std::string relativePath(const std::string &pPath, const std::string &pBasePath);
std::string urlPath(const std::string &pPath);
bool LIBOPENCOR_UNIT_TESTING_EXPORT hasScheme(const std::string &pUriReference);

struct FileLocation
{
    bool isLocal {true};
    std::string fileName;
    std::string location;
    std::string urlScheme;
    std::string urlOrigin;
    std::string urlWithoutQueryAndFragment;
    std::string urlWithoutFragment;
};

FileLocation fileLocation(bool pIsLocalFile, const std::string &pFileNameOrUrl);
std::optional<std::string> resolveUriReference(const FileLocation &pFileLocation, const std::string &pUriReference);
std::string uriReference(const std::string &pFileNameOrUrl, const std::string &pBasePath);
std::string updatedUriReference(const std::string &pUriReference, const std::string &pFileNameOrUrl,
                                const std::string &pBasePath);

#ifndef __EMSCRIPTEN__
const std::string LIBOPENCOR_UNIT_TESTING_EXPORT &caCertificates();
std::string LIBOPENCOR_UNIT_TESTING_EXPORT trustedCaCertificates(const Strings &pSystemFileNames);

std::tuple<bool, std::filesystem::path> downloadFile(const std::string &pUrl);

UnsignedChars LIBOPENCOR_UNIT_TESTING_EXPORT fileContents(const std::filesystem::path &pFilePath);
#endif

bool LIBOPENCOR_UNIT_TESTING_EXPORT isInfOrNan(double pNumber);

bool toBool(const std::string &pString);
std::string toString(bool pBoolean);

bool LIBOPENCOR_UNIT_TESTING_EXPORT isInt(const std::string &pString);
int LIBOPENCOR_UNIT_TESTING_EXPORT toInt(const std::string &pString);
std::string toString(int pNumber);

std::string toString(size_t pNumber);

bool LIBOPENCOR_UNIT_TESTING_EXPORT isDouble(const std::string &pString);
double LIBOPENCOR_UNIT_TESTING_EXPORT toDouble(const std::string &pString);

std::string toString(double pNumber);
std::string LIBOPENCOR_UNIT_TESTING_EXPORT toString(const UnsignedChars &pBytes);

const xmlChar *toConstXmlCharPtr(const std::string &pString);

std::string expandedXmlEntities(const std::string &pContents);

bool LIBOPENCOR_UNIT_TESTING_EXPORT isSedmlId(const std::string &pString);
bool LIBOPENCOR_UNIT_TESTING_EXPORT isCellmlIdentifier(const std::string &pString);

bool LIBOPENCOR_UNIT_TESTING_EXPORT isCellmlFormat(const std::string &pFormat);
bool LIBOPENCOR_UNIT_TESTING_EXPORT isSedmlFormat(const std::string &pFormat);

libcellml::ComponentPtr owningComponent(const libcellml::VariablePtr &pVariable);

std::string name(const std::string &pComponentName, const std::string &pVariableName);
std::string name(const libcellml::VariablePtr &pVariable);

} // namespace libOpenCOR
