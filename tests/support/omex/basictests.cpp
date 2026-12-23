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

#include "zipper/unzipper.h"

#include <map>

TEST(BasicOmexTest, createOmexFileWithNonOmexFile)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("unknown_file.txt"))};
    auto omexFile {libOpenCOR::OmexFile::create(file)};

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

TEST(BasicOmexTest, addedFiles)
{
    // Try to add some files that cannot be added to an OMEX file, i.e. files that would not be located within it, or
    // that would be either the OMEX file itself or its manifest.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/dataset_135.omex"))};
    auto omexFile {libOpenCOR::OmexFile::create(file)};

    GTEST_ASSERT_NE(omexFile, nullptr);

    auto contents {libOpenCOR::charArrayToUnsignedChars("Some contents")};

    EXPECT_EQ(omexFile->setFileContents("../file.txt", contents), nullptr);
    EXPECT_EQ(omexFile->setFileContents("%2E%2E/file.txt", contents), nullptr);
    EXPECT_EQ(omexFile->setFileContents("", contents), nullptr);
    EXPECT_EQ(omexFile->setFileContents(".", contents), nullptr);
    EXPECT_EQ(omexFile->setFileContents("./", contents), nullptr);
    EXPECT_EQ(omexFile->setFileContents("manifest.xml", contents), nullptr);
    EXPECT_EQ(omexFile->setFileContents("./manifest.xml", contents), nullptr);
    EXPECT_EQ(file->childFileCount(), 2);

    // Set the contents of a file that is already in the OMEX file, using a different location for it.

    EXPECT_EQ(omexFile->setFileContents("./simulation.json", contents), file->childFile("simulation.json"));
    EXPECT_EQ(file->childFileCount(), 2);
    EXPECT_EQ(file->childFile("simulation.json")->contents(), contents);

    // Add some files, i.e. a text file with a percent-encoded location, a broken CellML file and a broken SED-ML file
    // (which can only be counted as such using the format that their entry in the manifest is to have, i.e. using their
    // extension), a file with an unknown extension, a file with no extension, and an OMEX file.

    auto omexContents {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.omex"))->contents()};

    EXPECT_NE(omexFile->setFileContents("./my%20file.txt", contents), nullptr);
    EXPECT_NE(omexFile->setFileContents("./sub/broken.cellml", libOpenCOR::charArrayToUnsignedChars("Broken CellML")), nullptr);
    EXPECT_NE(omexFile->setFileContents("broken.SEDML", libOpenCOR::charArrayToUnsignedChars("Broken SED-ML")), nullptr);
    EXPECT_NE(omexFile->setFileContents("./file.unknown", contents), nullptr);
    EXPECT_NE(omexFile->setFileContents("./README", contents), nullptr);
    EXPECT_NE(omexFile->setFileContents("./file.omex", omexContents), nullptr);
    EXPECT_EQ(file->childFileNames(), libOpenCOR::Strings({"HumanSAN_Fabbri_Fantini_Wilders_Severi_2017.cellml", "simulation.json", "./my%20file.txt", "./sub/broken.cellml", "broken.SEDML", "./file.unknown", "./README", "./file.omex"}));
    EXPECT_EQ(file->childFile("./file.omex")->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_EQ(omexFile->cellmlFileCount(), 2);
    EXPECT_EQ(omexFile->sedmlFileCount(), 1);

    // Rebuild the OMEX file and check that, once loaded, the rebuilt OMEX file has the same child files (in the same
    // order and with the same contents), and that the broken CellML and SED-ML files are still counted as such.

    auto rebuiltFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/dataset_135.omex.rebuilt"), false)};

    rebuiltFile->setContents(omexFile->contents());

    EXPECT_EQ(rebuiltFile->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_EQ(rebuiltFile->childFileNames(), file->childFileNames());
    GTEST_ASSERT_EQ(rebuiltFile->childFileCount(), file->childFileCount());

    for (size_t i {0}; i < file->childFileCount(); ++i) {
        EXPECT_EQ(rebuiltFile->childFile(i)->contents(), file->childFile(i)->contents());
    }

    auto rebuiltOmexFile {libOpenCOR::OmexFile::create(rebuiltFile)};

    EXPECT_EQ(rebuiltFile->childFile("./file.omex")->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_EQ(rebuiltOmexFile->cellmlFileCount(), 2);
    EXPECT_EQ(rebuiltOmexFile->sedmlFileCount(), 1);

    libOpenCOR::FileManager::instance().unmanage(rebuiltFile);
}

namespace {

libOpenCOR::FilePtr rebuiltOmexFile(const std::string &pFileName, const libOpenCOR::UnsignedChars &pContents)
{
    auto res {libOpenCOR::File::create(libOpenCOR::resourcePath(pFileName + ".rebuilt"), false)};

    res->setContents(pContents);

    return res;
}

} // namespace

TEST(BasicOmexTest, omexFileWithDocument)
{
    // Try to rebuild an OMEX file using a document that was not created from it, be it because it was created from
    // another OMEX file or from a SED-ML file.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/serialise/master_file_in_folder.omex"))};
    auto omexFile {libOpenCOR::OmexFile::create(file)};

    GTEST_ASSERT_NE(omexFile, nullptr);

    auto otherFile {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.omex"))};

    EXPECT_TRUE(omexFile->contents(libOpenCOR::SedDocument::create(otherFile)).empty());
    EXPECT_TRUE(omexFile->contents(libOpenCOR::SedDocument::create(file->masterFile())).empty());

    // Rebuild the OMEX file using a document that was created from it, but after having changed that document, and
    // check that the master file of the rebuilt OMEX file is the serialisation of that document (with the source of its
    // models relative to the master file) while the other child files and the original OMEX file are unchanged.

    auto document {libOpenCOR::SedDocument::create(file)};
    auto masterFileContents {file->masterFile()->contents()};

    EXPECT_TRUE(document->addModel(libOpenCOR::SedModel::create(document, file->childFile(1))));

    auto rebuiltFile {rebuiltOmexFile("api/sed/serialise/master_file_in_folder.omex", omexFile->contents(document))};
    auto serialisation {document->serialise()};

    EXPECT_EQ(rebuiltFile->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_EQ(rebuiltFile->childFileNames(), file->childFileNames());
    GTEST_ASSERT_NE(rebuiltFile->masterFile(), nullptr);
    EXPECT_EQ(rebuiltFile->masterFile()->contents(), libOpenCOR::UnsignedChars(serialisation.begin(), serialisation.end()));
    EXPECT_EQ(rebuiltFile->childFile(1)->contents(), file->childFile(1)->contents());
    EXPECT_EQ(file->masterFile()->contents(), masterFileContents);

    auto rebuiltDocument {libOpenCOR::SedDocument::create(rebuiltFile)};

    EXPECT_FALSE(rebuiltDocument->hasIssues());
    EXPECT_EQ(rebuiltDocument->modelCount(), 2);
    EXPECT_EQ(rebuiltDocument->serialise(), serialisation);

    libOpenCOR::FileManager::instance().unmanage(rebuiltFile);

    // Rebuild the OMEX file without a document and check that its master file is unchanged.

    rebuiltFile = rebuiltOmexFile("api/sed/serialise/master_file_in_folder.omex", omexFile->contents());

    GTEST_ASSERT_NE(rebuiltFile->masterFile(), nullptr);
    EXPECT_EQ(rebuiltFile->masterFile()->contents(), masterFileContents);

    libOpenCOR::FileManager::instance().unmanage(rebuiltFile);
}

TEST(BasicOmexTest, omexFileWithImplicitSedmlMasterFileAndDocument)
{
    // Rebuild an OMEX file, which master file is not flagged as such in its manifest, but is its only SED-ML file,
    // using a document that was created from it, but after having changed that document, and check that the master file
    // of the rebuilt OMEX file is still that SED-ML file, which is the serialisation of that document, while the other
    // child files and the original OMEX file are unchanged.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_sedml_file.omex"))};
    auto omexFile {libOpenCOR::OmexFile::create(file)};

    GTEST_ASSERT_NE(omexFile, nullptr);
    GTEST_ASSERT_EQ(file->masterFile(), file->childFile(0));

    auto document {libOpenCOR::SedDocument::create(file)};
    auto masterFileContents {file->masterFile()->contents()};

    EXPECT_TRUE(document->addModel(libOpenCOR::SedModel::create(document, file->childFile(1))));

    auto rebuiltFile {rebuiltOmexFile("api/sed/no_master_file_with_one_sedml_file.omex", omexFile->contents(document))};
    auto serialisation {document->serialise()};

    EXPECT_EQ(rebuiltFile->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_EQ(rebuiltFile->childFileNames(), file->childFileNames());
    EXPECT_EQ(rebuiltFile->masterFile(), rebuiltFile->childFile(0));
    EXPECT_EQ(rebuiltFile->childFile(0)->contents(), libOpenCOR::UnsignedChars(serialisation.begin(), serialisation.end()));
    EXPECT_EQ(rebuiltFile->childFile(1)->contents(), file->childFile(1)->contents());
    EXPECT_EQ(file->masterFile()->contents(), masterFileContents);

    auto rebuiltDocument {libOpenCOR::SedDocument::create(rebuiltFile)};

    EXPECT_FALSE(rebuiltDocument->hasIssues());
    EXPECT_EQ(rebuiltDocument->modelCount(), 2);
    EXPECT_EQ(rebuiltDocument->serialise(), serialisation);

    libOpenCOR::FileManager::instance().unmanage(rebuiltFile);
}

namespace {

void doTestOmexFileWithCellmlMasterFileAndDocument(const std::string &pFileName, const libOpenCOR::Strings &pFileNames,
                                                   const std::string &pNewMasterFileName)
{
    // Rebuild the given OMEX file, which master file is a CellML file, using a document that was created from it, after
    // having added the given files to it, and check that the rebuilt OMEX file has a new SED-ML file with the given
    // name, which is the serialisation of that document and the master file of the rebuilt OMEX file, while the other
    // child files are unchanged.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath(pFileName))};
    auto omexFile {libOpenCOR::OmexFile::create(file)};

    GTEST_ASSERT_NE(omexFile, nullptr);
    GTEST_ASSERT_NE(file->masterFile(), nullptr);
    EXPECT_EQ(file->masterFile()->type(), libOpenCOR::File::Type::CELLML_FILE);

    for (const auto &fileName : pFileNames) {
        EXPECT_NE(omexFile->setFileContents(fileName, libOpenCOR::charArrayToUnsignedChars("Some contents")), nullptr);
    }

    auto document {libOpenCOR::SedDocument::create(file)};
    auto rebuiltFile {rebuiltOmexFile(pFileName, omexFile->contents(document))};
    auto serialisation {document->serialise()};
    auto fileNames {file->childFileNames()};

    fileNames.push_back(pNewMasterFileName);

    EXPECT_EQ(rebuiltFile->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_EQ(rebuiltFile->childFileNames(), fileNames);
    GTEST_ASSERT_EQ(rebuiltFile->childFileCount(), file->childFileCount() + 1);

    for (size_t i {0}; i < file->childFileCount(); ++i) {
        EXPECT_EQ(rebuiltFile->childFile(i)->contents(), file->childFile(i)->contents());
    }

    GTEST_ASSERT_NE(rebuiltFile->masterFile(), nullptr);
    EXPECT_EQ(rebuiltFile->masterFile(), rebuiltFile->childFile(pNewMasterFileName));
    EXPECT_EQ(rebuiltFile->masterFile()->contents(), libOpenCOR::UnsignedChars(serialisation.begin(), serialisation.end()));

    auto rebuiltDocument {libOpenCOR::SedDocument::create(rebuiltFile)};

    EXPECT_FALSE(rebuiltDocument->hasIssues());
    EXPECT_EQ(rebuiltDocument->serialise(), serialisation);

    libOpenCOR::FileManager::instance().unmanage(rebuiltFile);
}

} // namespace

TEST(BasicOmexTest, omexFileWithCellmlMasterFileAndDocument)
{
    doTestOmexFileWithCellmlMasterFileAndDocument("api/sed/cellml_file_as_master_file.omex", {}, "cellml_2.sedml");
    doTestOmexFileWithCellmlMasterFileAndDocument("api/sed/no_master_file_with_one_cellml_file.omex", {}, "cellml_2.sedml");
    doTestOmexFileWithCellmlMasterFileAndDocument("support/omex/cellml_master_file_without_extension.omex", {}, "model.sedml");
    doTestOmexFileWithCellmlMasterFileAndDocument("support/omex/cellml_master_file_in_folder_without_extension.omex", {}, "./models.v1/model.sedml");
}

TEST(BasicOmexTest, omexFileWithCellmlMasterFileAndDocumentAndExistingSedmlFiles)
{
    doTestOmexFileWithCellmlMasterFileAndDocument("api/sed/cellml_file_as_master_file.omex", {"./cellml_2.sedml", "cellml_2_1.sedml"}, "cellml_2_2.sedml");
}

namespace {

std::map<std::string, std::string> zipEntries(libOpenCOR::UnsignedChars pContents)
{
    // Return the contents of the entries, except for the manifest, of the given ZIP file, after having checked that the
    // name of each entry is unique.

    std::map<std::string, std::string> res;
    zipper::Unzipper unzipper {pContents};

    for (const auto &entry : unzipper.entries()) {
        libOpenCOR::UnsignedChars contents;

        EXPECT_TRUE(unzipper.extractEntryToMemory(entry.name, contents));
        EXPECT_TRUE(res.emplace(entry.name, std::string(contents.begin(), contents.end())).second);
    }

    EXPECT_EQ(res.erase("manifest.xml"), 1);

    return res;
}

} // namespace

TEST(BasicOmexTest, omexFileWithUnlistedFiles)
{
    // Rebuild an OMEX file that has some files that are not listed in its manifest and check that those files are kept
    // as is, including their timestamp.
    // Note: zipper's months start at zero, so the timestamp below is that of 2 January 2026.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/unlisted_files.omex"))};
    auto omexFile {libOpenCOR::OmexFile::create(file)};

    GTEST_ASSERT_NE(omexFile, nullptr);

    auto contents {omexFile->contents()};
    auto expectedEntries {zipEntries(file->contents())};

    EXPECT_EQ(expectedEntries.size(), 5);
    EXPECT_EQ(expectedEntries["README.txt"], "Contents of README.txt");
    EXPECT_EQ(zipEntries(contents), expectedEntries);

    zipper::Unzipper unzipper {contents};

    for (const auto &entry : unzipper.entries()) {
        if ((entry.name != "cellml_2.cellml") && (entry.name != "manifest.xml")) {
            EXPECT_EQ(entry.timestamp, "2026-0-2 3:4:6");
        }
    }

    // Add some files that have the same name as some files that are not listed in the manifest and check that they
    // replace those files.

    auto someContents {libOpenCOR::charArrayToUnsignedChars("Some contents")};

    EXPECT_NE(omexFile->setFileContents("./README.txt", someContents), nullptr);
    EXPECT_NE(omexFile->setFileContents("docs/notes%2Etxt", someContents), nullptr);

    expectedEntries["README.txt"] = "Some contents";
    expectedEntries["docs/notes.txt"] = "Some contents";

    expectedEntries.erase("./docs/notes.txt");

    EXPECT_EQ(zipEntries(omexFile->contents()), expectedEntries);
}

TEST(BasicOmexTest, omexFileWithUnreadableUnlistedFiles)
{
    // Rebuild an OMEX file that has some files that are not listed in its manifest, two of which cannot be read (one
    // uses an unsupported compression method and the other one is corrupted), and check that only those two are lost.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("support/omex/unreadable_unlisted_files.omex"))};
    auto omexFile {libOpenCOR::OmexFile::create(file)};

    GTEST_ASSERT_NE(omexFile, nullptr);

    auto entries {zipEntries(omexFile->contents())};

    EXPECT_EQ(entries.size(), 2);
    EXPECT_TRUE(entries.contains("cellml_2.cellml"));
    EXPECT_EQ(entries["README.txt"], "Contents of README.txt");
}

TEST(BasicOmexTest, omexFileWithMissingFiles)
{
    // Rebuild an OMEX file that has some files that are listed in its manifest, but that are missing from it, and check
    // that no empty files are added for them, unless their contents have been set.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/missing_files.omex"))};
    auto omexFile {libOpenCOR::OmexFile::create(file)};

    GTEST_ASSERT_NE(omexFile, nullptr);

    auto expectedEntries {zipEntries(file->contents())};

    EXPECT_EQ(expectedEntries.size(), 2);
    EXPECT_EQ(zipEntries(omexFile->contents()), expectedEntries);

    EXPECT_NE(omexFile->setFileContents("missing file.txt", {}), nullptr);

    expectedEntries["missing file.txt"] = "";

    EXPECT_EQ(zipEntries(omexFile->contents()), expectedEntries);
}
