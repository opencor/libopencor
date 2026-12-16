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

#include "omexfile.h"

#include "tests/utils.h"

#include <libopencor>

TEST(BasicOmexTest, createOmexFileWithNonOmexFile)
{
    auto file = libOpenCOR::File::create(libOpenCOR::resourcePath("unknown_file.txt"));
    auto omexFile = libOpenCOR::OmexFile::create(file);

    EXPECT_EQ(omexFile, nullptr);
}

namespace {

void doTestUnchangedOmexFile(const std::string &pFileName)
{
    // Rebuild the given OMEX file and check that, once loaded, the rebuilt OMEX file is the same as the original one,
    // i.e. that it has the same child files (in the same order and with the same contents), master file, and issues.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath(pFileName))};
    auto omexFile {libOpenCOR::OmexFile::create(file)};

    GTEST_ASSERT_NE(omexFile, nullptr);

    auto rebuiltFile {libOpenCOR::File::create(libOpenCOR::resourcePath(pFileName + ".rebuilt"), false)};

    rebuiltFile->setContents(omexFile->contents());

    EXPECT_EQ(rebuiltFile->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_EQ(rebuiltFile->childFileNames(), file->childFileNames());
    GTEST_ASSERT_EQ(rebuiltFile->childFileCount(), file->childFileCount());

    for (size_t i {0}; i < file->childFileCount(); ++i) {
        EXPECT_EQ(rebuiltFile->childFile(i)->type(), file->childFile(i)->type());
        EXPECT_EQ(rebuiltFile->childFile(i)->contents(), file->childFile(i)->contents());
        EXPECT_EQ(rebuiltFile->childFile(i) == rebuiltFile->masterFile(), file->childFile(i) == file->masterFile());
    }

    EXPECT_EQ(rebuiltFile->masterFile() == nullptr, file->masterFile() == nullptr);
    GTEST_ASSERT_EQ(rebuiltFile->issueCount(), file->issueCount());

    for (size_t i {0}; i < file->issueCount(); ++i) {
        EXPECT_EQ(rebuiltFile->issue(i)->type(), file->issue(i)->type());
        EXPECT_EQ(rebuiltFile->issue(i)->description(), file->issue(i)->description());
    }

    libOpenCOR::FileManager::instance().unmanage(rebuiltFile);
}

} // namespace

TEST(BasicOmexTest, unchangedOmexFile)
{
    doTestUnchangedOmexFile("cellml_2.omex");
    doTestUnchangedOmexFile("api/file/dataset_135.omex");
    doTestUnchangedOmexFile("api/file/dataset_157.omex");
    doTestUnchangedOmexFile("api/sed/cellml_file_as_master_file.omex");
    doTestUnchangedOmexFile("api/sed/no_master_file_with_one_sedml_file.omex");
}

TEST(BasicOmexTest, unchangedOmexFileWithPercentEncodedLocations)
{
    doTestUnchangedOmexFile("api/file/percent_encoded_locations.omex");
}

TEST(BasicOmexTest, unchangedOmexFileWithNonUtf8Locations)
{
    doTestUnchangedOmexFile("api/file/non_utf8_locations.omex");
}

TEST(BasicOmexTest, unchangedOmexFileWithDuplicateLocations)
{
    doTestUnchangedOmexFile("api/file/duplicate_locations.omex");
}

TEST(BasicOmexTest, unchangedOmexFileWithSelfReferencingLocations)
{
    doTestUnchangedOmexFile("api/file/self_referencing_locations.omex");
}

TEST(BasicOmexTest, unchangedOmexFileWithEntriesOutsideOfIt)
{
    doTestUnchangedOmexFile("api/file/entries_outside_of_archive.omex");
}

namespace {

void doTestChangedOmexFile(const std::string &pFileName)
{
    // Change the contents of each child file of the given OMEX file, rebuild it, and check that, once loaded, the
    // rebuilt OMEX file has the same child files (in the same order), but with their new contents.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath(pFileName))};
    auto omexFile {libOpenCOR::OmexFile::create(file)};

    GTEST_ASSERT_NE(omexFile, nullptr);

    for (size_t i {0}; i < file->childFileCount(); ++i) {
        file->childFile(i)->setContents(libOpenCOR::charArrayToUnsignedChars(("Contents of " + file->childFileNames()[i]).c_str()));
    }

    auto rebuiltFile {libOpenCOR::File::create(libOpenCOR::resourcePath(pFileName + ".rebuilt"), false)};

    rebuiltFile->setContents(omexFile->contents());

    EXPECT_EQ(rebuiltFile->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_EQ(rebuiltFile->childFileNames(), file->childFileNames());
    GTEST_ASSERT_EQ(rebuiltFile->childFileCount(), file->childFileCount());

    for (size_t i {0}; i < file->childFileCount(); ++i) {
        EXPECT_EQ(rebuiltFile->childFile(i)->contents(), file->childFile(i)->contents());
    }

    libOpenCOR::FileManager::instance().unmanage(rebuiltFile);
}

} // namespace

TEST(BasicOmexTest, changedOmexFile)
{
    doTestChangedOmexFile("cellml_2.omex");
    doTestChangedOmexFile("api/file/dataset_135.omex");
    doTestChangedOmexFile("api/file/dataset_157.omex");
    doTestChangedOmexFile("api/sed/cellml_file_as_master_file.omex");
    doTestChangedOmexFile("api/sed/no_master_file_with_one_sedml_file.omex");
}

TEST(BasicOmexTest, changedOmexFileWithPercentEncodedLocations)
{
    doTestChangedOmexFile("api/file/percent_encoded_locations.omex");
}

TEST(BasicOmexTest, changedOmexFileWithNonUtf8Locations)
{
    doTestChangedOmexFile("api/file/non_utf8_locations.omex");
}

TEST(BasicOmexTest, changedOmexFileWithDuplicateLocations)
{
    doTestChangedOmexFile("api/file/duplicate_locations.omex");
}

TEST(BasicOmexTest, changedOmexFileWithSelfReferencingLocations)
{
    doTestChangedOmexFile("api/file/self_referencing_locations.omex");
}

TEST(BasicOmexTest, changedOmexFileWithEntriesOutsideOfIt)
{
    doTestChangedOmexFile("api/file/entries_outside_of_archive.omex");
}
