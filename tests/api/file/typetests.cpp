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

namespace {

libOpenCOR::ExpectedIssues expectedUnknownFileIssues()
{
    return {{
        {libOpenCOR::Issue::Type::ERROR, "The file is not a CellML file, a SED-ML file, or an OMEX file."},
    }};
}

libOpenCOR::ExpectedIssues expectedIrretrievableFileIssues()
{
    return {{
        {libOpenCOR::Issue::Type::ERROR, "The file does not exist."},
    }};
}

} // namespace

TEST(TypeFileTest, irretrievableFile)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("irretrievable_file.txt"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::IRRETRIEVABLE_FILE);
    EXPECT_EQ_ISSUES(file, expectedIrretrievableFileIssues());
}

TEST(TypeFileTest, unknownFile)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("unknown_file.txt"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::UNKNOWN_FILE);
    EXPECT_EQ_ISSUES(file, expectedUnknownFileIssues());
}

TEST(TypeFileTest, sbmlFile)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("sbml.sbml"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::UNKNOWN_FILE);
    EXPECT_EQ_ISSUES(file, expectedUnknownFileIssues());
}

TEST(TypeFileTest, errorSedmlFile)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("error.sedml"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::SEDML_FILE);
}

TEST(TypeFileTest, cellml1xFile)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_1_x.cellml"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::CELLML_FILE);
}

TEST(TypeFileTest, sedml1xFile)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_1_x.sedml"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::SEDML_FILE);
}

TEST(TypeFileTest, omex1xFile)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_1_x.omex"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::OMEX_FILE);
}

TEST(TypeFileTest, cellml2File)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::CELLML_FILE);
}

TEST(TypeFileTest, sedml2File)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.sedml"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::SEDML_FILE);
}

TEST(TypeFileTest, omex2File)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.omex"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::OMEX_FILE);
}

TEST(TypeFileTest, cellmlFileWithXmlEntities)
{
    // The XML entities of a CellML file are expanded, be it a file that we open or one that is imported.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/xml_entities.cellml"))};
    auto importFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/xml_entities_import.cellml"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::CELLML_FILE);
    EXPECT_FALSE(file->hasIssues());
    EXPECT_EQ(importFile->type(), libOpenCOR::File::Type::CELLML_FILE);
    EXPECT_FALSE(importFile->hasIssues());
}

TEST(TypeFileTest, sedmlFileWithXmlEntities)
{
    // The XML entities of a SED-ML file are expanded, including when looking for the NLA solver of a simulation.

    auto cellmlFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/xml_entities.cellml"))};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/xml_entities.sedml"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::SEDML_FILE);
    EXPECT_FALSE(file->hasIssues());

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_FALSE(document->hasIssues());
    EXPECT_EQ(document->simulationCount(), 2);
    EXPECT_EQ(std::dynamic_pointer_cast<libOpenCOR::SolverKinsol>(document->simulation(0)->nlaSolver())->maximumNumberOfIterations(), 123);
    EXPECT_EQ(std::dynamic_pointer_cast<libOpenCOR::SolverKinsol>(document->simulation(1)->nlaSolver())->maximumNumberOfIterations(), 456);
}

TEST(TypeFileTest, unknownFileWithXmlEntities)
{
    // A file with XML entities that is neither a CellML file nor a SED-ML file is an unknown file, as is a CellML file
    // which XML entities cannot be expanded because one of them references itself or because they would require too
    // much memory.

    static const auto ENTITY_COUNT {10};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("xml_entities.xml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars("<!DOCTYPE root [<!ENTITY entity '<element/>'>]><root>&entity;</root>"));

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::UNKNOWN_FILE);
    EXPECT_EQ_ISSUES(file, expectedUnknownFileIssues());

    file->setContents(libOpenCOR::charArrayToUnsignedChars(R"(<!DOCTYPE model [<!ENTITY a '&b;'><!ENTITY b '&a;'>]><model xmlns="http://www.cellml.org/cellml/2.0#" name="model">&a;</model>)"));

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::UNKNOWN_FILE);
    EXPECT_EQ_ISSUES(file, expectedUnknownFileIssues());

    std::string entities {"<!ENTITY e0 'Some contents.'>"};

    for (int i {1}; i < ENTITY_COUNT; ++i) {
        auto entity {std::string("&e").append(std::to_string(i - 1)).append(";")};

        entities.append("<!ENTITY e").append(std::to_string(i)).append(" '");

        for (int j {0}; j < ENTITY_COUNT; ++j) {
            entities.append(entity);
        }

        entities.append("'>");
    }

    file->setContents(libOpenCOR::charArrayToUnsignedChars(std::string("<!DOCTYPE model [").append(entities).append(R"(]><model xmlns="http://www.cellml.org/cellml/2.0#" name="model">&e9;</model>)").c_str()));

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::UNKNOWN_FILE);
    EXPECT_EQ_ISSUES(file, expectedUnknownFileIssues());
}

TEST(TypeFileTest, cellmlFileWithExternalXmlEntity)
{
    // An external XML entity is never loaded, so a reference to it is ignored.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("xml_entities.xml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(R"(<!DOCTYPE model [<!ENTITY entity SYSTEM 'unknown_file.txt'>]><model xmlns="http://www.cellml.org/cellml/2.0#" name="model">&entity;</model>)"));

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::CELLML_FILE);
}

TEST(TypeFileTest, unknownVirtualFile)
{
    auto filePath {libOpenCOR::resourcePath("unknown_file.txt")};
    auto file {libOpenCOR::File::create(filePath, false)};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::UNKNOWN_FILE);
    EXPECT_EQ(file->contents(), libOpenCOR::UnsignedChars());

    file->setContents(libOpenCOR::fileContents(filePath));

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::UNKNOWN_FILE);
    EXPECT_EQ_ISSUES(file, expectedUnknownFileIssues());
}

TEST(TypeFileTest, cellmlVirtualFile)
{
    auto filePath {libOpenCOR::resourcePath("cellml_2.cellml")};
    auto file {libOpenCOR::File::create(filePath, false)};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::UNKNOWN_FILE);
    EXPECT_EQ(file->contents(), libOpenCOR::UnsignedChars());

    file->setContents(libOpenCOR::fileContents(filePath));

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::CELLML_FILE);
}

TEST(TypeFileTest, sedmlVirtualFile)
{
    auto filePath {libOpenCOR::resourcePath("cellml_2.sedml")};
    auto file {libOpenCOR::File::create(filePath, false)};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::UNKNOWN_FILE);
    EXPECT_EQ(file->contents(), libOpenCOR::UnsignedChars());

    file->setContents(libOpenCOR::fileContents(filePath));

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::SEDML_FILE);
}

TEST(TypeFileTest, omexVirtualFile)
{
    auto filePath {libOpenCOR::resourcePath("cellml_2.omex")};
    auto file {libOpenCOR::File::create(filePath, false)};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::UNKNOWN_FILE);
    EXPECT_EQ(file->contents(), libOpenCOR::UnsignedChars());

    file->setContents(libOpenCOR::fileContents(filePath));

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::OMEX_FILE);
}
