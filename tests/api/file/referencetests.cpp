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

#include "utils.h"

#include "tests/utils.h"

#include <libopencor>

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

    auto contents = [](const std::string &pFileName) {
        return libOpenCOR::fileContents(libOpenCOR::resourcePath("support/cellml/model_with_nested_imports/" + pFileName));
    };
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
