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

#include <libopencor>

#include <filesystem>

namespace {

std::string cvodeExpectedSerialisation(const std::string &pSource, const std::unordered_map<std::string, std::string> &pParameters = {})
{
    auto integrationMethod {pParameters.find("KISAO:0000475")};
    auto iterationType {pParameters.find("KISAO:0000476")};
    auto linearSolver {pParameters.find("KISAO:0000477")};
    auto preconditioner {pParameters.find("KISAO:0000478")};
    auto interpolateSolution {pParameters.find("KISAO:0000481")};

    return std::string(R"(<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="model1" language="urn:sedml:language:cellml" source=")")
        .append(pSource)
        .append(R"("/>
  </listOfModels>
  <listOfSimulations>
    <uniformTimeCourse id="simulation1" initialTime="0" outputStartTime="0" outputEndTime="1000" numberOfSteps="1000">
      <algorithm kisaoID="KISAO:0000019">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000209" value="1e-07"/>
          <algorithmParameter kisaoID="KISAO:0000211" value="1e-07"/>
          <algorithmParameter kisaoID="KISAO:0000415" value="500"/>
          <algorithmParameter kisaoID="KISAO:0000467" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000475" value=")")
        .append((integrationMethod != pParameters.end()) ? integrationMethod->second : "BDF")
        .append(R"("/>
          <algorithmParameter kisaoID="KISAO:0000476" value=")")
        .append((iterationType != pParameters.end()) ? iterationType->second : "Newton")
        .append(R"("/>
          <algorithmParameter kisaoID="KISAO:0000477" value=")")
        .append((linearSolver != pParameters.end()) ? linearSolver->second : "Dense")
        .append(R"("/>
          <algorithmParameter kisaoID="KISAO:0000478" value=")")
        .append((preconditioner != pParameters.end()) ? preconditioner->second : "Banded")
        .append(R"("/>
          <algorithmParameter kisaoID="KISAO:0000479" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000480" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000481" value=")")
        .append((interpolateSolution != pParameters.end()) ? interpolateSolution->second : "true")
        .append(R"("/>
        </listOfAlgorithmParameters>
      </algorithm>
    </uniformTimeCourse>
  </listOfSimulations>
  <listOfTasks>
    <task id="task1" modelReference="model1" simulationReference="simulation1"/>
  </listOfTasks>
</sedML>
)");
}

std::string kinsolExpectedSerialisation(const std::unordered_map<std::string, std::string> &pParameters = {})
{
    auto linearSolver {pParameters.find("KISAO:0000477")};

    return std::string(R"(<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="model1" language="urn:sedml:language:cellml" source="api/sed/nla.cellml"/>
  </listOfModels>
  <listOfSimulations>
    <steadyState id="simulation1">
      <algorithm kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000477" value=")")
        .append((linearSolver != pParameters.end()) ? linearSolver->second : "Dense")
        .append(R"("/>
          <algorithmParameter kisaoID="KISAO:0000479" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000480" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000486" value="200"/>
        </listOfAlgorithmParameters>
      </algorithm>
    </steadyState>
  </listOfSimulations>
  <listOfTasks>
    <task id="task1" modelReference="model1" simulationReference="simulation1"/>
  </listOfTasks>
</sedML>
)");
}

std::string roundTripSedml(int pVersion)
{
    // Return a SED-ML document, for the given version of SED-ML Level 1, which is formatted as libSEDML would serialise
    // it.
    // Note #1: SED-ML L1V1 has its own namespace.
    // Note #2: SED-ML L1V1 to L1V3 use numberOfPoints while SED-ML L1V4 uses numberOfSteps.

    return std::string(R"(<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns=")")
        .append((pVersion == 1) ? "http://sed-ml.org/" : "http://sed-ml.org/sed-ml/level1/version" + std::to_string(pVersion))
        .append(R"(" xmlns:cellml="http://www.cellml.org/cellml/2.0#" level="1" version=")")
        .append(std::to_string(pVersion))
        .append(R"(">
  <notes>
    <p xmlns="http://www.w3.org/1999/xhtml">Some notes.</p>
  </notes>
  <annotation>
    <test xmlns="https://opencor.ws/test">Some annotation.</test>
  </annotation>
  <listOfModels>
    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml">
      <notes>
        <p xmlns="http://www.w3.org/1999/xhtml">Some model notes.</p>
      </notes>
    </model>
  </listOfModels>
  <listOfSimulations>
    <uniformTimeCourse id="simulation" initialTime="0" outputStartTime="0" outputEndTime="50" )")
        .append((pVersion < 4) ? "numberOfPoints" : "numberOfSteps")
        .append(R"(="50000">
      <algorithm kisaoID="KISAO:0000019"/>
    </uniformTimeCourse>
  </listOfSimulations>
  <listOfTasks>
    <task id="task" modelReference="model" simulationReference="simulation"/>
  </listOfTasks>
  <listOfDataGenerators>
    <dataGenerator id="dataGenerator">
      <math xmlns="http://www.w3.org/1998/Math/MathML">
        <ci> variable </ci>
      </math>
      <listOfVariables>
        <variable id="variable" target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;t&apos;]" taskReference="task"/>
      </listOfVariables>
    </dataGenerator>
  </listOfDataGenerators>
  <listOfOutputs>
    <report id="report">
      <listOfDataSets>
        <dataSet id="dataSet" label="t" dataReference="dataGenerator"/>
      </listOfDataSets>
    </report>
  </listOfOutputs>
</sedML>
)");
}

} // namespace

TEST(SerialiseSedTest, localCellmlFileWithBasePath)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation("cellml_2.cellml"));
}

TEST(SerialiseSedTest, localCellmlFileWithoutBasePath)
{
    auto filePath {libOpenCOR::resourcePath("cellml_2.cellml")};
    auto file {libOpenCOR::File::create(filePath)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(filePath).c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

#ifdef BUILDING_ON_WINDOWS
    EXPECT_EQ(document->serialise(), cvodeExpectedSerialisation(std::string("file:///").append(libOpenCOR::forwardSlashPath(filePath))));
#else
    EXPECT_EQ(document->serialise(), cvodeExpectedSerialisation(std::string("file://").append(filePath)));
#endif
}

TEST(SerialiseSedTest, relativeLocalCellmlFileWithBasePath)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(std::string(libOpenCOR::RESOURCE_LOCATION).append("/../..")), cvodeExpectedSerialisation("tests/res/cellml_2.cellml"));
}

TEST(SerialiseSedTest, absoluteLocalCellmlFileWithRelativeBasePath)
{
    // A relative base path is relative to the current working directory, so the model source must still be relative.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    auto basePath {std::filesystem::relative(libOpenCOR::RESOURCE_LOCATION).string()};

    EXPECT_EQ(document->serialise(basePath), cvodeExpectedSerialisation("cellml_2.cellml"));
    EXPECT_EQ(document->serialise(basePath + "/api"), cvodeExpectedSerialisation("../cellml_2.cellml"));
}

TEST(SerialiseSedTest, relativeLocalCellmlFileWithAbsoluteBasePath)
{
    // A relative file name is relative to the current working directory, not to the base path, so the model source must
    // account for it.

    auto basePath {std::filesystem::relative(libOpenCOR::RESOURCE_LOCATION).string()};
    auto file {libOpenCOR::File::create(basePath + "/cellml_2.cellml")};
    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation("cellml_2.cellml"));
    EXPECT_EQ(document->serialise(std::string(libOpenCOR::RESOURCE_LOCATION).append("/api")), cvodeExpectedSerialisation("../cellml_2.cellml"));
}

TEST(SerialiseSedTest, relativeLocalCellmlFileWithoutBasePath)
{
    auto file {libOpenCOR::File::create("cellml_2.cellml")};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(), cvodeExpectedSerialisation("cellml_2.cellml"));
}

TEST(SerialiseSedTest, relativeLocalCellmlFileInDirectoryWithoutBasePath)
{
    // A relative file name is serialised as a relative model source, so its directory separators must be forward
    // slashes (i.e. not backslashes on Windows).

    auto file {libOpenCOR::File::create("some/path/cellml_2.cellml", false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(), cvodeExpectedSerialisation("some/path/cellml_2.cellml"));

    // Load the SED-ML file back.

    auto sedmlFile {libOpenCOR::File::create("my_model.sedml", false)};

    sedmlFile->setContents(libOpenCOR::charArrayToUnsignedChars(document->serialise().c_str()));

    auto sedmlDocument {libOpenCOR::SedDocument::create(sedmlFile)};

    EXPECT_FALSE(sedmlDocument->hasIssues());
    EXPECT_EQ(sedmlDocument->models().size(), 1U);
    EXPECT_EQ(sedmlDocument->models()[0]->file(), file);

    libOpenCOR::FileManager::instance().unmanage(sedmlFile);
}

TEST(SerialiseSedTest, localCellmlFileWithRemoteBasePath)
{
    // A model source relative to a remote base path cannot refer to a local model, so the "file" URL of the model is
    // used instead.

    auto filePath {libOpenCOR::resourcePath("cellml_2.cellml")};
    auto file {libOpenCOR::File::create(filePath)};
    auto document {libOpenCOR::SedDocument::create(file)};

#ifdef BUILDING_ON_WINDOWS
    EXPECT_EQ(document->serialise("https://example.com/"), cvodeExpectedSerialisation(std::string("file:///").append(libOpenCOR::forwardSlashPath(filePath))));
#else
    EXPECT_EQ(document->serialise("https://example.com/"), cvodeExpectedSerialisation(std::string("file://").append(filePath)));
#endif
}

TEST(SerialiseSedTest, localCellmlFileWithPercentSigns)
{
    // A model source is a URI reference, so the percent signs in the file name of a local model must be percent-encoded
    // for the model source to refer to that model when the SED-ML file is loaded back.

    auto cellmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str())};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my%20model.cellml"), false)};

    file->setContents(cellmlContents);

    auto otherFile {libOpenCOR::File::create(libOpenCOR::resourcePath("my model.cellml"), false)};

    otherFile->setContents(cellmlContents);

    auto document {libOpenCOR::SedDocument::create(file)};

#ifdef BUILDING_ON_WINDOWS
    auto encodedFileUrl {std::string("file:///").append(libOpenCOR::forwardSlashPath(libOpenCOR::resourcePath("my%2520model.cellml")))};
#else
    auto encodedFileUrl {std::string("file://").append(libOpenCOR::resourcePath("my%2520model.cellml"))};
#endif

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation("my%2520model.cellml"));
    EXPECT_EQ(document->serialise(), cvodeExpectedSerialisation(encodedFileUrl));

    // Load the SED-ML file back using a relative model source, a "file" URL model source, and an absolute model source
    // (which we never generate, but which a third-party tool might).

    for (const auto &source : std::vector<std::string> {"my%2520model.cellml", encodedFileUrl, libOpenCOR::resourcePath("my%2520model.cellml")}) {
        auto sedmlFile {libOpenCOR::File::create(libOpenCOR::resourcePath("my_model.sedml"), false)};

        sedmlFile->setContents(libOpenCOR::charArrayToUnsignedChars(cvodeExpectedSerialisation(source).c_str()));

        auto sedmlDocument {libOpenCOR::SedDocument::create(sedmlFile)};

        EXPECT_EQ(sedmlDocument->models().size(), 1U);
        EXPECT_EQ(sedmlDocument->models()[0]->file(), file);

        libOpenCOR::FileManager::instance().unmanage(sedmlFile);
    }
}

TEST(SerialiseSedTest, localCellmlFileWithQuestionMarksAndNumberSigns)
{
    // A model source is a URI reference, so the question marks and number signs in the file name of a local model must
    // be percent-encoded for the model source to refer to that model when the SED-ML file is loaded back (rather than
    // to the file which name is the part of that file name that precedes the first question mark or number sign).

    auto cellmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str())};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my?model#1.cellml"), false)};

    file->setContents(cellmlContents);

    auto otherFile {libOpenCOR::File::create(libOpenCOR::resourcePath("my"), false)};

    otherFile->setContents(cellmlContents);

    auto document {libOpenCOR::SedDocument::create(file)};

#ifdef BUILDING_ON_WINDOWS
    auto encodedFileUrl {std::string("file:///").append(libOpenCOR::forwardSlashPath(libOpenCOR::resourcePath("my%3Fmodel%231.cellml")))};
#else
    auto encodedFileUrl {std::string("file://").append(libOpenCOR::resourcePath("my%3Fmodel%231.cellml"))};
#endif

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation("my%3Fmodel%231.cellml"));
    EXPECT_EQ(document->serialise(), cvodeExpectedSerialisation(encodedFileUrl));

    // Load the SED-ML file back using a relative model source, a "file" URL model source, and an absolute model source
    // (which we never generate, but which a third-party tool might).

    for (const auto &source : std::vector<std::string> {"my%3Fmodel%231.cellml", encodedFileUrl, libOpenCOR::resourcePath("my%3Fmodel%231.cellml")}) {
        auto sedmlFile {libOpenCOR::File::create(libOpenCOR::resourcePath("my_model.sedml"), false)};

        sedmlFile->setContents(libOpenCOR::charArrayToUnsignedChars(cvodeExpectedSerialisation(source).c_str()));

        auto sedmlDocument {libOpenCOR::SedDocument::create(sedmlFile)};

        EXPECT_EQ(sedmlDocument->models().size(), 1U);
        EXPECT_EQ(sedmlDocument->models()[0]->file(), file);

        libOpenCOR::FileManager::instance().unmanage(sedmlFile);
    }
}

#ifndef BUILDING_ON_WINDOWS
TEST(SerialiseSedTest, localCellmlFileWithColon)
{
    // A relative model source which first segment contains a colon must be prefixed with "./" for it not to be mistaken
    // for a URI with a scheme when the SED-ML file is loaded back (in which case the model would be ignored).
    // Note: a file name cannot contain a colon on Windows.

    auto cellmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str())};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my:model.cellml"), false)};

    file->setContents(cellmlContents);

    auto document {libOpenCOR::SedDocument::create(file)};
    auto fileUrl {std::string("file://").append(libOpenCOR::resourcePath("my:model.cellml"))};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation("./my:model.cellml"));
    EXPECT_EQ(document->serialise(), cvodeExpectedSerialisation(fileUrl));

    // Load the SED-ML file back using a relative model source and a "file" URL model source.

    for (const auto &source : std::vector<std::string> {"./my:model.cellml", fileUrl}) {
        auto sedmlFile {libOpenCOR::File::create(libOpenCOR::resourcePath("my_model.sedml"), false)};

        sedmlFile->setContents(libOpenCOR::charArrayToUnsignedChars(cvodeExpectedSerialisation(source).c_str()));

        auto sedmlDocument {libOpenCOR::SedDocument::create(sedmlFile)};

        EXPECT_FALSE(sedmlDocument->hasIssues());
        EXPECT_EQ(sedmlDocument->models().size(), 1U);
        EXPECT_EQ(sedmlDocument->models()[0]->file(), file);

        libOpenCOR::FileManager::instance().unmanage(sedmlFile);
    }
}

TEST(SerialiseSedTest, relativeLocalCellmlFileWithColon)
{
    // A relative file name is serialised as a relative model source (even without a base path), so it must also be
    // prefixed with "./" if its first segment contains a colon.
    // Note: a file name cannot contain a colon on Windows.

    auto cellmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str())};
    auto file {libOpenCOR::File::create("my:model.cellml", false)};

    file->setContents(cellmlContents);

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(), cvodeExpectedSerialisation("./my:model.cellml"));

    // Load the SED-ML file back.

    auto sedmlFile {libOpenCOR::File::create("my_model.sedml", false)};

    sedmlFile->setContents(libOpenCOR::charArrayToUnsignedChars(document->serialise().c_str()));

    auto sedmlDocument {libOpenCOR::SedDocument::create(sedmlFile)};

    EXPECT_FALSE(sedmlDocument->hasIssues());
    EXPECT_EQ(sedmlDocument->models().size(), 1U);
    EXPECT_EQ(sedmlDocument->models()[0]->file(), file);

    libOpenCOR::FileManager::instance().unmanage(sedmlFile);
}
#endif

TEST(SerialiseSedTest, localCellmlFileWithNonUtf8Character)
{
    // A model source is an XML attribute, so the bytes in the file name of a local model that are not valid UTF-8 must
    // be percent-encoded for the SED-ML file to be valid and for the model source to refer to that model when the
    // SED-ML file is loaded back.

    auto cellmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str())};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("\xFF.cellml"), false)};

    file->setContents(cellmlContents);

    auto document {libOpenCOR::SedDocument::create(file)};

#ifdef BUILDING_ON_WINDOWS
    auto encodedFileUrl {std::string("file:///").append(libOpenCOR::forwardSlashPath(libOpenCOR::resourcePath("%FF.cellml")))};
#else
    auto encodedFileUrl {std::string("file://").append(libOpenCOR::resourcePath("%FF.cellml"))};
#endif

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation("%FF.cellml"));
    EXPECT_EQ(document->serialise(), cvodeExpectedSerialisation(encodedFileUrl));

    // Load the SED-ML file back using a relative model source, a "file" URL model source, and an absolute model source
    // (which we never generate, but which a third-party tool might).

    for (const auto &source : std::vector<std::string> {"%FF.cellml", encodedFileUrl, libOpenCOR::resourcePath("%FF.cellml")}) {
        auto sedmlFile {libOpenCOR::File::create(libOpenCOR::resourcePath("my_model.sedml"), false)};

        sedmlFile->setContents(libOpenCOR::charArrayToUnsignedChars(cvodeExpectedSerialisation(source).c_str()));

        auto sedmlDocument {libOpenCOR::SedDocument::create(sedmlFile)};

        EXPECT_EQ(sedmlDocument->models().size(), 1U);
        EXPECT_EQ(sedmlDocument->models()[0]->file(), file);

        libOpenCOR::FileManager::instance().unmanage(sedmlFile);
    }

    // A base path that is not valid UTF-8 is also used as is.

    auto otherFile {libOpenCOR::File::create(libOpenCOR::resourcePath("\xFF/model.cellml"), false)};

    otherFile->setContents(cellmlContents);

    EXPECT_EQ(libOpenCOR::SedDocument::create(otherFile)->serialise(libOpenCOR::resourcePath("\xFF")), cvodeExpectedSerialisation("model.cellml"));
}

TEST(SerialiseSedTest, localCellmlFileWithNonXmlCharacter)
{
    // A model source is an XML attribute, so the characters in the file name of a local model that are not allowed in
    // an XML document (e.g. U+0001 and U+FFFF) must be percent-encoded for the SED-ML file to be valid and for the
    // model source to refer to that model when the SED-ML file is loaded back.

    auto cellmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str())};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("\x01\xEF\xBF\xBF.cellml"), false)};

    file->setContents(cellmlContents);

    auto document {libOpenCOR::SedDocument::create(file)};

#ifdef BUILDING_ON_WINDOWS
    auto encodedFileUrl {std::string("file:///").append(libOpenCOR::forwardSlashPath(libOpenCOR::resourcePath("%01%EF%BF%BF.cellml")))};
#else
    auto encodedFileUrl {std::string("file://").append(libOpenCOR::resourcePath("%01%EF%BF%BF.cellml"))};
#endif

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation("%01%EF%BF%BF.cellml"));
    EXPECT_EQ(document->serialise(), cvodeExpectedSerialisation(encodedFileUrl));

    // Load the SED-ML file back using a relative model source, a "file" URL model source, and an absolute model source
    // (which we never generate, but which a third-party tool might).

    for (const auto &source : std::vector<std::string> {"%01%EF%BF%BF.cellml", encodedFileUrl, libOpenCOR::resourcePath("%01%EF%BF%BF.cellml")}) {
        auto sedmlFile {libOpenCOR::File::create(libOpenCOR::resourcePath("my_model.sedml"), false)};

        sedmlFile->setContents(libOpenCOR::charArrayToUnsignedChars(cvodeExpectedSerialisation(source).c_str()));

        auto sedmlDocument {libOpenCOR::SedDocument::create(sedmlFile)};

        EXPECT_EQ(sedmlDocument->models().size(), 1U);
        EXPECT_EQ(sedmlDocument->models()[0]->file(), file);

        libOpenCOR::FileManager::instance().unmanage(sedmlFile);
    }

    // A null character is also percent-encoded, so that the model source doesn't get truncated (and refer to another
    // file). It doesn't get decoded back, though, so a relative model source cannot refer to the model, hence the model
    // source is a "file" URL.

    auto nullFile {libOpenCOR::File::create(libOpenCOR::resourcePath("model") + std::string(1, '\0') + ".cellml", false)};

    nullFile->setContents(cellmlContents);

#ifdef BUILDING_ON_WINDOWS
    auto encodedNullFileUrl {std::string("file:///").append(libOpenCOR::forwardSlashPath(libOpenCOR::resourcePath("model%00.cellml")))};
#else
    auto encodedNullFileUrl {std::string("file://").append(libOpenCOR::resourcePath("model%00.cellml"))};
#endif

    EXPECT_EQ(libOpenCOR::SedDocument::create(nullFile)->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation(encodedNullFileUrl));
}

TEST(SerialiseSedTest, remoteCellmlFileWithNonUtf8Character)
{
    // A model source is an XML attribute, so the bytes in the URL of a remote model that are not valid UTF-8 must be
    // percent-encoded for the SED-ML file to be valid and for the model source to refer to that model when the SED-ML
    // file is loaded back.

    auto cellmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str())};
    auto file {libOpenCOR::File::create("https://example.com/%FF.cellml", false)};

    file->setContents(cellmlContents);

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise("https://example.com/"), cvodeExpectedSerialisation("%FF.cellml"));
    EXPECT_EQ(document->serialise(), cvodeExpectedSerialisation("https://example.com/%FF.cellml"));

    // Load the SED-ML file back using a relative model source and an absolute model source.

    for (const auto &source : std::vector<std::string> {"%FF.cellml", "https://example.com/%FF.cellml"}) {
        auto sedmlFile {libOpenCOR::File::create("https://example.com/my_model.sedml", false)};

        sedmlFile->setContents(libOpenCOR::charArrayToUnsignedChars(cvodeExpectedSerialisation(source).c_str()));

        auto sedmlDocument {libOpenCOR::SedDocument::create(sedmlFile)};

        EXPECT_EQ(sedmlDocument->models().size(), 1U);
        EXPECT_EQ(sedmlDocument->models()[0]->file(), file);

        libOpenCOR::FileManager::instance().unmanage(sedmlFile);
    }
}

TEST(SerialiseSedTest, remoteCellmlFileWithColon)
{
    // A relative model source which first segment contains a colon must be prefixed with "./" for it not to be mistaken
    // for a URI with a scheme when the SED-ML file is loaded back (in which case the model would be ignored).

    auto cellmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str())};
    auto file {libOpenCOR::File::create("https://example.com/my:model.cellml", false)};

    file->setContents(cellmlContents);

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise("https://example.com/"), cvodeExpectedSerialisation("./my:model.cellml"));
    EXPECT_EQ(document->serialise(), cvodeExpectedSerialisation("https://example.com/my:model.cellml"));

    // Load the SED-ML file back using a relative model source and an absolute model source.

    for (const auto &source : std::vector<std::string> {"./my:model.cellml", "https://example.com/my:model.cellml"}) {
        auto sedmlFile {libOpenCOR::File::create("https://example.com/my_model.sedml", false)};

        sedmlFile->setContents(libOpenCOR::charArrayToUnsignedChars(cvodeExpectedSerialisation(source).c_str()));

        auto sedmlDocument {libOpenCOR::SedDocument::create(sedmlFile)};

        EXPECT_FALSE(sedmlDocument->hasIssues());
        EXPECT_EQ(sedmlDocument->models().size(), 1U);
        EXPECT_EQ(sedmlDocument->models()[0]->file(), file);

        libOpenCOR::FileManager::instance().unmanage(sedmlFile);
    }
}

TEST(SerialiseSedTest, remoteCellmlFileWithBasePath)
{
    auto file {libOpenCOR::File::create(libOpenCOR::REMOTE_FILE)};
    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::REMOTE_BASE_PATH), cvodeExpectedSerialisation("cellml_2.cellml"));
}

TEST(SerialiseSedTest, remoteCellmlFileWithoutBasePath)
{
    auto file {libOpenCOR::File::create(libOpenCOR::REMOTE_FILE)};
    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(), cvodeExpectedSerialisation("https://raw.githubusercontent.com/opencor/libopencor/master/tests/res/cellml_2.cellml"));
}

TEST(SerialiseSedTest, relativeRemoteCellmlFileWithBasePath)
{
    auto file {libOpenCOR::File::create(libOpenCOR::REMOTE_FILE)};
    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(std::string(libOpenCOR::REMOTE_BASE_PATH).append("/../..")), cvodeExpectedSerialisation("tests/res/cellml_2.cellml"));
}

TEST(SerialiseSedTest, remoteCellmlFileWithOtherBasePath)
{
    // A model source relative to a base path with another scheme or host, or to a local base path, cannot refer to a
    // remote model, so the URL of the model is used instead.

    auto file {libOpenCOR::File::create("https://example.com/cellml_2.cellml", false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    for (const auto &basePath : std::vector<std::string> {"http://example.com/", "https://other.example.com/", libOpenCOR::RESOURCE_LOCATION}) {
        EXPECT_EQ(document->serialise(basePath), cvodeExpectedSerialisation("https://example.com/cellml_2.cellml"));
    }
}

TEST(SerialiseSedTest, daeModel)
{
    static const std::string EXPECTED_SERIALISATION {R"(<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="model1" language="urn:sedml:language:cellml" source="api/sed/dae.cellml"/>
  </listOfModels>
  <listOfSimulations>
    <uniformTimeCourse id="simulation1" initialTime="0" outputStartTime="0" outputEndTime="1000" numberOfSteps="1000">
      <algorithm kisaoID="KISAO:0000019">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000209" value="1e-07"/>
          <algorithmParameter kisaoID="KISAO:0000211" value="1e-07"/>
          <algorithmParameter kisaoID="KISAO:0000415" value="500"/>
          <algorithmParameter kisaoID="KISAO:0000467" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000475" value="BDF"/>
          <algorithmParameter kisaoID="KISAO:0000476" value="Newton"/>
          <algorithmParameter kisaoID="KISAO:0000477" value="Dense"/>
          <algorithmParameter kisaoID="KISAO:0000478" value="Banded"/>
          <algorithmParameter kisaoID="KISAO:0000479" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000480" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000481" value="true"/>
        </listOfAlgorithmParameters>
      </algorithm>
      <nlaAlgorithm xmlns="https://opencor.ws/libopencor" kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000477" value="Dense"/>
          <algorithmParameter kisaoID="KISAO:0000479" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000480" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000486" value="200"/>
        </listOfAlgorithmParameters>
      </nlaAlgorithm>
    </uniformTimeCourse>
  </listOfSimulations>
  <listOfTasks>
    <task id="task1" modelReference="model1" simulationReference="simulation1"/>
  </listOfTasks>
</sedML>
)"};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), EXPECTED_SERIALISATION);
}

TEST(SerialiseSedTest, nlaModel)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/nla.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), kinsolExpectedSerialisation());
}

TEST(SerialiseSedTest, algebraicModel)
{
    static const std::string EXPECTED_SERIALISATION {R"(<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="model1" language="urn:sedml:language:cellml" source="api/sed/algebraic.cellml"/>
  </listOfModels>
  <listOfSimulations>
    <steadyState id="simulation1"/>
  </listOfSimulations>
  <listOfTasks>
    <task id="task1" modelReference="model1" simulationReference="simulation1"/>
  </listOfTasks>
</sedML>
)"};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/algebraic.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), EXPECTED_SERIALISATION);
}

namespace {

std::string sedChangeExpectedSerialisation(const std::string &pComponent, const std::string &pVariable,
                                           const std::string &pNewValue)
{
#ifdef BUILDING_ON_WINDOWS
    auto source {std::string("file:///") + libOpenCOR::forwardSlashPath(libOpenCOR::resourcePath("file.txt"))};
#else
    auto source {std::string("file://") + libOpenCOR::resourcePath("file.txt")};
#endif

    return std::string(R"(<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="model1" language="urn:sedml:language:cellml" source=")"
                       + source +
                       R"(">
      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=')"
                       + pComponent + R"(']/cellml:variable[@name=')"
                       + pVariable + R"(']" newValue=")"
                       + pNewValue + R"("/>
      </listOfChanges>
    </model>
  </listOfModels>
</sedML>
)");
}

} // namespace

TEST(SerialiseSedTest, modelWithChanges)
{
    auto changeAttribute {libOpenCOR::SedChangeAttribute::create("component", "variable", "123.456789")};

    EXPECT_EQ(changeAttribute->target(), "/cellml:model/cellml:component[@name='component']/cellml:variable[@name='variable']");
    EXPECT_EQ(changeAttribute->componentName(), "component");
    EXPECT_EQ(changeAttribute->variableName(), "variable");
    EXPECT_EQ(changeAttribute->newValue(), "123.456789");

    auto document {libOpenCOR::SedDocument::create()};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("file.txt"))};
    auto model {libOpenCOR::SedModel::create(document, file)};

    EXPECT_TRUE(model->addChange(changeAttribute));
    EXPECT_TRUE(document->addModel(model));

    EXPECT_EQ(document->serialise(), sedChangeExpectedSerialisation("component", "variable", "123.456789"));

    changeAttribute->setComponentName("new_component");
    changeAttribute->setVariableName("new_variable");
    changeAttribute->setNewValue("987.654321");

    EXPECT_EQ(changeAttribute->target(), "/cellml:model/cellml:component[@name='new_component']/cellml:variable[@name='new_variable']");
    EXPECT_EQ(changeAttribute->componentName(), "new_component");
    EXPECT_EQ(changeAttribute->variableName(), "new_variable");
    EXPECT_EQ(changeAttribute->newValue(), "987.654321");

    EXPECT_EQ(document->serialise(), sedChangeExpectedSerialisation("new_component", "new_variable", "987.654321"));
}

TEST(SerialiseSedTest, fixedStepOdeSolver)
{
    static const std::string EXPECTED_SERIALISATION {R"(<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
  </listOfModels>
  <listOfSimulations>
    <uniformTimeCourse id="simulation1" initialTime="0" outputStartTime="0" outputEndTime="1000" numberOfSteps="1000">
      <algorithm kisaoID="KISAO:0000030">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000483" value="1"/>
        </listOfAlgorithmParameters>
      </algorithm>
    </uniformTimeCourse>
  </listOfSimulations>
  <listOfTasks>
    <task id="task1" modelReference="model1" simulationReference="simulation1"/>
  </listOfTasks>
</sedML>
)"};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {document->simulations()[0]};

    simulation->setOdeSolver(libOpenCOR::SolverForwardEuler::create());

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), EXPECTED_SERIALISATION);
}

TEST(SerialiseSedTest, cvodeSolverWithAdamsMoultonIntegrationMethod)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {document->simulations()[0]};
    const auto &solver {std::dynamic_pointer_cast<libOpenCOR::SolverCvode>(simulation->odeSolver())};

    solver->setIntegrationMethod(libOpenCOR::SolverCvode::IntegrationMethod::ADAMS_MOULTON);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation("cellml_2.cellml", {{"KISAO:0000475", "Adams-Moulton"}}));
}

TEST(SerialiseSedTest, cvodeSolverWithFunctionalIterationType)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {document->simulations()[0]};
    const auto &solver {std::dynamic_pointer_cast<libOpenCOR::SolverCvode>(simulation->odeSolver())};

    solver->setIterationType(libOpenCOR::SolverCvode::IterationType::FUNCTIONAL);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation("cellml_2.cellml", {{"KISAO:0000476", "Functional"}}));
}

TEST(SerialiseSedTest, cvodeSolverWithBandedLinearSolver)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {document->simulations()[0]};
    const auto &solver {std::dynamic_pointer_cast<libOpenCOR::SolverCvode>(simulation->odeSolver())};

    solver->setLinearSolver(libOpenCOR::SolverCvode::LinearSolver::BANDED);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation("cellml_2.cellml", {{"KISAO:0000477", "Banded"}}));
}

TEST(SerialiseSedTest, cvodeSolverWithDiagonalLinearSolver)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {document->simulations()[0]};
    const auto &solver {std::dynamic_pointer_cast<libOpenCOR::SolverCvode>(simulation->odeSolver())};

    solver->setLinearSolver(libOpenCOR::SolverCvode::LinearSolver::DIAGONAL);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation("cellml_2.cellml", {{"KISAO:0000477", "Diagonal"}}));
}

TEST(SerialiseSedTest, cvodeSolverWithGmresLinearSolver)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {document->simulations()[0]};
    const auto &solver {std::dynamic_pointer_cast<libOpenCOR::SolverCvode>(simulation->odeSolver())};

    solver->setLinearSolver(libOpenCOR::SolverCvode::LinearSolver::GMRES);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation("cellml_2.cellml", {{"KISAO:0000477", "GMRES"}}));
}

TEST(SerialiseSedTest, cvodeSolverWithBicgstabLinearSolver)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {document->simulations()[0]};
    const auto &solver {std::dynamic_pointer_cast<libOpenCOR::SolverCvode>(simulation->odeSolver())};

    solver->setLinearSolver(libOpenCOR::SolverCvode::LinearSolver::BICGSTAB);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation("cellml_2.cellml", {{"KISAO:0000477", "BiCGStab"}}));
}

TEST(SerialiseSedTest, cvodeSolverWithTfqmrLinearSolver)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {document->simulations()[0]};
    const auto &solver {std::dynamic_pointer_cast<libOpenCOR::SolverCvode>(simulation->odeSolver())};

    solver->setLinearSolver(libOpenCOR::SolverCvode::LinearSolver::TFQMR);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation("cellml_2.cellml", {{"KISAO:0000477", "TFQMR"}}));
}

TEST(SerialiseSedTest, cvodeSolverWithNoPreconditioner)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {document->simulations()[0]};
    const auto &solver {std::dynamic_pointer_cast<libOpenCOR::SolverCvode>(simulation->odeSolver())};

    solver->setPreconditioner(libOpenCOR::SolverCvode::Preconditioner::NO);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation("cellml_2.cellml", {{"KISAO:0000478", "No"}}));
}

TEST(SerialiseSedTest, cvodeSolverWithNoInterpolateSolution)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {document->simulations()[0]};
    const auto &solver {std::dynamic_pointer_cast<libOpenCOR::SolverCvode>(simulation->odeSolver())};

    solver->setInterpolateSolution(false);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), cvodeExpectedSerialisation("cellml_2.cellml", {{"KISAO:0000481", "false"}}));
}

TEST(SerialiseSedTest, kinsolSolverWithBandedLinearSolver)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/nla.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {document->simulations()[0]};
    const auto &solver {std::dynamic_pointer_cast<libOpenCOR::SolverKinsol>(simulation->nlaSolver())};

    solver->setLinearSolver(libOpenCOR::SolverKinsol::LinearSolver::BANDED);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), kinsolExpectedSerialisation({{"KISAO:0000477", "Banded"}}));
}

TEST(SerialiseSedTest, kinsolSolverWithGmresLinearSolver)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/nla.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {document->simulations()[0]};
    const auto &solver {std::dynamic_pointer_cast<libOpenCOR::SolverKinsol>(simulation->nlaSolver())};

    solver->setLinearSolver(libOpenCOR::SolverKinsol::LinearSolver::GMRES);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), kinsolExpectedSerialisation({{"KISAO:0000477", "GMRES"}}));
}

TEST(SerialiseSedTest, kinsolSolverWithBicgstabLinearSolver)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/nla.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {document->simulations()[0]};
    const auto &solver {std::dynamic_pointer_cast<libOpenCOR::SolverKinsol>(simulation->nlaSolver())};

    solver->setLinearSolver(libOpenCOR::SolverKinsol::LinearSolver::BICGSTAB);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), kinsolExpectedSerialisation({{"KISAO:0000477", "BiCGStab"}}));
}

TEST(SerialiseSedTest, kinsolSolverWithTfqmrLinearSolver)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/nla.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {document->simulations()[0]};
    const auto &solver {std::dynamic_pointer_cast<libOpenCOR::SolverKinsol>(simulation->nlaSolver())};

    solver->setLinearSolver(libOpenCOR::SolverKinsol::LinearSolver::TFQMR);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), kinsolExpectedSerialisation({{"KISAO:0000477", "TFQMR"}}));
}

TEST(SerialiseSedTest, oneStepSimulation)
{
    static const std::string EXPECTED_SERIALISATION {R"(<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
  </listOfModels>
  <listOfSimulations>
    <oneStep id="simulation1" step="1"/>
  </listOfSimulations>
  <listOfTasks>
    <task id="task1" modelReference="model1" simulationReference="simulation1"/>
  </listOfTasks>
</sedML>
)"};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};

    document->removeSimulation(document->simulations()[0]);

    auto simulation {libOpenCOR::SedOneStep::create(document)};

    document->addSimulation(simulation);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), EXPECTED_SERIALISATION);
}

TEST(SerialiseSedTest, analysisSimulation)
{
    static const std::string EXPECTED_SERIALISATION {R"(<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
  </listOfModels>
  <listOfSimulations>
    <analysis id="simulation1"/>
  </listOfSimulations>
  <listOfTasks>
    <task id="task1" modelReference="model1" simulationReference="simulation1"/>
  </listOfTasks>
</sedML>
)"};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};

    document->removeSimulation(document->simulations()[0]);

    auto simulation {libOpenCOR::SedAnalysis::create(document)};

    document->addSimulation(simulation);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), EXPECTED_SERIALISATION);
}

TEST(SerialiseSedTest, sedmlFile)
{
    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES {{
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: the model 'cellml_2.cellml' could not be found in the file manager. It has been automatically added to it."},
    }};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.sedml"))};
    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ_ISSUES(document, EXPECTED_ISSUES);
    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), libOpenCOR::textFileContents(libOpenCOR::resourcePath("api/sed/serialise/cellml_2.sedml")));
}

TEST(SerialiseSedTest, sedSimulation)
{
    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES {{
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: the solver 'KISAO:1234567' is not recognised. The CVODE solver will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | Forward Euler: the parameter 'KISAO:1234567' is not recognised. It will be ignored."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | Fourth-order Runge-Kutta: the step ('KISAO:0000483') cannot be equal to '-1.23'. It must be greater or equal to 0. A step of 1 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | Heun: the step ('KISAO:0000483') cannot be equal to 'nan'. It must be greater or equal to 0. A step of 1 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | Second-order Runge-Kutta: the step ('KISAO:0000483') cannot be equal to '1.23e456789'. It must be greater or equal to 0. A step of 1 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the parameter 'KISAO:1234567' is not recognised. It will be ignored."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the relative tolerance ('KISAO:0000209') cannot be equal to '-1e-03'. It must be greater or equal to 0. A relative tolerance of 1e-07 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the absolute tolerance ('KISAO:0000211') cannot be equal to '-1e-05'. It must be greater or equal to 0. An absolute tolerance of 1e-07 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the maximum number of steps ('KISAO:0000415') cannot be equal to '-369'. It must be greater than 0. A maximum number of steps of 500 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the maximum step ('KISAO:0000467') cannot be equal to '-0.01'. It must be greater or equal to 0. A maximum step of 0 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the upper half-bandwidth ('KISAO:0000479') cannot be equal to '-1'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the lower half-bandwidth ('KISAO:0000480') cannot be equal to '-2'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the relative tolerance ('KISAO:0000209') cannot be equal to 'NotANumber'. It must be greater or equal to 0. A relative tolerance of 1e-07 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the absolute tolerance ('KISAO:0000211') cannot be equal to 'NotANumber'. It must be greater or equal to 0. An absolute tolerance of 1e-07 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the maximum number of steps ('KISAO:0000415') cannot be equal to 'NotANumber'. It must be greater than 0. A maximum number of steps of 500 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the maximum step ('KISAO:0000467') cannot be equal to 'NotANumber'. It must be greater or equal to 0. A maximum step of 0 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the integration method ('KISAO:0000475') cannot be equal to 'Unknown'. It must be equal to 'BDF' or 'Adams-Moulton'. A BDF integration method will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the iteration type ('KISAO:0000476') cannot be equal to 'Unknown'. It must be equal to 'Functional' or 'Newton'. A Newton iteration type will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the preconditioner ('KISAO:0000478') cannot be equal to 'Unknown'. It must be equal to 'No' or 'Banded'. A Banded preconditioner will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the upper half-bandwidth ('KISAO:0000479') cannot be equal to 'NotANumber'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the lower half-bandwidth ('KISAO:0000480') cannot be equal to 'NotANumber'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the interpolate solution parameter ('KISAO:0000481') cannot be equal to 'True'. It must be equal to 'true' or 'false'. A value of true will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the relative tolerance ('KISAO:0000209') cannot be equal to '1.23e456789'. It must be greater or equal to 0. A relative tolerance of 1e-07 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the absolute tolerance ('KISAO:0000211') cannot be equal to '1.23e456789'. It must be greater or equal to 0. An absolute tolerance of 1e-07 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the maximum number of steps ('KISAO:0000415') cannot be equal to '1234567890123'. It must be greater than 0. A maximum number of steps of 500 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the maximum step ('KISAO:0000467') cannot be equal to '1.23e456789'. It must be greater or equal to 0. A maximum step of 0 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the upper half-bandwidth ('KISAO:0000479') cannot be equal to '1234567890123'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the lower half-bandwidth ('KISAO:0000480') cannot be equal to '1234567890123'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | CVODE: the linear solver ('KISAO:0000477') cannot be equal to 'Unknown'. It must be equal to 'Dense', 'Banded', 'Diagonal', 'GMRES', 'BiCGStab', or 'TFQMR'. A Dense linear solver will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | KINSOL: the parameter 'KISAO:1234567' is not recognised. It will be ignored."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | KINSOL: the maximum number of iterations ('KISAO:0000486') cannot be equal to '-123'. It must be greater than 0. A maximum number of iterations of 200 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | KINSOL: the upper half-bandwidth ('KISAO:0000479') cannot be equal to '-1'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | KINSOL: the lower half-bandwidth ('KISAO:0000480') cannot be equal to '-2'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | KINSOL: the maximum number of iterations ('KISAO:0000486') cannot be equal to 'NotANumber'. It must be greater than 0. A maximum number of iterations of 200 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | KINSOL: the upper half-bandwidth ('KISAO:0000479') cannot be equal to 'NotANumber'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | KINSOL: the lower half-bandwidth ('KISAO:0000480') cannot be equal to 'NotANumber'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | KINSOL: the maximum number of iterations ('KISAO:0000486') cannot be equal to '1234567890123'. It must be greater than 0. A maximum number of iterations of 200 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | KINSOL: the upper half-bandwidth ('KISAO:0000479') cannot be equal to '1234567890123'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | KINSOL: the lower half-bandwidth ('KISAO:0000480') cannot be equal to '1234567890123'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file | KINSOL: the linear solver ('KISAO:0000477') cannot be equal to 'Unknown'. It must be equal to 'Dense', 'Banded', 'GMRES', 'BiCGStab', or 'TFQMR'. A Dense linear solver will be used instead."},
    }};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/simulations.sedml"))};
    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ_ISSUES(document, EXPECTED_ISSUES);
    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), libOpenCOR::textFileContents(libOpenCOR::resourcePath("api/sed/serialise/simulations.sedml")));
}

TEST(SerialiseSedTest, roundTrip)
{
    for (int version {1}; version <= 4; ++version) {
        auto sedml {roundTripSedml(version)};
        auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

        file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

        auto document {libOpenCOR::SedDocument::create(file)};

        EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

        libOpenCOR::FileManager::instance().unmanage(file);
    }
}

TEST(SerialiseSedTest, roundTripWithModifiedUniformTimeCourse)
{
    for (int version {1}; version <= 4; ++version) {
        static const auto NEW_INITIAL_TIME {1.0};
        static const auto NEW_OUTPUT_START_TIME {2.0};
        static const auto NEW_OUTPUT_END_TIME {3.45};
        static const auto NEW_NUMBER_OF_STEPS {123};

        auto sedml {roundTripSedml(version)};
        auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

        file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

        auto document {libOpenCOR::SedDocument::create(file)};
        auto uniformTimeCourse {std::dynamic_pointer_cast<libOpenCOR::SedUniformTimeCourse>(document->simulation(0))};

        uniformTimeCourse->setInitialTime(NEW_INITIAL_TIME);
        uniformTimeCourse->setOutputStartTime(NEW_OUTPUT_START_TIME);
        uniformTimeCourse->setOutputEndTime(NEW_OUTPUT_END_TIME);
        uniformTimeCourse->setNumberOfSteps(NEW_NUMBER_OF_STEPS);

        const std::string numberOfSteps {(version < 4) ? "numberOfPoints" : "numberOfSteps"};
        const auto oldTimes {R"(initialTime="0" outputStartTime="0" outputEndTime="50" )" + numberOfSteps + R"(="50000")"};

        sedml.replace(sedml.find(oldTimes), oldTimes.size(), R"(initialTime="1" outputStartTime="2" outputEndTime="3.45" )" + numberOfSteps + R"(="123")");

        EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

        libOpenCOR::FileManager::instance().unmanage(file);
    }
}

TEST(SerialiseSedTest, roundTripWithUnsetUniformTimeCourseAttribute)
{
    static const std::string INITIAL_TIME {R"(initialTime="0" )"};

    auto sedml {roundTripSedml(4)};

    sedml.erase(sedml.find(INITIAL_TIME), INITIAL_TIME.size());

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    auto uniformTimeCourse {std::dynamic_pointer_cast<libOpenCOR::SedUniformTimeCourse>(document->simulation(0))};

    uniformTimeCourse->setOutputStartTime(std::numeric_limits<double>::quiet_NaN());

    static const std::string OUTPUT_START_TIME {R"(outputStartTime="0")"};

    sedml.replace(sedml.find(OUTPUT_START_TIME), OUTPUT_START_TIME.size(), R"(outputStartTime="NaN")");

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithModifiedOneStep)
{
    // Note: a one-step simulation is only available from SED-ML L1V2.

    for (int version {2}; version <= 4; ++version) {
        static const std::string UNIFORM_TIME_COURSE_END {"</uniformTimeCourse>"};
        static const auto NEW_STEP {3.45};

        auto sedml {roundTripSedml(version)};
        const std::string numberOfSteps {(version < 4) ? "numberOfPoints" : "numberOfSteps"};
        const auto uniformTimeCourse {R"(<uniformTimeCourse id="simulation" initialTime="0" outputStartTime="0" outputEndTime="50" )" + numberOfSteps + R"(="50000">)"};

        sedml.replace(sedml.find(uniformTimeCourse), uniformTimeCourse.size(), R"(<oneStep id="simulation" step="1">)");
        sedml.replace(sedml.find(UNIFORM_TIME_COURSE_END), UNIFORM_TIME_COURSE_END.size(), "</oneStep>");

        auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

        file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

        auto document {libOpenCOR::SedDocument::create(file)};

        EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

        auto oneStep {std::dynamic_pointer_cast<libOpenCOR::SedOneStep>(document->simulation(0))};

        oneStep->setStep(NEW_STEP);

        static const std::string STEP {R"(step="1")"};

        sedml.replace(sedml.find(STEP), STEP.size(), R"(step="3.45")");

        EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

        libOpenCOR::FileManager::instance().unmanage(file);
    }
}

namespace {

std::string roundTripSedmlWithAlgorithm(const std::string &pAlgorithm)
{
    static const std::string ALGORITHM {R"(      <algorithm kisaoID="KISAO:0000019"/>
)"};

    auto res {roundTripSedml(4)};

    res.replace(res.find(ALGORITHM), ALGORITHM.size(), pAlgorithm);

    return res;
}

} // namespace

TEST(SerialiseSedTest, roundTripWithModifiedAlgorithmParameters)
{
    static const auto NEW_MAXIMUM_NUMBER_OF_STEPS {123};
    static const auto NEW_MAXIMUM_STEP {0.1};

    auto sedml {roundTripSedmlWithAlgorithm(R"(      <algorithm kisaoID="KISAO:0000019">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000209" value="-1e-03"/>
          <algorithmParameter kisaoID="KISAO:0000415" value="369"/>
          <algorithmParameter kisaoID="KISAO:1234567" value="Unknown"/>
        </listOfAlgorithmParameters>
      </algorithm>
)")};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    auto cvode {std::dynamic_pointer_cast<libOpenCOR::SolverCvode>(document->simulation(0)->odeSolver())};

    cvode->setMaximumNumberOfSteps(NEW_MAXIMUM_NUMBER_OF_STEPS);
    cvode->setMaximumStep(NEW_MAXIMUM_STEP);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), roundTripSedmlWithAlgorithm(R"(      <algorithm kisaoID="KISAO:0000019">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000209" value="-1e-03"/>
          <algorithmParameter kisaoID="KISAO:0000415" value="123"/>
          <algorithmParameter kisaoID="KISAO:1234567" value="Unknown"/>
          <algorithmParameter kisaoID="KISAO:0000467" value="0.1"/>
        </listOfAlgorithmParameters>
      </algorithm>
)"));

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithModifiedUnrecognisedAlgorithm)
{
    // Check that an algorithm that is not recognised, in which case CVODE is used instead, is serialised as is unless a
    // property of CVODE gets modified, in which case it is replaced with CVODE.

    static const auto NEW_MAXIMUM_NUMBER_OF_STEPS {123};

    auto sedml {roundTripSedmlWithAlgorithm(R"(      <algorithm kisaoID="KISAO:0000088">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000209" value="1e-03"/>
          <algorithmParameter kisaoID="KISAO:1234567" value="Unknown"/>
        </listOfAlgorithmParameters>
      </algorithm>
)")};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    auto cvode {std::dynamic_pointer_cast<libOpenCOR::SolverCvode>(document->simulation(0)->odeSolver())};

    cvode->setMaximumNumberOfSteps(NEW_MAXIMUM_NUMBER_OF_STEPS);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), roundTripSedmlWithAlgorithm(R"(      <algorithm kisaoID="KISAO:0000019">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000209" value="0.001"/>
          <algorithmParameter kisaoID="KISAO:0000211" value="1e-07"/>
          <algorithmParameter kisaoID="KISAO:0000415" value="123"/>
          <algorithmParameter kisaoID="KISAO:0000467" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000475" value="BDF"/>
          <algorithmParameter kisaoID="KISAO:0000476" value="Newton"/>
          <algorithmParameter kisaoID="KISAO:0000477" value="Dense"/>
          <algorithmParameter kisaoID="KISAO:0000478" value="Banded"/>
          <algorithmParameter kisaoID="KISAO:0000479" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000480" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000481" value="true"/>
        </listOfAlgorithmParameters>
      </algorithm>
)"));

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithReplacedAlgorithm)
{
    static const auto STEP {0.01};

    auto sedml {roundTripSedml(4)};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto forwardEuler {libOpenCOR::SolverForwardEuler::create()};

    forwardEuler->setStep(STEP);

    document->simulation(0)->setOdeSolver(forwardEuler);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), roundTripSedmlWithAlgorithm(R"(      <algorithm kisaoID="KISAO:0000030">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000483" value="0.01"/>
        </listOfAlgorithmParameters>
      </algorithm>
)"));

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithRemovedAlgorithm)
{
    // Check that a simulation without an algorithm is serialised as is and that removing the solver of a simulation
    // removes its algorithm.

    static const std::string UNIFORM_TIME_COURSE_END {R"(">
    </uniformTimeCourse>)"};

    auto sedml {roundTripSedmlWithAlgorithm({})};

    sedml.replace(sedml.find(UNIFORM_TIME_COURSE_END), UNIFORM_TIME_COURSE_END.size(), R"("/>)");

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false);

    file->setContents(libOpenCOR::charArrayToUnsignedChars(roundTripSedml(4).c_str()));

    document = libOpenCOR::SedDocument::create(file);

    document->simulation(0)->setOdeSolver(nullptr);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

namespace {

std::string nlaAlgorithm(int pMaximumNumberOfIterations)
{
    return std::string(R"(      <nlaAlgorithm xmlns="https://opencor.ws/libopencor" kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000477" value="Dense"/>
          <algorithmParameter kisaoID="KISAO:0000479" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000480" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000486" value=")")
        .append(std::to_string(pMaximumNumberOfIterations))
        .append(R"("/>
        </listOfAlgorithmParameters>
      </nlaAlgorithm>
)");
}

} // namespace

TEST(SerialiseSedTest, roundTripWithNlaAlgorithm)
{
    static const std::string ALGORITHM {R"(      <algorithm kisaoID="KISAO:0000019"/>
)"};
    static const auto MAXIMUM_NUMBER_OF_ITERATIONS {123};
    static const auto NEW_MAXIMUM_NUMBER_OF_ITERATIONS {369};

    auto sedml {roundTripSedmlWithAlgorithm(ALGORITHM + nlaAlgorithm(MAXIMUM_NUMBER_OF_ITERATIONS))};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    auto simulation {document->simulation(0)};
    auto kinsol {std::dynamic_pointer_cast<libOpenCOR::SolverKinsol>(simulation->nlaSolver())};

    kinsol->setMaximumNumberOfIterations(NEW_MAXIMUM_NUMBER_OF_ITERATIONS);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), roundTripSedmlWithAlgorithm(ALGORITHM + nlaAlgorithm(NEW_MAXIMUM_NUMBER_OF_ITERATIONS)));

    simulation->setNlaSolver(nullptr);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), roundTripSedml(4));

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithNlaAlgorithmAndNoAlgorithm)
{
    // Check that an nlaAlgorithm element is used even if there is no algorithm element, in which case it is serialised
    // as an algorithm element since there is no ODE solver, and that it is not serialised if it gets removed.

    static const auto MAXIMUM_NUMBER_OF_ITERATIONS {123};
    static const std::string UNIFORM_TIME_COURSE_END {R"(">
    </uniformTimeCourse>)"};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(roundTripSedmlWithAlgorithm(nlaAlgorithm(MAXIMUM_NUMBER_OF_ITERATIONS)).c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto simulation {document->simulation(0)};
    auto kinsol {std::dynamic_pointer_cast<libOpenCOR::SolverKinsol>(simulation->nlaSolver())};

    EXPECT_EQ(simulation->odeSolver(), nullptr);
    GTEST_ASSERT_NE(kinsol, nullptr);
    EXPECT_EQ(kinsol->maximumNumberOfIterations(), MAXIMUM_NUMBER_OF_ITERATIONS);
    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), roundTripSedmlWithAlgorithm(R"(      <algorithm kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000477" value="Dense"/>
          <algorithmParameter kisaoID="KISAO:0000479" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000480" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000486" value="123"/>
        </listOfAlgorithmParameters>
      </algorithm>
)"));

    simulation->setNlaSolver(nullptr);

    auto sedml {roundTripSedmlWithAlgorithm({})};

    sedml.replace(sedml.find(UNIFORM_TIME_COURSE_END), UNIFORM_TIME_COURSE_END.size(), R"("/>)");

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithNlaAlgorithmAndUnusableId)
{
    // Check that an NLA solver is serialised with, and loaded for, the correct simulation, even if the id of that
    // simulation is missing, not unique, or contains characters that need escaping.

    static const std::string SIMULATION_START {R"(    <uniformTimeCourse id="simulation")"};
    static const std::string SIMULATION_END {R"( initialTime="0" outputStartTime="0" outputEndTime="50" numberOfSteps="50000">
      <algorithm kisaoID="KISAO:0000019"/>
)"};
    static const std::string END_TAG {"    </uniformTimeCourse>\n"};
    static const std::string SIMULATION {SIMULATION_START + SIMULATION_END + END_TAG};
    static const auto MAXIMUM_NUMBER_OF_ITERATIONS {123};

    for (const std::string id : {"", R"( id="simulation")", R"( id="a&amp;b&lt;c")"}) {
        const auto simulationStart {std::string("    <uniformTimeCourse").append(id).append(SIMULATION_END)};
        const auto simulation {std::string(simulationStart).append(END_TAG)};
        const auto simulationWithNlaAlgorithm {std::string(simulationStart).append(nlaAlgorithm(MAXIMUM_NUMBER_OF_ITERATIONS)).append(END_TAG)};
        auto sedml {roundTripSedml(4)};
        auto expectedSedml {sedml};

        sedml.replace(sedml.find(SIMULATION), SIMULATION.size(), std::string(simulation).append(simulation).append(simulation));
        expectedSedml.replace(expectedSedml.find(SIMULATION), SIMULATION.size(), std::string(simulation).append(simulationWithNlaAlgorithm).append(simulationWithNlaAlgorithm));

        auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

        file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

        auto document {libOpenCOR::SedDocument::create(file)};
        auto kinsol {libOpenCOR::SolverKinsol::create()};

        kinsol->setMaximumNumberOfIterations(MAXIMUM_NUMBER_OF_ITERATIONS);

        document->simulation(1)->setNlaSolver(kinsol);
        document->simulation(2)->setNlaSolver(kinsol);

        EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), expectedSedml);

        file->setContents(libOpenCOR::charArrayToUnsignedChars(expectedSedml.c_str()));

        document = libOpenCOR::SedDocument::create(file);

        EXPECT_EQ(document->simulation(0)->nlaSolver(), nullptr);

        for (size_t i {1}; i <= 2; ++i) {
            kinsol = std::dynamic_pointer_cast<libOpenCOR::SolverKinsol>(document->simulation(i)->nlaSolver());

            GTEST_ASSERT_NE(kinsol, nullptr);
            EXPECT_EQ(kinsol->maximumNumberOfIterations(), MAXIMUM_NUMBER_OF_ITERATIONS);
        }

        EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), expectedSedml);

        libOpenCOR::FileManager::instance().unmanage(file);
    }
}

TEST(SerialiseSedTest, roundTripWithNlaAlgorithmAndSedmlNamespacePrefix)
{
    // Check that an NLA solver is serialised with its simulation, even if the SED-ML namespace is also declared with a
    // prefix, be it before or after the default namespace.

    static const std::string ALGORITHM {R"(      <algorithm kisaoID="KISAO:0000019"/>
)"};
    static const std::string NAMESPACE {R"(xmlns="http://sed-ml.org/sed-ml/level1/version4")"};
    static const std::string PREFIXED_NAMESPACE {R"(xmlns:sed="http://sed-ml.org/sed-ml/level1/version4")"};
    static const auto MAXIMUM_NUMBER_OF_ITERATIONS {123};

    for (const auto &namespaces : {std::string(PREFIXED_NAMESPACE).append(" ").append(NAMESPACE), std::string(NAMESPACE).append(" ").append(PREFIXED_NAMESPACE)}) {
        auto sedml {roundTripSedmlWithAlgorithm(ALGORITHM + nlaAlgorithm(MAXIMUM_NUMBER_OF_ITERATIONS))};

        sedml.replace(sedml.find(NAMESPACE), NAMESPACE.size(), namespaces);

        auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

        file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

        auto document {libOpenCOR::SedDocument::create(file)};

        EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

        libOpenCOR::FileManager::instance().unmanage(file);
    }
}

TEST(SerialiseSedTest, nlaAlgorithmAndIgnoredElement)
{
    // Check that an NLA solver is loaded for the correct simulation, even if that simulation comes after an element
    // that is not a simulation and which is therefore ignored.

    static const std::string ALGORITHM {R"(      <algorithm kisaoID="KISAO:0000019"/>
)"};
    static const std::string LIST_OF_SIMULATIONS {"  <listOfSimulations>\n"};
    static const auto MAXIMUM_NUMBER_OF_ITERATIONS {123};

    auto sedml {roundTripSedmlWithAlgorithm(ALGORITHM + nlaAlgorithm(MAXIMUM_NUMBER_OF_ITERATIONS))};

    sedml.replace(sedml.find(LIST_OF_SIMULATIONS), LIST_OF_SIMULATIONS.size(), LIST_OF_SIMULATIONS + "    <unknown/>\n");

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    GTEST_ASSERT_EQ(document->simulationCount(), 1U);

    auto kinsol {std::dynamic_pointer_cast<libOpenCOR::SolverKinsol>(document->simulation(0)->nlaSolver())};

    GTEST_ASSERT_NE(kinsol, nullptr);
    EXPECT_EQ(kinsol->maximumNumberOfIterations(), MAXIMUM_NUMBER_OF_ITERATIONS);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, nlaAlgorithmAndNoNamespace)
{
    // Check that an nlaAlgorithm element, or any of its descendants, that has no namespace is ignored.

    static const std::string ALGORITHM {R"(      <algorithm kisaoID="KISAO:0000019"/>
)"};
    static const std::string NLA_ALGORITHM {R"(      <nlaAlgorithm xmlns="" kisaoID="KISAO:0000282"/>
)"};
    static const std::string LIST_OF_ALGORITHM_PARAMETERS {R"(      <nlaAlgorithm xmlns="https://opencor.ws/libopencor" kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters xmlns="">
          <algorithmParameter kisaoID="KISAO:0000486" value="123"/>
        </listOfAlgorithmParameters>
      </nlaAlgorithm>
)"};
    static const std::string ALGORITHM_PARAMETER {R"(      <nlaAlgorithm xmlns="https://opencor.ws/libopencor" kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters>
          <algorithmParameter xmlns="" kisaoID="KISAO:0000486" value="123"/>
        </listOfAlgorithmParameters>
      </nlaAlgorithm>
)"};
    static const auto DEFAULT_MAXIMUM_NUMBER_OF_ITERATIONS {200};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(roundTripSedmlWithAlgorithm(ALGORITHM + NLA_ALGORITHM).c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_NE(document->simulation(0)->odeSolver(), nullptr);
    EXPECT_EQ(document->simulation(0)->nlaSolver(), nullptr);

    for (const auto &nlaAlgorithm : {LIST_OF_ALGORITHM_PARAMETERS, ALGORITHM_PARAMETER}) {
        file->setContents(libOpenCOR::charArrayToUnsignedChars(roundTripSedmlWithAlgorithm(ALGORITHM + nlaAlgorithm).c_str()));

        document = libOpenCOR::SedDocument::create(file);

        auto kinsol {std::dynamic_pointer_cast<libOpenCOR::SolverKinsol>(document->simulation(0)->nlaSolver())};

        GTEST_ASSERT_NE(kinsol, nullptr);
        EXPECT_EQ(kinsol->maximumNumberOfIterations(), DEFAULT_MAXIMUM_NUMBER_OF_ITERATIONS);
    }

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithLegacyNlaSolver)
{
    // Check that an unchanged legacy NLA solver is serialised as is and that a changed one gets serialised as an
    // nlaAlgorithm element, with the legacy NLA solver being removed from the annotation, which itself gets removed if
    // it becomes empty, and that the legacy NLA solver also gets removed if we don't have an NLA solver anymore.

    static const std::string ALGORITHM {R"(      <algorithm kisaoID="KISAO:0000019"/>
)"};
    static const std::string LEGACY_NLA_SOLVER {R"(        <nlaSolver xmlns="http://www.opencor.ws/" name="KINSOL">
          <solverProperty id="MaximumNumberOfIterations" value="123"/>
        </nlaSolver>
)"};
    static const std::string OTHER_ANNOTATION {R"(        <test xmlns="https://opencor.ws/test">Some annotation.</test>
        <test xmlns="http://www.opencor.ws/">Some OpenCOR annotation.</test>
)"};
    static const auto NEW_MAXIMUM_NUMBER_OF_ITERATIONS {369};

    for (const auto *otherAnnotation : {"", OTHER_ANNOTATION.c_str()}) {
        auto sedml {roundTripSedmlWithAlgorithm(std::string("      <annotation>\n").append(LEGACY_NLA_SOLVER).append(otherAnnotation).append("      </annotation>\n").append(ALGORITHM))};
        auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

        file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

        auto document {libOpenCOR::SedDocument::create(file)};

        EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

        auto simulation {document->simulation(0)};
        auto kinsol {std::dynamic_pointer_cast<libOpenCOR::SolverKinsol>(simulation->nlaSolver())};
        auto annotation {std::string(otherAnnotation).empty() ?
                             std::string {} :
                             "      <annotation>\n" + std::string(otherAnnotation) + "      </annotation>\n"};

        kinsol->setMaximumNumberOfIterations(NEW_MAXIMUM_NUMBER_OF_ITERATIONS);

        EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), roundTripSedmlWithAlgorithm(annotation + ALGORITHM + nlaAlgorithm(NEW_MAXIMUM_NUMBER_OF_ITERATIONS)));

        simulation->setNlaSolver(nullptr);

        EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), roundTripSedmlWithAlgorithm(annotation + ALGORITHM));

        libOpenCOR::FileManager::instance().unmanage(file);
    }
}

TEST(SerialiseSedTest, roundTripWithIgnoredLegacyNlaSolver)
{
    // Check that a legacy NLA solver that is ignored, because there is an nlaAlgorithm element, is serialised as is
    // unless we don't have an NLA solver anymore, in which case it gets removed.

    static const std::string ALGORITHM {R"(      <algorithm kisaoID="KISAO:0000019"/>
)"};
    static const std::string ANNOTATION {R"(      <annotation>
        <nlaSolver xmlns="http://www.opencor.ws/" name="KINSOL">
          <solverProperty id="MaximumNumberOfIterations" value="77"/>
        </nlaSolver>
      </annotation>
)"};
    static const auto MAXIMUM_NUMBER_OF_ITERATIONS {123};
    static const auto NEW_MAXIMUM_NUMBER_OF_ITERATIONS {369};

    auto sedml {roundTripSedmlWithAlgorithm(ANNOTATION + ALGORITHM + nlaAlgorithm(MAXIMUM_NUMBER_OF_ITERATIONS))};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    auto simulation {document->simulation(0)};
    auto kinsol {std::dynamic_pointer_cast<libOpenCOR::SolverKinsol>(simulation->nlaSolver())};

    kinsol->setMaximumNumberOfIterations(NEW_MAXIMUM_NUMBER_OF_ITERATIONS);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), roundTripSedmlWithAlgorithm(ANNOTATION + ALGORITHM + nlaAlgorithm(NEW_MAXIMUM_NUMBER_OF_ITERATIONS)));

    simulation->setNlaSolver(nullptr);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), roundTripSedmlWithAlgorithm(ALGORITHM));

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, ignoredLegacyNlaSolverAndOdeSolver)
{
    // Check that a legacy NLA solver that is ignored, because the algorithm is an NLA solver or because there is no
    // algorithm, is not used when loading a serialised document that has an ODE solver, but no NLA solver.

    static const std::string ANNOTATION {R"(      <annotation>
        <nlaSolver xmlns="http://www.opencor.ws/" name="KINSOL"/>
      </annotation>
)"};
    static const std::string NLA_ALGORITHM {R"(      <algorithm kisaoID="KISAO:0000282"/>
)"};

    for (const auto *algorithm : {"", NLA_ALGORITHM.c_str()}) {
        auto sedml {roundTripSedmlWithAlgorithm(ANNOTATION + algorithm)};
        auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

        file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

        auto document {libOpenCOR::SedDocument::create(file)};

        EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

        auto simulation {document->simulation(0)};

        simulation->setOdeSolver(libOpenCOR::SolverCvode::create());
        simulation->setNlaSolver(nullptr);

        file->setContents(libOpenCOR::charArrayToUnsignedChars(document->serialise(libOpenCOR::RESOURCE_LOCATION).c_str()));

        document = libOpenCOR::SedDocument::create(file);
        simulation = document->simulation(0);

        EXPECT_NE(simulation->odeSolver(), nullptr);
        EXPECT_EQ(simulation->nlaSolver(), nullptr);

        libOpenCOR::FileManager::instance().unmanage(file);
    }
}

TEST(SerialiseSedTest, roundTripWithNoLegacyNlaSolver)
{
    // Check that an annotation that has no legacy NLA solver, be it empty or not, is serialised as is.

    static const std::string ALGORITHM {R"(      <algorithm kisaoID="KISAO:0000019"/>
)"};
    static const std::string EMPTY_ANNOTATION {"      <annotation/>\n"};
    static const std::string OTHER_ANNOTATION {R"(      <annotation>
        <test xmlns="https://opencor.ws/test">Some annotation.</test>
      </annotation>
)"};

    for (const auto &annotation : {EMPTY_ANNOTATION, OTHER_ANNOTATION}) {
        auto sedml {roundTripSedmlWithAlgorithm(annotation + ALGORITHM)};
        auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

        file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

        auto document {libOpenCOR::SedDocument::create(file)};

        EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

        libOpenCOR::FileManager::instance().unmanage(file);
    }
}

namespace {

std::string roundTripSedmlWithModel(const std::string &pSource, const std::string &pListOfChanges)
{
    static const std::string SOURCE {R"(source="cellml_2.cellml")"};
    static const std::string MODEL_END {R"(      </notes>
    </model>)"};

    auto res {roundTripSedml(4)};

    res.replace(res.find(SOURCE), SOURCE.size(), R"(source=")" + pSource + R"(")");
    res.replace(res.find(MODEL_END), MODEL_END.size(), "      </notes>\n" + pListOfChanges + "    </model>");

    return res;
}

} // namespace

TEST(SerialiseSedTest, roundTripWithModifiedModelChanges)
{
    auto sedml {roundTripSedmlWithModel("cellml_2.cellml", R"(      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="1"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;y&apos;]" newValue="2"/>
        <removeXML target="/cellml:model/cellml:component[@name=&apos;other&apos;]"/>
      </listOfChanges>
)")};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    auto model {document->model(0)};
    auto change {std::dynamic_pointer_cast<libOpenCOR::SedChangeAttribute>(model->change(0))};

    change->setVariableName("w");
    change->setNewValue("3");

    model->removeChange(model->change(1));
    model->addChange(libOpenCOR::SedChangeAttribute::create("main", "z", "4"));

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), roundTripSedmlWithModel("cellml_2.cellml", R"(      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;w&apos;]" newValue="3"/>
        <removeXML target="/cellml:model/cellml:component[@name=&apos;other&apos;]"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;z&apos;]" newValue="4"/>
      </listOfChanges>
)"));

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithReorderedModelChanges)
{
    // Check that the order of our changes is kept, with a change that we don't support being kept where it is.

    auto sedml {roundTripSedmlWithModel("cellml_2.cellml", R"(      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="1"/>
        <removeXML target="/cellml:model/cellml:component[@name=&apos;other&apos;]"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="2"/>
      </listOfChanges>
)")};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto model {document->model(0)};
    auto change1 {model->change(0)};
    auto change2 {model->change(1)};

    EXPECT_TRUE(model->removeAllChanges());
    EXPECT_TRUE(model->addChange(change2));
    EXPECT_TRUE(model->addChange(libOpenCOR::SedChangeAttribute::create("main", "x", "3")));
    EXPECT_TRUE(model->addChange(change1));

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), roundTripSedmlWithModel("cellml_2.cellml", R"(      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="2"/>
        <removeXML target="/cellml:model/cellml:component[@name=&apos;other&apos;]"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="3"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="1"/>
      </listOfChanges>
)"));

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithModelSource)
{
    // Check that a model source that still refers to the model, when resolved against the base path, is serialised as
    // is and that it is otherwise serialised relative to the base path.

    auto sedml {roundTripSedmlWithModel("./cellml_2.cellml", {})};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);
    EXPECT_EQ(document->serialise(libOpenCOR::resourcePath("api")), roundTripSedmlWithModel("../cellml_2.cellml", {}));

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithModelSourceAndEmptyBasePath)
{
    // Check that, without a base path, a relative model source is serialised as an absolute one, even if the model is
    // in the current working directory.

    auto directory {libOpenCOR::pathToString(std::filesystem::current_path())};
    auto modelFile {libOpenCOR::File::create(directory + "/cellml_2.cellml", false)};

    modelFile->setContents(libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str()));

    auto file {libOpenCOR::File::create(directory + "/my_round_trip.sedml", false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(roundTripSedmlWithModel("cellml_2.cellml", {}).c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

#ifdef BUILDING_ON_WINDOWS
    EXPECT_EQ(document->serialise(""), roundTripSedmlWithModel(std::string("file:///").append(libOpenCOR::forwardSlashPath(modelFile->path())), {}));
#else
    EXPECT_EQ(document->serialise(""), roundTripSedmlWithModel(std::string("file://").append(modelFile->path()), {}));
#endif

    libOpenCOR::FileManager::instance().unmanage(file);
    libOpenCOR::FileManager::instance().unmanage(modelFile);
}

TEST(SerialiseSedTest, roundTripWithRemoteModelSource)
{
    // Check that a model source that still refers to a remote model, when resolved against the base path, is serialised
    // as is and that it is otherwise serialised as the URL of the model (e.g. when it gets resolved to a local file).

    auto cellmlFile {libOpenCOR::File::create("https://example.com/cellml_2.cellml", false)};

    cellmlFile->setContents(libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str()));

    auto sedml {roundTripSedml(4)};
    auto file {libOpenCOR::File::create("https://example.com/my_round_trip.sedml", false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise("https://example.com/"), sedml);
    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), roundTripSedmlWithModel("https://example.com/cellml_2.cellml", {}));

    libOpenCOR::FileManager::instance().unmanage(file);
}

namespace {

std::string replaceAll(std::string pString, const std::string &pFrom, const std::string &pTo)
{
    for (auto pos {pString.find(pFrom)}; pos != std::string::npos; pos = pString.find(pFrom, pos + pTo.size())) {
        pString.replace(pos, pFrom.size(), pTo);
    }

    return pString;
}

} // namespace

TEST(SerialiseSedTest, roundTripWithDataDescriptionSource)
{
    // Check that the source of a data description that still refers to the same file, when resolved against the base
    // path, is serialised as is and that it is otherwise serialised relative to the base path.

    static const std::string LIST_OF_MODELS {"  <listOfModels>\n"};
    static const std::string LIST_OF_DATA_DESCRIPTIONS {R"(  <listOfDataDescriptions>
    <dataDescription id="dataDescription1" source="./data.csv"/>
    <dataDescription id="dataDescription2" source="https://example.com/data.csv"/>
    <dataDescription id="dataDescription3" source="urn:some:data"/>
    <dataDescription id="dataDescription4"/>
  </listOfDataDescriptions>
)"};

    auto sedml {replaceAll(roundTripSedml(4), LIST_OF_MODELS, LIST_OF_DATA_DESCRIPTIONS + LIST_OF_MODELS)};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    sedml = replaceAll(sedml, "./data.csv", "../data.csv");
    sedml = replaceAll(sedml, R"("cellml_2.cellml")", R"("../cellml_2.cellml")");

    EXPECT_EQ(document->serialise(libOpenCOR::resourcePath("api")), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithElementNamespaces)
{
    // Check that the namespaces that are declared on an element other than the root element are serialised, including
    // when a prefix is bound to different namespaces, and that this is still the case when a simulation is modified and
    // a model is removed.

    static const std::string ROOT_NAMESPACE {R"( xmlns:cellml="http://www.cellml.org/cellml/2.0#")"};
    static const std::string MODEL_END {"    </model>\n"};
    static const std::string CHANGES_AND_MODEL_END {R"(      <listOfChanges>
        <changeAttribute xmlns:cellml="http://www.cellml.org/cellml/2.0#" id="change" target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;sigma&apos;]/@initial_value" newValue="123"/>
      </listOfChanges>
    </model>
)"};
    static const std::string VARIABLE {R"(        <variable id="variable" target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;t&apos;]" taskReference="task"/>
)"};
    static const std::string VARIABLES {R"(        <variable xmlns:cellml="http://www.cellml.org/cellml/2.0#" xmlns:other="https://example.com/?a=1&amp;b=2" id="variable" target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;t&apos;]" taskReference="task"/>
        <variable xmlns:cellml="http://www.cellml.org/cellml/1.1#" id="variable2" metaid="metaVariable2" target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" taskReference="task"/>
)"};

    auto sedml {replaceAll(roundTripSedml(4), ROOT_NAMESPACE, {})};

    sedml = replaceAll(sedml, MODEL_END, CHANGES_AND_MODEL_END);
    sedml = replaceAll(sedml, VARIABLE, VARIABLES);

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    std::dynamic_pointer_cast<libOpenCOR::SedUniformTimeCourse>(document->simulation(0))->setOutputEndTime(100.0);

    EXPECT_TRUE(document->removeModel(document->model(0)));

    sedml = replaceAll(sedml, R"(outputEndTime="50")", R"(outputEndTime="100")");

    auto listOfModelsPos {sedml.find("  <listOfModels>")};

    sedml.erase(listOfModelsPos, sedml.find("  <listOfSimulations>") - listOfModelsPos);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithModifiedIds)
{
    // Check that modified ids, including swapped ones, are serialised along with the references to them.

    auto sedml {roundTripSedml(4)};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto model {document->model(0)};
    auto simulation {document->simulation(0)};

    EXPECT_TRUE(model->setId("temporary"));
    EXPECT_TRUE(simulation->setId("model"));
    EXPECT_TRUE(model->setId("simulation"));
    EXPECT_TRUE(document->task(0)->setId("myTask"));

    sedml = replaceAll(sedml, R"(model id="model")", R"(model id="simulation")");
    sedml = replaceAll(sedml, R"(uniformTimeCourse id="simulation")", R"(uniformTimeCourse id="model")");
    sedml = replaceAll(sedml, R"(task id="task" modelReference="model" simulationReference="simulation")",
                       R"(task id="myTask" modelReference="simulation" simulationReference="model")");
    sedml = replaceAll(sedml, R"(taskReference="task")", R"(taskReference="myTask")");

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithDerivedModel)
{
    // Check that the source of a model that is derived from another model is serialised as is, whatever the base path,
    // and that it still refers to that other model if the id of that other model gets modified.

    static const std::string MODEL_END {"    </model>\n"};

    auto sedml {replaceAll(roundTripSedml(4), MODEL_END, MODEL_END + R"(    <model id="derivedModel" language="urn:sedml:language:cellml" source="#model"/>
    <model id="modelWithNoSource" language="urn:sedml:language:cellml"/>
)")};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);
    EXPECT_EQ(document->serialise(libOpenCOR::resourcePath("api")), replaceAll(sedml, R"("cellml_2.cellml")", R"("../cellml_2.cellml")"));

    EXPECT_TRUE(document->model(0)->setId("myModel"));

    sedml = replaceAll(sedml, R"("model")", R"("myModel")");
    sedml = replaceAll(sedml, R"("#model")", R"("#myModel")");

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithDerivedModelUsingBareId)
{
    // Check that the source of a model that is derived from another model using the bare id of that other model (i.e.
    // "model" rather than "#model"), as is the case in SED-ML L1V1 to L1V3, is serialised as is, whatever the base
    // path, and that it still refers to that other model if the id of that other model gets modified. On the other
    // hand, a source that is the id of its own model or that is not the id of a model is a file name.

    static const std::string MODEL_END {"    </model>\n"};

    for (auto version {1}; version <= 3; ++version) {
        auto sedml {replaceAll(roundTripSedml(version), MODEL_END, MODEL_END + R"(    <model id="derivedModel" language="urn:sedml:language:cellml" source="model"/>
    <model id="otherModel" language="urn:sedml:language:cellml" source="otherModel"/>
    <model id="yetAnotherModel" language="urn:sedml:language:cellml" source="unknownModel"/>
)")};
        auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

        file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

        auto document {libOpenCOR::SedDocument::create(file)};
        auto apiSedml {replaceAll(sedml, R"("cellml_2.cellml")", R"("../cellml_2.cellml")")};

        apiSedml = replaceAll(apiSedml, R"(source="otherModel")", R"(source="../otherModel")");
        apiSedml = replaceAll(apiSedml, R"("unknownModel")", R"("../unknownModel")");

        EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);
        EXPECT_EQ(document->serialise(libOpenCOR::resourcePath("api")), apiSedml);

        EXPECT_TRUE(document->model(0)->setId("myModel"));
        EXPECT_TRUE(document->model(2)->setId("myOtherModel"));

        sedml = replaceAll(sedml, R"("model")", R"("myModel")");
        sedml = replaceAll(sedml, R"(id="otherModel")", R"(id="myOtherModel")");

        EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

        libOpenCOR::FileManager::instance().unmanage(file);
    }
}

TEST(SerialiseSedTest, roundTripWithInvalidId)
{
    // Check that an invalid id, which we couldn't use, is serialised as is unless it gets modified.

    auto sedml {replaceAll(roundTripSedml(4), R"("model")", R"("my model")")};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    EXPECT_TRUE(document->model(0)->setId("myModel"));

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), replaceAll(sedml, R"("my model")", R"("myModel")"));

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithAddedObjects)
{
    // Check that added models, simulations, and tasks are serialised.

    auto sedml {roundTripSedml(4)};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto model {libOpenCOR::SedModel::create(document, document->model(0)->file())};
    auto uniformTimeCourse {libOpenCOR::SedUniformTimeCourse::create(document)};

    model->addChange(libOpenCOR::SedChangeAttribute::create("main", "x", "1"));

    uniformTimeCourse->setOdeSolver(libOpenCOR::SolverForwardEuler::create());

    document->addModel(model);
    document->addSimulation(uniformTimeCourse);
    document->addSimulation(libOpenCOR::SedOneStep::create(document));
    document->addSimulation(libOpenCOR::SedSteadyState::create(document));
    document->addSimulation(libOpenCOR::SedAnalysis::create(document));
    document->addTask(libOpenCOR::SedTask::create(document, model, uniformTimeCourse));

    sedml = replaceAll(sedml, R"(    </model>
  </listOfModels>)",
                       R"(    </model>
    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml">
      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="1"/>
      </listOfChanges>
    </model>
  </listOfModels>)");
    sedml = replaceAll(sedml, R"(    </uniformTimeCourse>
  </listOfSimulations>)",
                       R"(    </uniformTimeCourse>
    <uniformTimeCourse id="simulation1" initialTime="0" outputStartTime="0" outputEndTime="1000" numberOfSteps="1000">
      <algorithm kisaoID="KISAO:0000030">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000483" value="1"/>
        </listOfAlgorithmParameters>
      </algorithm>
    </uniformTimeCourse>
    <oneStep id="simulation2" step="1"/>
    <steadyState id="simulation3"/>
    <analysis id="simulation4"/>
  </listOfSimulations>)");
    sedml = replaceAll(sedml, R"(simulationReference="simulation"/>
  </listOfTasks>)",
                       R"(simulationReference="simulation"/>
    <task id="task2" modelReference="model1" simulationReference="simulation1"/>
  </listOfTasks>)");

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithReorderedObjects)
{
    // Check that the order of our models, simulations, and tasks is kept, including when a simulation needs an
    // nlaAlgorithm element.

    static const std::string LIST_OF_MODELS {"  <listOfModels>\n"};
    static const std::string LIST_OF_SIMULATIONS {"  <listOfSimulations>\n"};
    static const std::string LIST_OF_TASKS {"  <listOfTasks>\n"};
    static const std::string ALGORITHM {R"(      <algorithm kisaoID="KISAO:0000019"/>
)"};
    static const auto MAXIMUM_NUMBER_OF_ITERATIONS {123};

    auto sedml {roundTripSedml(4)};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto model {document->model(0)};
    auto simulation {document->simulation(0)};
    auto task {document->task(0)};
    auto newModel {libOpenCOR::SedModel::create(document, model->file())};
    auto newSimulation {libOpenCOR::SedSteadyState::create(document)};
    auto kinsol {libOpenCOR::SolverKinsol::create()};

    kinsol->setMaximumNumberOfIterations(MAXIMUM_NUMBER_OF_ITERATIONS);

    simulation->setNlaSolver(kinsol);

    EXPECT_TRUE(document->addModel(newModel));
    EXPECT_TRUE(document->removeModel(model));
    EXPECT_TRUE(document->addModel(model));
    EXPECT_TRUE(document->addSimulation(newSimulation));
    EXPECT_TRUE(document->removeSimulation(simulation));
    EXPECT_TRUE(document->addSimulation(simulation));
    EXPECT_TRUE(document->addTask(libOpenCOR::SedTask::create(document, newModel, newSimulation)));
    EXPECT_TRUE(document->removeTask(task));
    EXPECT_TRUE(document->addTask(task));

    sedml = replaceAll(sedml, LIST_OF_MODELS, LIST_OF_MODELS + R"(    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
)");
    sedml = replaceAll(sedml, LIST_OF_SIMULATIONS, LIST_OF_SIMULATIONS + R"(    <steadyState id="simulation1"/>
)");
    sedml = replaceAll(sedml, ALGORITHM, ALGORITHM + nlaAlgorithm(MAXIMUM_NUMBER_OF_ITERATIONS));
    sedml = replaceAll(sedml, LIST_OF_TASKS, LIST_OF_TASKS + R"(    <task id="task2" modelReference="model1" simulationReference="simulation1"/>
)");

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithRemovedObjects)
{
    // Check that removed models, simulations, and tasks are not serialised anymore, but that the libSEDML objects that
    // reference them are kept as is.

    auto sedml {roundTripSedml(4)};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_TRUE(document->removeTask(document->task(0)));
    EXPECT_TRUE(document->removeSimulation(document->simulation(0)));
    EXPECT_TRUE(document->removeModel(document->model(0)));

    sedml = replaceAll(sedml, R"(  <listOfModels>
    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml">
      <notes>
        <p xmlns="http://www.w3.org/1999/xhtml">Some model notes.</p>
      </notes>
    </model>
  </listOfModels>
  <listOfSimulations>
    <uniformTimeCourse id="simulation" initialTime="0" outputStartTime="0" outputEndTime="50" numberOfSteps="50000">
      <algorithm kisaoID="KISAO:0000019"/>
    </uniformTimeCourse>
  </listOfSimulations>
  <listOfTasks>
    <task id="task" modelReference="model" simulationReference="simulation"/>
  </listOfTasks>
)",
                       {});

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithModifiedTask)
{
    // Check that the model and simulation references of a modified task are serialised.

    auto sedml {roundTripSedml(4)};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto task {std::dynamic_pointer_cast<libOpenCOR::SedTask>(document->task(0))};
    auto model {libOpenCOR::SedModel::create(document, document->model(0)->file())};

    document->addModel(model);

    task->setModel(model);
    task->setSimulation(nullptr);

    sedml = replaceAll(sedml, R"(    </model>
  </listOfModels>)",
                       R"(    </model>
    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
  </listOfModels>)");
    sedml = replaceAll(sedml, R"(<task id="task" modelReference="model" simulationReference="simulation"/>)",
                       R"(<task id="task" modelReference="model1"/>)");

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithImplicitTask)
{
    // Check that the task that we create when there is no task to populate it from is only serialised once it has been
    // modified and not anymore once it has been removed.

    auto sedml {replaceAll(roundTripSedml(4), R"(  <listOfTasks>
    <task id="task" modelReference="model" simulationReference="simulation"/>
  </listOfTasks>
)",
                           "")};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    auto task {document->task(0)};

    EXPECT_TRUE(task->setId("myTask"));

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), replaceAll(sedml, "  <listOfDataGenerators>", R"(  <listOfTasks>
    <task id="myTask" modelReference="model" simulationReference="simulation"/>
  </listOfTasks>
  <listOfDataGenerators>)"));

    EXPECT_TRUE(document->removeTask(task));

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithModifiedImplicitTask)
{
    // Check that the task that we create when there is no task to populate it from is serialised once its model or its
    // simulation has been modified.

    auto sedml {replaceAll(roundTripSedml(4), R"(  <listOfTasks>
    <task id="task" modelReference="model" simulationReference="simulation"/>
  </listOfTasks>
)",
                           "")};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto task {std::dynamic_pointer_cast<libOpenCOR::SedTask>(document->task(0))};

    task->setSimulation(nullptr);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), replaceAll(sedml, "  <listOfDataGenerators>", R"(  <listOfTasks>
    <task id="task1" modelReference="model"/>
  </listOfTasks>
  <listOfDataGenerators>)"));

    task->setModel(nullptr);
    task->setSimulation(document->simulation(0));

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), replaceAll(sedml, "  <listOfDataGenerators>", R"(  <listOfTasks>
    <task id="task1" simulationReference="simulation"/>
  </listOfTasks>
  <listOfDataGenerators>)"));

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithImplicitTaskAndAddedObjects)
{
    // Check that the task that we create when there is no task to populate it from is also serialised once a model, a
    // simulation, or a task has been added to the document and not anymore once it has been removed.

    static const std::string MODELS_END {"  </listOfModels>\n"};
    static const std::string NEW_MODEL {R"(    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
)"};
    static const std::string SIMULATIONS_END {"  </listOfSimulations>\n"};
    static const std::string NEW_SIMULATION {R"(    <steadyState id="simulation1"/>
)"};
    static const std::string TASKS_START {"  <listOfTasks>\n"};
    static const std::string TASKS_END {"  </listOfTasks>\n"};
    static const std::string IMPLICIT_TASK {R"(    <task id="task1" modelReference="model" simulationReference="simulation"/>
)"};
    static const std::string NEW_TASK {R"(    <task id="task2" modelReference="model" simulationReference="simulation1"/>
)"};

    auto sedml {replaceAll(roundTripSedml(4), R"(  <listOfTasks>
    <task id="task" modelReference="model" simulationReference="simulation"/>
  </listOfTasks>
)",
                           "")};
    auto sedmlWithTask {replaceAll(sedml, SIMULATIONS_END, SIMULATIONS_END + TASKS_START + IMPLICIT_TASK + TASKS_END)};
    auto sedmlWithSimulation {replaceAll(sedmlWithTask, SIMULATIONS_END, NEW_SIMULATION + SIMULATIONS_END)};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto model {libOpenCOR::SedModel::create(document, document->model(0)->file())};

    EXPECT_TRUE(document->addModel(model));

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), replaceAll(sedmlWithTask, MODELS_END, NEW_MODEL + MODELS_END));

    EXPECT_TRUE(document->removeModel(model));

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    auto simulation {libOpenCOR::SedSteadyState::create(document)};

    EXPECT_TRUE(document->addSimulation(simulation));

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedmlWithSimulation);

    auto task {libOpenCOR::SedTask::create(document, document->model(0), simulation)};

    EXPECT_TRUE(document->addTask(task));

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), replaceAll(sedmlWithSimulation, TASKS_END, NEW_TASK + TASKS_END));

    EXPECT_TRUE(document->removeSimulation(simulation));

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), replaceAll(sedmlWithTask, TASKS_END, NEW_TASK + TASKS_END));

    EXPECT_TRUE(document->removeTask(task));

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithTaskReferencingRemovedObjects)
{
    // Check that a task references a model or a simulation that is not in the document anymore using the id of the
    // libSEDML object to which it was linked, if any, or using its own id, otherwise.

    auto sedml {roundTripSedml(4)};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto task {std::dynamic_pointer_cast<libOpenCOR::SedTask>(document->task(0))};
    auto model {libOpenCOR::SedModel::create(document, document->model(0)->file())};

    document->addModel(model);

    task->setModel(model);

    EXPECT_TRUE(document->removeModel(model));
    EXPECT_TRUE(document->removeSimulation(document->simulation(0)));

    sedml = replaceAll(sedml, R"(  <listOfSimulations>
    <uniformTimeCourse id="simulation" initialTime="0" outputStartTime="0" outputEndTime="50" numberOfSteps="50000">
      <algorithm kisaoID="KISAO:0000019"/>
    </uniformTimeCourse>
  </listOfSimulations>
)",
                       {});
    sedml = replaceAll(sedml, R"(<task id="task" modelReference="model" simulationReference="simulation"/>)",
                       R"(<task id="task" modelReference="model1" simulationReference="simulation"/>)");

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithSeveralTasks)
{
    // Check that our task is linked to the task that references our model and simulation, even if it is not the first
    // task, and that only that task is not serialised anymore once our task has been removed.

    static const std::string TASK {R"(    <task id="task" modelReference="model" simulationReference="simulation"/>
)"};
    static const std::string OTHER_TASK {R"(    <task id="otherTask" modelReference="otherModel" simulationReference="simulation"/>
)"};

    auto sedml {replaceAll(roundTripSedml(4), TASK, OTHER_TASK + TASK)};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    EXPECT_TRUE(document->removeTask(document->task(0)));

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), replaceAll(sedml, TASK, {}));

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithUnmodelledIds)
{
    // Check that the id of an element that we don't model (e.g. an ignored model, a task, a data generator, or an
    // output) is not given to an added object, be it by us or by the user.

    static const std::string MODEL_END {"    </model>\n"};
    static const std::string IGNORED_MODEL {R"(    <model id="model1" language="urn:sedml:language:cellml" source="urn:miriam:biomodels.db:BIOMD0000000012"/>
)"};
    static const std::string NEW_MODEL {R"(    <model id="model2" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
)"};
    static const std::string TASK {R"(    <task id="task" modelReference="model" simulationReference="simulation"/>
)"};
    static const std::string OTHER_TASK {R"(    <task id="task1" modelReference="otherModel" simulationReference="simulation"/>
)"};
    static const std::string NEW_TASK {R"(    <task id="task2" modelReference="model2" simulationReference="simulation"/>
)"};

    auto sedml {replaceAll(roundTripSedml(4), MODEL_END, MODEL_END + IGNORED_MODEL)};

    sedml = replaceAll(sedml, TASK, TASK + OTHER_TASK);

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto model {libOpenCOR::SedModel::create(document, document->model(0)->file())};
    auto task {libOpenCOR::SedTask::create(document, model, document->simulation(0))};

    EXPECT_EQ(model->id(), "model2");
    EXPECT_EQ(task->id(), "task2");

    for (const auto &id : std::vector<std::string> {"model1", "task", "task1", "dataGenerator", "variable", "report", "dataSet"}) {
        EXPECT_TRUE(model->isDuplicateId(id));
        EXPECT_FALSE(model->setId(id));
        EXPECT_EQ(model->id(), "model2");
    }

    EXPECT_TRUE(document->addModel(model));
    EXPECT_TRUE(document->addTask(task));

    sedml = replaceAll(sedml, IGNORED_MODEL, IGNORED_MODEL + NEW_MODEL);
    sedml = replaceAll(sedml, OTHER_TASK, OTHER_TASK + NEW_TASK);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithImplicitTaskAndUnmodelledId)
{
    // Check that the task that we create when there is no task to populate it from is not given the id of a task that
    // we don't model.

    static const std::string TASK {R"(    <task id="task" modelReference="model" simulationReference="simulation"/>
)"};
    static const std::string OTHER_TASK {R"(    <task id="task1" modelReference="otherModel" simulationReference="simulation"/>
)"};
    static const std::string NEW_TASK {R"(    <task id="task2" modelReference="model"/>
)"};

    auto sedml {replaceAll(roundTripSedml(4), TASK, OTHER_TASK)};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto task {std::dynamic_pointer_cast<libOpenCOR::SedTask>(document->task(0))};

    EXPECT_EQ(task->id(), "task2");
    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    task->setSimulation(nullptr);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), replaceAll(sedml, OTHER_TASK, OTHER_TASK + NEW_TASK));

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithLinkedTaskId)
{
    // Check that the id of the task to which our task is linked can only be given to our task, even though our task has
    // another id.

    auto sedml {roundTripSedml(4)};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto task {document->task(0)};
    auto otherTask {libOpenCOR::SedTask::create(document, document->model(0), document->simulation(0))};

    EXPECT_EQ(task->id(), "task1");
    EXPECT_TRUE(otherTask->isDuplicateId("task"));
    EXPECT_FALSE(otherTask->setId("task"));
    EXPECT_FALSE(task->isDuplicateId("task"));
    EXPECT_TRUE(task->setId("task"));
    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithDuplicateIds)
{
    // Check that a duplicate id, which we couldn't use, cannot be given to another object for as long as it is
    // serialised as is, i.e. until the object to which it belongs is given another id.

    static const std::string MODEL_END {"    </model>\n"};
    static const std::string DUPLICATE_MODEL {R"(    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
)"};
    static const std::string SIMULATION_END {"    </uniformTimeCourse>\n"};
    static const std::string DUPLICATE_SIMULATION {R"(    <steadyState id="simulation"/>
)"};

    auto sedml {replaceAll(roundTripSedml(4), MODEL_END, MODEL_END + DUPLICATE_MODEL)};

    sedml = replaceAll(sedml, SIMULATION_END, SIMULATION_END + DUPLICATE_SIMULATION);

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto model {libOpenCOR::SedModel::create(document, document->model(0)->file())};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    EXPECT_TRUE(document->model(0)->setId("myModel"));
    EXPECT_TRUE(document->simulation(0)->setId("mySimulation"));

    for (const auto &id : std::vector<std::string> {"model", "simulation"}) {
        EXPECT_TRUE(model->isDuplicateId(id));
        EXPECT_FALSE(model->setId(id));
    }

    EXPECT_TRUE(document->model(1)->setId("otherModel"));
    EXPECT_TRUE(document->simulation(1)->setId("otherSimulation"));

    for (const auto &id : std::vector<std::string> {"model", "simulation"}) {
        EXPECT_FALSE(model->isDuplicateId(id));
        EXPECT_TRUE(model->setId(id));
    }

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithRenamedDuplicateIds)
{
    // Check that renaming an object that has a duplicate id only renames the references to that id if that object is
    // the first one, of its type, to have that id.

    static const std::string MODEL_END {"    </model>\n"};
    static const std::string DUPLICATE_MODEL {R"(    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
    <model id="derivedModel" language="urn:sedml:language:cellml" source="#model"/>
)"};
    static const std::string SIMULATION_END {"    </uniformTimeCourse>\n"};
    static const std::string DUPLICATE_SIMULATION {R"(    <steadyState id="simulation"/>
)"};

    auto sedml {replaceAll(roundTripSedml(4), MODEL_END, MODEL_END + DUPLICATE_MODEL)};

    sedml = replaceAll(sedml, SIMULATION_END, SIMULATION_END + DUPLICATE_SIMULATION);

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_TRUE(document->model(1)->setId("otherModel"));
    EXPECT_TRUE(document->simulation(1)->setId("otherSimulation"));

    sedml = replaceAll(sedml, R"(id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>)", R"(id="otherModel" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>)");
    sedml = replaceAll(sedml, R"(steadyState id="simulation")", R"(steadyState id="otherSimulation")");

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    EXPECT_TRUE(document->model(0)->setId("myModel"));
    EXPECT_TRUE(document->simulation(0)->setId("mySimulation"));

    sedml = replaceAll(sedml, R"("model")", R"("myModel")");
    sedml = replaceAll(sedml, R"("#model")", R"("#myModel")");
    sedml = replaceAll(sedml, R"("simulation")", R"("mySimulation")");

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithRenamedDuplicateIdsOfDifferentTypes)
{
    // Check that renaming an object that has the same id as an object of another type only renames the references to an
    // object of its type.

    static const std::string MODEL_END {"    </model>\n"};
    static const std::string OTHER_MODEL {R"(    <model id="otherModel" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
)"};

    auto sedml {replaceAll(roundTripSedml(4), MODEL_END, MODEL_END + OTHER_MODEL)};

    sedml = replaceAll(sedml, R"("simulation")", R"("model")");
    sedml = replaceAll(sedml, R"(variable id="variable")", R"(variable id="model")");
    sedml = replaceAll(sedml, "<ci> variable </ci>", "<ci> model </ci>");

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    EXPECT_TRUE(document->simulation(0)->setId("mySimulation"));

    sedml = replaceAll(sedml, R"(uniformTimeCourse id="model")", R"(uniformTimeCourse id="mySimulation")");
    sedml = replaceAll(sedml, R"(simulationReference="model")", R"(simulationReference="mySimulation")");

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    EXPECT_TRUE(document->model(0)->setId("myModel"));

    sedml = replaceAll(sedml, R"(<model id="model")", R"(<model id="myModel")");
    sedml = replaceAll(sedml, R"(modelReference="model")", R"(modelReference="myModel")");

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithRenamedMissingId)
{
    // Check that giving an id to an object that has none doesn't rename any reference, be it a missing one or not.

    auto sedml {replaceAll(roundTripSedml(4), R"(<model id="model")", "<model")};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    EXPECT_TRUE(document->model(0)->setId("myModel"));

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), replaceAll(sedml, "<model", R"(<model id="myModel")"));

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithTaskReferencingUnusableIds)
{
    // Check that a model or a simulation that has a missing or an invalid id is given one when a new task references
    // it, but that it is otherwise serialised as is.

    static const std::string TASK {R"(    <task id="task" modelReference="model" simulationReference="simulation"/>
)"};
    static const std::string IMPLICIT_TASK {R"(    <task id="task1" modelReference="model1" simulationReference="simulation1"/>
)"};
    static const std::string NEW_TASK {R"(    <task id="myTask" modelReference="model1" simulationReference="simulation1"/>
)"};

    for (const auto &id : std::vector<std::string> {"", R"( id="my id")"}) {
        auto sedml {replaceAll(roundTripSedml(4), R"(<model id="model")", std::string("<model").append(id))};

        sedml = replaceAll(sedml, R"(<uniformTimeCourse id="simulation")", std::string("<uniformTimeCourse").append(id));

        auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

        file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

        auto document {libOpenCOR::SedDocument::create(file)};
        auto task {libOpenCOR::SedTask::create(document, document->model(0), document->simulation(0))};

        EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

        EXPECT_TRUE(document->addTask(task));
        EXPECT_TRUE(task->setId("myTask"));

        sedml = replaceAll(sedml, std::string("<model").append(id).append(" language"), R"(<model id="model1" language)");
        sedml = replaceAll(sedml, std::string("<uniformTimeCourse").append(id).append(" initialTime"), R"(<uniformTimeCourse id="simulation1" initialTime)");
        sedml = replaceAll(sedml, TASK, std::string(TASK).append(IMPLICIT_TASK).append(NEW_TASK));

        EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

        libOpenCOR::FileManager::instance().unmanage(file);
    }
}

TEST(SerialiseSedTest, roundTripWithTaskReferencingMissingIdsAndUnmodelledIds)
{
    // Check that a model or a simulation that has no id is not given the id of another element (e.g. a task, a data
    // generator, or an output), so that its id is unique once a new task references it.

    static const std::string TASK {R"(    <task id="model1" modelReference="model" simulationReference="simulation"/>
)"};
    static const std::string IMPLICIT_TASK {R"(    <task id="task1" modelReference="model3" simulationReference="simulation2"/>
)"};
    static const std::string NEW_TASK {R"(    <task id="myTask" modelReference="model3" simulationReference="simulation2"/>
)"};

    auto sedml {replaceAll(roundTripSedml(4), R"(<model id="model")", "<model")};

    sedml = replaceAll(sedml, R"(<uniformTimeCourse id="simulation")", "<uniformTimeCourse");
    sedml = replaceAll(sedml, R"("task")", R"("model1")");
    sedml = replaceAll(sedml, R"("dataGenerator")", R"("model2")");
    sedml = replaceAll(sedml, R"("report")", R"("simulation1")");

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto task {libOpenCOR::SedTask::create(document, document->model(0), document->simulation(0))};

    EXPECT_EQ(document->model(0)->id(), "model3");
    EXPECT_EQ(document->simulation(0)->id(), "simulation2");
    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    EXPECT_TRUE(document->addTask(task));
    EXPECT_TRUE(task->setId("myTask"));

    sedml = replaceAll(sedml, "<model language", R"(<model id="model3" language)");
    sedml = replaceAll(sedml, "<uniformTimeCourse initialTime", R"(<uniformTimeCourse id="simulation2" initialTime)");
    sedml = replaceAll(sedml, TASK, std::string(TASK).append(IMPLICIT_TASK).append(NEW_TASK));

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithLinkedTaskIdThatWeWouldGive)
{
    // Check that our task has the id of the task to which it is linked, if that id is the one that we would give it.

    auto sedml {replaceAll(roundTripSedml(4), R"("task")", R"("task1")")};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(sedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->task(0)->id(), "task1");
    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithTaskReferencingDuplicateIds)
{
    // Check that a model or a simulation that has a duplicate id is given a unique one when a new task references an
    // object that has that id, so that the task references the correct object, whatever the order of the objects.

    static const std::string LIST_OF_MODELS {"  <listOfModels>\n"};
    static const std::string MODEL {R"(    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml">
      <notes>
        <p xmlns="http://www.w3.org/1999/xhtml">Some model notes.</p>
      </notes>
    </model>
)"};
    static const std::string DUPLICATE_MODEL {R"(    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
)"};
    static const std::string RENAMED_DUPLICATE_MODEL {R"(    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
)"};
    static const std::string SIMULATION_END {"    </uniformTimeCourse>\n"};
    static const std::string DUPLICATE_SIMULATION {R"(    <steadyState id="simulation"/>
)"};
    static const std::string RENAMED_DUPLICATE_SIMULATION {R"(    <steadyState id="simulation1"/>
)"};
    static const std::string OTHER_SIMULATION {R"(    <steadyState id="otherSimulation"/>
)"};
    static const std::string TASK {R"(    <task id="task" modelReference="model" simulationReference="simulation"/>
)"};
    static const std::string NEW_TASK {R"(    <task id="task1" modelReference="model" simulationReference="simulation"/>
)"};
    static const std::string OTHER_NEW_TASK {R"(    <task id="task2" modelReference="model1" simulationReference="simulation1"/>
)"};

    auto originalSedml {replaceAll(roundTripSedml(4), MODEL, MODEL + DUPLICATE_MODEL)};

    originalSedml = replaceAll(originalSedml, SIMULATION_END, SIMULATION_END + DUPLICATE_SIMULATION + OTHER_SIMULATION);

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(originalSedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto model {document->model(0)};
    auto task {libOpenCOR::SedTask::create(document, model, document->simulation(0))};
    auto otherTask {libOpenCOR::SedTask::create(document, document->model(1), document->simulation(1))};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), originalSedml);

    EXPECT_TRUE(document->addTask(task));

    auto sedml {replaceAll(originalSedml, DUPLICATE_MODEL, RENAMED_DUPLICATE_MODEL)};

    sedml = replaceAll(sedml, DUPLICATE_SIMULATION, RENAMED_DUPLICATE_SIMULATION);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), replaceAll(sedml, TASK, TASK + NEW_TASK));

    EXPECT_TRUE(document->removeTask(task));
    EXPECT_TRUE(document->addTask(otherTask));

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), replaceAll(sedml, TASK, TASK + OTHER_NEW_TASK));

    EXPECT_TRUE(document->removeModel(model));
    EXPECT_TRUE(document->addModel(model));
    EXPECT_TRUE(document->addTask(task));

    sedml = replaceAll(sedml, RENAMED_DUPLICATE_MODEL, {});
    sedml = replaceAll(sedml, LIST_OF_MODELS, LIST_OF_MODELS + RENAMED_DUPLICATE_MODEL);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), replaceAll(sedml, TASK, TASK + OTHER_NEW_TASK + NEW_TASK));

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, roundTripWithReorderedDuplicateIds)
{
    // Check that the existing references to a duplicate id still refer to the same object, i.e. the first one that has
    // that id, once the objects have been reordered or that first object has been removed.

    static const std::string MODEL {R"(    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml">
      <notes>
        <p xmlns="http://www.w3.org/1999/xhtml">Some model notes.</p>
      </notes>
    </model>
)"};
    static const std::string DUPLICATE_MODEL {R"(    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
)"};
    static const std::string RENAMED_DUPLICATE_MODEL {R"(    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
)"};
    static const std::string SIMULATION {R"(    <uniformTimeCourse id="simulation" initialTime="0" outputStartTime="0" outputEndTime="50" numberOfSteps="50000">
      <algorithm kisaoID="KISAO:0000019"/>
    </uniformTimeCourse>
)"};
    static const std::string DUPLICATE_SIMULATION {R"(    <steadyState id="simulation"/>
)"};
    static const std::string RENAMED_DUPLICATE_SIMULATION {R"(    <steadyState id="simulation1"/>
)"};

    auto originalSedml {replaceAll(roundTripSedml(4), MODEL, MODEL + DUPLICATE_MODEL)};

    originalSedml = replaceAll(originalSedml, SIMULATION, SIMULATION + DUPLICATE_SIMULATION);

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(originalSedml.c_str()));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto model {document->model(0)};
    auto simulation {document->simulation(0)};

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), originalSedml);

    EXPECT_TRUE(document->removeModel(model));
    EXPECT_TRUE(document->addModel(model));
    EXPECT_TRUE(document->removeSimulation(simulation));
    EXPECT_TRUE(document->addSimulation(simulation));

    auto sedml {replaceAll(originalSedml, MODEL + DUPLICATE_MODEL, RENAMED_DUPLICATE_MODEL + MODEL)};

    sedml = replaceAll(sedml, SIMULATION + DUPLICATE_SIMULATION, RENAMED_DUPLICATE_SIMULATION + SIMULATION);

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    EXPECT_TRUE(document->removeModel(model));
    EXPECT_TRUE(document->removeSimulation(simulation));

    sedml = replaceAll(sedml, MODEL, {});
    sedml = replaceAll(sedml, SIMULATION, {});

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);

    // Check that this is also the case when the duplicate id is not a valid SED-ML identifier, in which case it is the
    // first object that is given a unique id.

    originalSedml = replaceAll(originalSedml, R"("model")", R"("my model")");
    file = libOpenCOR::File::create(libOpenCOR::resourcePath("my_round_trip.sedml"), false);

    file->setContents(libOpenCOR::charArrayToUnsignedChars(originalSedml.c_str()));

    document = libOpenCOR::SedDocument::create(file);
    model = document->model(0);

    EXPECT_TRUE(document->removeModel(model));
    EXPECT_TRUE(document->addModel(model));

    sedml = replaceAll(originalSedml, replaceAll(MODEL + DUPLICATE_MODEL, R"("model")", R"("my model")"),
                       replaceAll(DUPLICATE_MODEL, R"("model")", R"("my model")") + replaceAll(MODEL, R"("model")", R"("model1")"));
    sedml = replaceAll(sedml, R"(modelReference="my model")", R"(modelReference="model1")");

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    libOpenCOR::FileManager::instance().unmanage(file);
}

TEST(SerialiseSedTest, omexFileWithSedmlMasterFile)
{
    // Check that the source of a model in an OMEX file is, by default, serialised relative to the master file of that
    // OMEX file, which is here in a folder of its own.

    static const std::string SEDML {R"(<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="model" language="urn:sedml:language:cellml" source="../models/model.cellml"/>
  </listOfModels>
  <listOfSimulations>
    <uniformTimeCourse id="simulation" initialTime="0" outputStartTime="0" outputEndTime="50" numberOfSteps="50000">
      <algorithm kisaoID="KISAO:0000019"/>
    </uniformTimeCourse>
  </listOfSimulations>
  <listOfTasks>
    <task id="task" modelReference="model" simulationReference="simulation"/>
  </listOfTasks>
</sedML>
)"};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/serialise/master_file_in_folder.omex"))};
    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_FALSE(document->hasIssues());
    EXPECT_EQ(document->serialise(), SEDML);

    EXPECT_TRUE(document->addModel(libOpenCOR::SedModel::create(document, file->childFile(1))));

    auto sedml {replaceAll(SEDML, R"(source="../models/model.cellml"/>)", R"(source="../models/model.cellml"/>
    <model id="model1" language="urn:sedml:language:cellml" source="../models/model.cellml"/>)")};

    EXPECT_EQ(document->serialise(), sedml);

    // Check that a given base path is still used.

    EXPECT_EQ(document->serialise(libOpenCOR::resourcePath("api/sed/serialise")), replaceAll(sedml, "../models/model.cellml", "master_file_in_folder.omex.contents/models/model.cellml"));
}

TEST(SerialiseSedTest, omexFileWithCellmlMasterFile)
{
    // Check that the source of a model in an OMEX file is, by default, serialised relative to the master file of that
    // OMEX file, even when that master file is a CellML file.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/cellml_file_as_master_file.omex"))};
    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ(document->serialise(), cvodeExpectedSerialisation("cellml_2.cellml"));
}

TEST(SerialiseSedTest, omexFileWithExternalModel)
{
    // Check that the source of a model that is not located within the OMEX file from which a document was created is,
    // by default, absolute, so that it is still valid once the OMEX file has been saved somewhere else.

    auto externalFile {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
#ifdef BUILDING_ON_WINDOWS
    auto externalSource {std::string("file:///").append(libOpenCOR::forwardSlashPath(externalFile->path()))};
#else
    auto externalSource {std::string("file://").append(externalFile->path())};
#endif
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/serialise/master_file_in_folder.omex"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    auto sedml {document->serialise()};

    EXPECT_TRUE(document->addModel(libOpenCOR::SedModel::create(document, externalFile)));

    sedml = replaceAll(sedml, R"(source="../models/model.cellml"/>)", R"(source="../models/model.cellml"/>
    <model id="model1" language="urn:sedml:language:cellml" source=")" + externalSource
                                                                          + R"("/>)");

    EXPECT_EQ(document->serialise(), sedml);

    // Check that a given base path is still used.

    sedml = replaceAll(sedml, "../models/model.cellml", "api/sed/serialise/master_file_in_folder.omex.contents/models/model.cellml");
    sedml = replaceAll(sedml, externalSource, "cellml_2.cellml");

    EXPECT_EQ(document->serialise(libOpenCOR::RESOURCE_LOCATION), sedml);

    // Check that the external model can still be found once the OMEX file has been saved somewhere else.

    auto savedFile {libOpenCOR::File::create(libOpenCOR::resourcePath("some/other/folder/saved.omex"), false)};

    savedFile->setContents(file->omexContents(document));

    auto savedDocument {libOpenCOR::SedDocument::create(savedFile)};

    EXPECT_FALSE(savedDocument->hasIssues());
    EXPECT_EQ(savedDocument->modelCount(), 2);
    EXPECT_EQ(savedDocument->model(1)->file(), externalFile);

    // Check that this is also the case when the master file of the OMEX file is a CellML file.

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/cellml_file_as_master_file.omex"));
    document = libOpenCOR::SedDocument::create(file);

    EXPECT_TRUE(document->removeModel(document->model(0)));
    EXPECT_TRUE(document->addModel(libOpenCOR::SedModel::create(document, externalFile)));

    savedFile->setContents(file->omexContents(document));

    savedDocument = libOpenCOR::SedDocument::create(savedFile);

    EXPECT_FALSE(savedDocument->hasIssues());
    EXPECT_EQ(savedDocument->modelCount(), 1);
    EXPECT_EQ(savedDocument->model(0)->file(), externalFile);
}
