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

#include <filesystem>
#include <fstream>
#include <libopencor>

namespace {

libOpenCOR::UnsignedChars sedmlContents(const libOpenCOR::Strings &pModelSources)
{
    std::string models;

    for (size_t i {0}; i < pModelSources.size(); ++i) {
        models += R"(        <model id="model)" + std::to_string(i + 1) + R"(" language="urn:sedml:language:cellml" source=")"
                  + pModelSources[i] + R"("/>
)";
    }

    return libOpenCOR::charArrayToUnsignedChars((R"(<?xml version='1.0' encoding='UTF-8'?>
<sedML level="1" version="3" xmlns="http://sed-ml.org/sed-ml/level1/version3">
    <listOfModels>
)" + models + R"(    </listOfModels>
</sedML>
)")
                                                    .c_str());
}

libOpenCOR::FilePtr sedmlFile(const libOpenCOR::Strings &pModelSources)
{
    auto res {libOpenCOR::File::create(libOpenCOR::resourcePath("my_file.sedml"), false)};

    res->setContents(sedmlContents(pModelSources));

    return res;
}

} // namespace

TEST(ReferenceFileTest, nonCellmlFile)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("unknown_file.txt"))};

    EXPECT_TRUE(file->unresolvedReferences().empty());
}

TEST(ReferenceFileTest, cellmlFileWithNoImports)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};

    EXPECT_TRUE(file->unresolvedReferences().empty());
}

TEST(ReferenceFileTest, cellmlFileWithResolvedImports)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("support/cellml/model_with_nested_imports/model.cellml"))};

    EXPECT_TRUE(file->unresolvedReferences().empty());
}

TEST(ReferenceFileTest, cellmlFileWithMissingLocalImport)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("support/cellml/model_with_invalid_imports.cellml"))};

    EXPECT_EQ(file->unresolvedReferences(), libOpenCOR::Strings({libOpenCOR::resourcePath("support/cellml/parameters.cellml")}));
}

TEST(ReferenceFileTest, cellmlFileWithEmptyLocalImport)
{
    // An empty import cannot be a model, so it is an unresolved reference, as is a managed file with no contents.
    // Note: this has no JavaScript equivalent since there is no file system in WebAssembly, so an import can only be
    //       retrieved if it is managed and has some contents.

    auto dir {std::filesystem::temp_directory_path() / "libopencor_cellml_file_with_empty_local_import"};

    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    std::filesystem::copy_file(libOpenCOR::resourcePath("support/cellml/model_with_invalid_imports.cellml"), dir / "model.cellml");
    std::ofstream(dir / "parameters.cellml").close();

    auto file {libOpenCOR::File::create(libOpenCOR::pathToString(dir / "model.cellml"))};

    EXPECT_EQ(file->unresolvedReferences(), libOpenCOR::Strings({libOpenCOR::canonicalFileName(libOpenCOR::pathToString(dir / "parameters.cellml"))}));

    std::filesystem::remove_all(dir);
}

#ifndef BUILDING_ON_WINDOWS
TEST(ReferenceFileTest, cellmlFileWithUnreadableLocalImport)
{
    // An import that exists but that cannot be read is an unresolved reference.
    // Note #1: on Windows, permissions cannot prevent the owner of a file from reading it.
    // Note #2: a privileged user (e.g. root) can read a file whatever its permissions, in which case we skip the test.
    // Note #3: this has no JavaScript equivalent since there is no file system in WebAssembly, so an import can only be
    //          retrieved if it is managed and has some contents.

    auto dir {std::filesystem::temp_directory_path() / "libopencor_cellml_file_with_unreadable_local_import"};
    auto importFilePath {dir / "parameters.cellml"};

    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    std::filesystem::copy_file(libOpenCOR::resourcePath("support/cellml/model_with_invalid_imports.cellml"), dir / "model.cellml");
    std::filesystem::copy_file(libOpenCOR::resourcePath("cellml_2.cellml"), importFilePath);
    std::filesystem::permissions(importFilePath, std::filesystem::perms::none);

    if (std::ifstream(importFilePath).is_open()) {
        std::filesystem::remove_all(dir);

        GTEST_SKIP() << "The import can be read whatever its permissions.";
    }

    auto file {libOpenCOR::File::create(libOpenCOR::pathToString(dir / "model.cellml"))};

    EXPECT_EQ(file->unresolvedReferences(), libOpenCOR::Strings({libOpenCOR::canonicalFileName(libOpenCOR::pathToString(importFilePath))}));

    std::filesystem::permissions(importFilePath, std::filesystem::perms::owner_all);
    std::filesystem::remove_all(dir);
}
#endif

TEST(ReferenceFileTest, cellmlFileWithUnsupportedSchemeImport)
{
    // An import with an unsupported scheme cannot be retrieved, so there is no point in reporting it.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("support/cellml/model_with_unsupported_scheme_import.cellml"))};

    EXPECT_TRUE(file->hasIssues());
    EXPECT_TRUE(file->unresolvedReferences().empty());
}

TEST(ReferenceFileTest, cellmlFileWithInvalidXmlImport)
{
    // An import that is not valid XML can be retrieved, so it is not an unresolved reference.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("support/cellml/model_with_invalid_xml_import.cellml"))};

    EXPECT_TRUE(file->hasIssues());
    EXPECT_TRUE(file->unresolvedReferences().empty());
}

TEST(ReferenceFileTest, cellmlFileWithInMemoryImports)
{
    // Supply the unresolved references of a CellML file with nested imports, one level at a time, as would be done from
    // JavaScript.
    // Note: the base URL doesn't exist, so the imported files can only be retrieved from memory.

    static const std::string BASE_URL {std::string(libOpenCOR::REMOTE_BASE_PATH) + "/support/cellml/missing_imports/"};

    auto contents {[](const std::string &pFileName) {
        return libOpenCOR::fileContents(libOpenCOR::resourcePath("support/cellml/model_with_nested_imports/" + pFileName));
    }};
    auto file {libOpenCOR::File::create(BASE_URL + "model.cellml", false)};
    auto modelContents {contents("model.cellml")};

    file->setContents(modelContents);

    EXPECT_TRUE(file->hasErrors());
    EXPECT_EQ(file->unresolvedReferences(), libOpenCOR::Strings({BASE_URL + "components/component.cellml"}));

    auto componentFile {libOpenCOR::File::create(BASE_URL + "components/component.cellml", false)};

    componentFile->setContents(contents("components/component.cellml"));
    file->setContents(modelContents);

    EXPECT_TRUE(file->hasErrors());
    EXPECT_EQ(file->unresolvedReferences(), libOpenCOR::Strings({BASE_URL + "units.cellml"}));

    auto unitsFile {libOpenCOR::File::create(BASE_URL + "units.cellml", false)};

    unitsFile->setContents(contents("units.cellml"));
    file->setContents(modelContents);

    EXPECT_FALSE(file->hasIssues());
    EXPECT_TRUE(file->unresolvedReferences().empty());
}

TEST(ReferenceFileTest, sedmlFileWithResolvedModel)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.sedml"))};

    EXPECT_TRUE(file->unresolvedReferences().empty());
}

TEST(ReferenceFileTest, sedmlFileWithUnsupportedSchemeModel)
{
    // A model source with an unsupported scheme cannot be retrieved, so there is no point in reporting it.

    auto file {sedmlFile({"urn:miriam:biomodels.db:BIOMD0000000012"})};

    EXPECT_TRUE(file->unresolvedReferences().empty());
}

TEST(ReferenceFileTest, sedmlFileWithMissingModels)
{
    // A model source that is used several times is only reported once.

    auto file {sedmlFile({"missing_file.cellml", "other_missing_file.cellml", "missing_file.cellml"})};

    EXPECT_EQ(file->unresolvedReferences(), libOpenCOR::Strings({libOpenCOR::resourcePath("missing_file.cellml"),
                                                                 libOpenCOR::resourcePath("other_missing_file.cellml")}));
}

TEST(ReferenceFileTest, sedmlFileWithModelWithMissingImport)
{
    // The unresolved references of a model source that is a CellML file are reported, and this only once even if that
    // model source is used several times.

    static const std::string MODEL_SOURCE {"support/cellml/model_with_invalid_imports.cellml"};

    auto file {sedmlFile({MODEL_SOURCE, MODEL_SOURCE})};

    EXPECT_EQ(file->unresolvedReferences(), libOpenCOR::Strings({libOpenCOR::resourcePath("support/cellml/parameters.cellml")}));
}

TEST(ReferenceFileTest, sedmlFileWithMissingModelThatIsAlsoAMissingImport)
{
    // A missing model source that is also a missing import of another model source is only reported once.

    auto file {sedmlFile({"support/cellml/model_with_invalid_imports.cellml", "support/cellml/parameters.cellml"})};

    EXPECT_EQ(file->unresolvedReferences(), libOpenCOR::Strings({libOpenCOR::resourcePath("support/cellml/parameters.cellml")}));
}

TEST(ReferenceFileTest, sedmlFileWithItselfAsModel)
{
    // A model source that is not a CellML file (here, the SED-ML file itself) has no unresolved references of its own.

    auto file {sedmlFile({"my_file.sedml"})};

    EXPECT_TRUE(file->unresolvedReferences().empty());
}

TEST(ReferenceFileTest, sedmlFileWithInMemoryModel)
{
    // Supply the unresolved references of a SED-ML file which model has nested imports, one level at a time, as would
    // be done from JavaScript.
    // Note #1: the base URL doesn't exist, so the referenced files can only be retrieved from memory.
    // Note #2: setting the contents of the SED-ML file again has its model resolve its imports again, so there is no
    //          need for us to set the contents of the model again.

    static const std::string BASE_URL {std::string(libOpenCOR::REMOTE_BASE_PATH) + "/support/cellml/missing_imports/"};

    auto contents {[](const std::string &pFileName) {
        return libOpenCOR::fileContents(libOpenCOR::resourcePath("support/cellml/model_with_nested_imports/" + pFileName));
    }};
    auto file {libOpenCOR::File::create(BASE_URL + "simulation.sedml", false)};
    auto fileContents {sedmlContents({"model.cellml"})};

    file->setContents(fileContents);

    EXPECT_EQ(file->unresolvedReferences(), libOpenCOR::Strings({BASE_URL + "model.cellml"}));

    auto modelFile {libOpenCOR::File::create(BASE_URL + "model.cellml", false)};

    modelFile->setContents(contents("model.cellml"));
    file->setContents(fileContents);

    EXPECT_EQ(file->unresolvedReferences(), libOpenCOR::Strings({BASE_URL + "components/component.cellml"}));

    auto componentFile {libOpenCOR::File::create(BASE_URL + "components/component.cellml", false)};

    componentFile->setContents(contents("components/component.cellml"));
    file->setContents(fileContents);

    EXPECT_EQ(file->unresolvedReferences(), libOpenCOR::Strings({BASE_URL + "units.cellml"}));

    auto unitsFile {libOpenCOR::File::create(BASE_URL + "units.cellml", false)};

    unitsFile->setContents(contents("units.cellml"));
    file->setContents(fileContents);

    EXPECT_TRUE(file->unresolvedReferences().empty());
    EXPECT_FALSE(modelFile->hasIssues());
}

TEST(ReferenceFileTest, omexFileWithResolvedReferences)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("support/omex/model_with_nested_imports.omex"))};

    EXPECT_TRUE(file->unresolvedReferences().empty());
}

TEST(ReferenceFileTest, omexFileWithMissingReferences)
{
    // An OMEX file with a SED-ML file which models are a CellML file in the OMEX file, which import is missing, and a
    // CellML file outside of the OMEX file, which is missing. The missing import is reported by both the SED-ML file
    // and the CellML file, but it is only reported once.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("support/omex/model_with_missing_references.omex"))};

    EXPECT_EQ(file->unresolvedReferences(), libOpenCOR::Strings({libOpenCOR::resourcePath("support/omex/model_with_missing_references.omex.contents/components/component.cellml"),
                                                                 libOpenCOR::resourcePath("support/omex/missing_model.cellml")}));
}

TEST(ReferenceFileTest, remoteOmexFileWithInMemoryReferences)
{
    // Supply the unresolved references of a remote OMEX file that is not downloaded, one level at a time, as would be
    // done from JavaScript.
    // Note: a remote OMEX file that is not downloaded has a virtual location, which must not change when its contents
    //       are set again, since its unresolved references would otherwise never get resolved.

    auto file {libOpenCOR::File::create(std::string(libOpenCOR::REMOTE_BASE_PATH) + "/support/omex/model_with_missing_references.omex", false)};
    auto fileContents {libOpenCOR::fileContents(libOpenCOR::resourcePath("support/omex/model_with_missing_references.omex"))};

    file->setContents(fileContents);

    auto unresolvedReferences {file->unresolvedReferences()};

    GTEST_ASSERT_EQ(unresolvedReferences.size(), 2U);
    ASSERT_TRUE(unresolvedReferences[0].ends_with(libOpenCOR::pathToString(std::filesystem::path(".virtual.contents") / "components" / "component.cellml")));

    const auto &componentFileName {unresolvedReferences[0]};
    auto unitsFileName {componentFileName.substr(0, componentFileName.size() - std::string("components/component.cellml").size()) + "units.cellml"};
    const auto &missingModelFileName {unresolvedReferences[1]};
    auto contents {[](const std::string &pFileName) {
        return libOpenCOR::fileContents(libOpenCOR::resourcePath("support/cellml/model_with_nested_imports/" + pFileName));
    }};

    auto componentFile {libOpenCOR::File::create(componentFileName, false)};

    componentFile->setContents(contents("components/component.cellml"));
    file->setContents(fileContents);

    EXPECT_EQ(file->unresolvedReferences(), libOpenCOR::Strings({unitsFileName, missingModelFileName}));

    auto unitsFile {libOpenCOR::File::create(unitsFileName, false)};

    unitsFile->setContents(contents("units.cellml"));
    file->setContents(fileContents);

    EXPECT_EQ(file->unresolvedReferences(), libOpenCOR::Strings({missingModelFileName}));

    auto missingModelFile {libOpenCOR::File::create(missingModelFileName, false)};

    missingModelFile->setContents(libOpenCOR::fileContents(libOpenCOR::resourcePath("cellml_2.cellml")));
    file->setContents(fileContents);

    EXPECT_TRUE(file->unresolvedReferences().empty());
}
