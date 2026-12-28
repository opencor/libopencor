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

#include "tests/utils.h"

#include "../extern/modp_b64/modp_b64.h"

#include <array>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <libopencor>
#include <regex>
#include <string>

namespace libOpenCOR {

namespace {

std::string normaliseDescription(const std::string &pDescription)
{
    // Normalise the value of any time (t = ...) and step size (h = ...) in the given description so that differences at
    // the last few significant digits are ignored. Indeed, the exact value of a time or step size can vary slightly
    // depending on the platform and the CPU used to generate the model code.

    static const std::regex TIME_VALUE_REGEX {"([th] = )([-+0-9.eE]+)"};
    static constexpr auto FORMATTED_VALUE_SIZE {64};

    std::string res;
    auto suffix {pDescription};
    std::smatch match;

    while (std::regex_search(suffix, match, TIME_VALUE_REGEX)) {
        res += match.prefix();
        res += match[1].str();

        std::array<char, FORMATTED_VALUE_SIZE> formattedValue {};
        const auto formattedValueRes {std::to_chars(formattedValue.data(),
                                                    std::next(formattedValue.data(), FORMATTED_VALUE_SIZE),
                                                    std::stod(match[2].str()), std::chars_format::general, 6)};

        res += std::string(formattedValue.data(), formattedValueRes.ptr);

        suffix = match.suffix();
    }

    res += suffix;

    return res;
}

std::optional<std::string> environmentVariable(const std::string &pName)
{
#ifdef BUILDING_USING_MSVC
#    pragma warning(push)
#    pragma warning(disable: 4996)
#endif
    const auto *res {std::getenv(pName.c_str())};
#ifdef BUILDING_USING_MSVC
#    pragma warning(pop)
#endif

    return (res != nullptr) ? std::optional<std::string> {res} : std::nullopt;
}

void setEnvironmentVariable(const std::string &pName, const std::optional<std::string> &pValue)
{
    // Set the given environment variable or unset it if there is no value.
    // Note: on Windows, an environment variable cannot be empty, i.e. it is unset if its value is empty.

#ifdef BUILDING_ON_WINDOWS
    _putenv_s(pName.c_str(), pValue.value_or("").c_str());
#else
    if (pValue.has_value()) {
        setenv(pName.c_str(), pValue->c_str(), 1);
    } else {
        unsetenv(pName.c_str());
    }
#endif
}

} // namespace

ScopedEnvironmentVariable::ScopedEnvironmentVariable(const std::string &pName, const std::string &pValue)
    : mName(pName)
    , mOriginalValue(environmentVariable(pName))
{
    setEnvironmentVariable(mName, pValue);
}

ScopedEnvironmentVariable::~ScopedEnvironmentVariable()
{
    setEnvironmentVariable(mName, mOriginalValue);
}

void expectEqualIssues(const LoggerPtr &pLogger, const ExpectedIssues &pExpectedIssues)
{
    const auto &issues {pLogger->issues()};

    GTEST_ASSERT_EQ(issues.size(), pExpectedIssues.size());

    for (size_t i {0}; i < issues.size(); ++i) {
        EXPECT_EQ(issues[i]->type(), pExpectedIssues[i].type);
        EXPECT_EQ(normaliseDescription(issues[i]->description()), normaliseDescription(pExpectedIssues[i].description));

        if (issues[i]->type() == Issue::Type::ERROR) {
            EXPECT_EQ(issues[i]->typeAsString(), "Error");
        } else {
            EXPECT_EQ(issues[i]->typeAsString(), "Warning");
        }
    }
}

namespace {

void expectEqualValue(double pValue, double pExpectedValue, double pAbsTol)
{
    if (std::isinf(pExpectedValue)) {
        EXPECT_TRUE(std::isinf(pValue));
    } else if (std::isnan(pExpectedValue)) {
        EXPECT_TRUE(std::isnan(pValue));
    } else {
        EXPECT_NEAR(pValue, pExpectedValue, pAbsTol);
    }
}

} // namespace

void expectEqualValues(const SedInstanceTaskPtr &pInstanceTask, size_t pIndex,
                       const Doubles &pStateValues, const Doubles &pStateAbsTols,
                       const Doubles &pRateValues, const Doubles &pRateAbsTols,
                       const Doubles &pConstantValues, const Doubles &pConstantAbsTols,
                       const Doubles &pComputedConstantValues, const Doubles &pComputedConstantAbsTols,
                       const Doubles &pAlgebraicValues, const Doubles &pAlgebraicAbsTols)
{
    for (size_t i {0}; i < pInstanceTask->stateCount(); ++i) {
        expectEqualValue(pInstanceTask->state(i)[pIndex], pStateValues[i], pStateAbsTols[i]);
    }

    for (size_t i {0}; i < pInstanceTask->rateCount(); ++i) {
        expectEqualValue(pInstanceTask->rate(i)[pIndex], pRateValues[i], pRateAbsTols[i]);
    }

    for (size_t i {0}; i < pInstanceTask->constantCount(); ++i) {
        expectEqualValue(pInstanceTask->constant(i)[pIndex], pConstantValues[i], pConstantAbsTols[i]);
    }

    for (size_t i {0}; i < pInstanceTask->computedConstantCount(); ++i) {
        expectEqualValue(pInstanceTask->computedConstant(i)[pIndex], pComputedConstantValues[i], pComputedConstantAbsTols[i]);
    }

    for (size_t i {0}; i < pInstanceTask->algebraicVariableCount(); ++i) {
        expectEqualValue(pInstanceTask->algebraicVariable(i)[pIndex], pAlgebraicValues[i], pAlgebraicAbsTols[i]);
    }
}

std::string resourcePath(const std::string &pResourceRelativePath)
{
    return canonicalFileName(std::string(RESOURCE_LOCATION) + "/" + pResourceRelativePath);
}

std::string textFileContents(const std::string &pFileName)
{
    static const auto CRLF_REGEX {std::regex("\\r\\n")};

    auto res {toString(fileContents(pFileName))};

    // To retrieve a file contents as bytes will, on Windows, result in LF characters being converted to CR+LF, so
    // convert them back since we expect LF.

    return regex_replace(res, CRLF_REGEX, "\n");
}

UnsignedChars charArrayToUnsignedChars(const char *pContents)
{
    return {pContents, pContents + strlen(pContents)}; // NOLINT
}

} // namespace libOpenCOR
