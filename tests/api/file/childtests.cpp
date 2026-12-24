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
#include <libopencor>
#include <thread>

namespace {

void doTestDataset(const std::string &pNumber, const std::vector<std::string> &pSpecificChildFileNames)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/dataset_" + pNumber + ".omex"))};

    EXPECT_TRUE(file->hasChildFiles());
    EXPECT_EQ(file->childFileCount(), pSpecificChildFileNames.size() + 1);
    EXPECT_EQ(file->childFileNames().size(), pSpecificChildFileNames.size() + 1);
    EXPECT_EQ(file->childFiles().size(), pSpecificChildFileNames.size() + 1);

    size_t index {std::numeric_limits<std::size_t>::max()};
    auto simulationFile {file->childFile("simulation.json")};

    EXPECT_NE(file->childFile(++index), nullptr);
    EXPECT_NE(simulationFile, nullptr);

    for (const auto &specificChildFileName : pSpecificChildFileNames) {
        EXPECT_NE(file->childFile(++index), nullptr);
        EXPECT_NE(file->childFile(specificChildFileName), nullptr);
    }

    EXPECT_EQ(file->childFile(++index), nullptr);
    EXPECT_EQ(file->childFile(libOpenCOR::resourcePath("unknown_file.txt")), nullptr);

    EXPECT_EQ(libOpenCOR::toString(simulationFile->contents()), libOpenCOR::textFileContents(libOpenCOR::resourcePath("api/file/dataset_" + pNumber + ".json")));
}

} // namespace

TEST(ChildFileTest, noChildFiles)
{
    auto filePath {libOpenCOR::resourcePath("unknown_file.txt")};
    auto file {libOpenCOR::File::create(filePath)};

    EXPECT_FALSE(file->hasChildFiles());
    EXPECT_EQ(file->childFileCount(), 0U);
    EXPECT_EQ(file->childFileNames().size(), 0U);
    EXPECT_EQ(file->childFiles().size(), 0U);
    EXPECT_EQ(file->childFile(0), nullptr);
    EXPECT_EQ(file->childFile(filePath), nullptr);
    EXPECT_EQ(file->masterFile(), nullptr);
}

TEST(ChildFileTest, masterFile)
{
    // A master file may be flagged as such in the manifest or, if no file is flagged as such, be the only SED-ML file
    // or, if there is no SED-ML file, the only CellML file. Otherwise, there is no master file.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/cellml_file_as_master_file.omex"))};

    EXPECT_EQ(file->masterFile(), file->childFile(0));
    EXPECT_EQ(file->masterFile()->type(), libOpenCOR::File::Type::CELLML_FILE);

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.omex"));

    EXPECT_EQ(file->masterFile(), file->childFile(0));
    EXPECT_EQ(file->masterFile()->type(), libOpenCOR::File::Type::SEDML_FILE);

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_cellml_file.omex"));

    EXPECT_EQ(file->masterFile(), file->childFile(0));
    EXPECT_EQ(file->masterFile()->type(), libOpenCOR::File::Type::CELLML_FILE);

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_sedml_file.omex"));

    EXPECT_EQ(file->masterFile(), file->childFile(0));
    EXPECT_EQ(file->masterFile()->type(), libOpenCOR::File::Type::SEDML_FILE);

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_several_cellml_files.omex"));

    EXPECT_EQ(file->masterFile(), nullptr);

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_several_sedml_files.omex"));

    EXPECT_EQ(file->masterFile(), nullptr);
}

TEST(ChildFileTest, setChildFileContents)
{
    // Setting the contents of a child file replaces the contents of an existing child file or adds a new child file,
    // but only for an OMEX file and only if the child file is located within the OMEX file.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("unknown_file.txt"))};
    auto someContents {libOpenCOR::charArrayToUnsignedChars("Some contents.")};

    EXPECT_EQ(file->setChildFileContents("file.txt", someContents), nullptr);

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/dataset_135.omex"));

    EXPECT_EQ(file->setChildFileContents("../file.txt", someContents), nullptr);
    EXPECT_EQ(file->setChildFileContents("./simulation.json", someContents), file->childFile("simulation.json"));
    EXPECT_EQ(file->childFile("simulation.json")->contents(), someContents);
    EXPECT_EQ(file->childFileCount(), 2U);

    auto childFile {file->setChildFileContents("file.txt", someContents)};

    EXPECT_EQ(childFile, file->childFile("file.txt"));
    EXPECT_EQ(childFile->contents(), someContents);
    EXPECT_EQ(file->childFileCount(), 3U);
}

TEST(ChildFileTest, setChildFileContentsWithUnusableLocation)
{
    // A child file cannot be added using the location of a directory or a location that is not normalised, but such a
    // location can be used to set the contents of an existing child file, as long as it is not that of a directory.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.omex"))};
    auto someContents {libOpenCOR::charArrayToUnsignedChars("Some contents.")};

    for (const auto &fileName : {"new/", "new%2F", "new/.", "a/../b.txt", "a/%2E%2E/b.txt", "a/./b.txt", "././b.txt", "a//b.txt", "//b.txt"}) {
        EXPECT_EQ(file->setChildFileContents(fileName, someContents), nullptr);
    }

    EXPECT_EQ(file->setChildFileContents("cellml_2.cellml/", someContents), nullptr);
    EXPECT_EQ(file->childFileCount(), 2U);

    EXPECT_EQ(file->setChildFileContents("a/../cellml_2.cellml", someContents), file->childFile("cellml_2.cellml"));
    EXPECT_EQ(file->childFileCount(), 2U);

    for (const auto &fileName : {"a.txt", "./b.txt", "/c.txt", "d/e%20f.txt", "..g.txt"}) {
        EXPECT_NE(file->setChildFileContents(fileName, someContents), nullptr);
    }

    EXPECT_EQ(file->childFileCount(), 7U);
}

TEST(ChildFileTest, setChildFileContentsOfImportedFile)
{
    // Setting the contents of a child file that is imported, be it directly or indirectly, by some other child files
    // results in those other child files using its new contents.

    static const std::string VARIABLE_VALUES_FILE_NAME {"components/default-variable-values.cellml"};
    static const std::string UNITS_FILE_NAME {"components/units.cellml"};
    static const std::string INITIAL_VALUE {R"(initial_value="0" name="V_initial")"};
    static const std::string NEW_INITIAL_VALUE {R"(initial_value="10" name="V_initial")"};
    static const auto V_INDEX {0};
    static const auto V_INITIAL {0.0};
    static const auto NEW_V_INITIAL {10.0};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/hh52_with_imports.omex"))};
    auto cellmlFile {file->childFile("hh52.cellml")};
    auto variableValuesFile {file->childFile(VARIABLE_VALUES_FILE_NAME)};
    auto variableValuesContents {variableValuesFile->contents()};
    auto unitsContents {file->childFile(UNITS_FILE_NAME)->contents()};
    auto newVariableValues {libOpenCOR::toString(variableValuesContents)};
    auto someContents {libOpenCOR::charArrayToUnsignedChars("Some contents.")};
    auto document {libOpenCOR::SedDocument::create(file)};
    auto instance {document->instantiate()};

    newVariableValues.replace(newVariableValues.find(INITIAL_VALUE), INITIAL_VALUE.size(), NEW_INITIAL_VALUE);

    instance->run();

    EXPECT_EQ(instance->tasks()[0]->stateName(V_INDEX), "_model/V");
    EXPECT_EQ(instance->tasks()[0]->state(V_INDEX)[0], V_INITIAL);

    // Change the contents of a file that is directly imported.

    file->setChildFileContents(VARIABLE_VALUES_FILE_NAME, libOpenCOR::charArrayToUnsignedChars(newVariableValues.c_str()));

    auto newInstance {document->instantiate()};

    newInstance->run();

    EXPECT_FALSE(newInstance->hasIssues());
    EXPECT_EQ(newInstance->tasks()[0]->state(V_INDEX)[0], NEW_V_INITIAL);

    // An instance that was created before the change is unaffected by it.

    instance->run();

    EXPECT_FALSE(instance->hasIssues());
    EXPECT_EQ(instance->tasks()[0]->state(V_INDEX)[0], V_INITIAL);

    // Break and then fix a file that is directly imported.

    file->setChildFileContents(VARIABLE_VALUES_FILE_NAME, someContents);

    EXPECT_TRUE(cellmlFile->hasErrors());
    EXPECT_TRUE(document->instantiate()->hasErrors());

    file->setChildFileContents(VARIABLE_VALUES_FILE_NAME, variableValuesContents);

    EXPECT_FALSE(cellmlFile->hasErrors());
    EXPECT_FALSE(document->instantiate()->hasErrors());

    // Break and then fix a file that is both directly and indirectly imported.

    file->setChildFileContents(UNITS_FILE_NAME, someContents);

    EXPECT_TRUE(cellmlFile->hasErrors());
    EXPECT_TRUE(variableValuesFile->hasErrors());

    file->setChildFileContents(UNITS_FILE_NAME, unitsContents);

    EXPECT_FALSE(cellmlFile->hasErrors());
    EXPECT_FALSE(variableValuesFile->hasErrors());
}

TEST(ChildFileTest, setChildFileContentsOfMissingImportedFile)
{
    // Adding a child file that is imported, be it directly or indirectly, by another child file, but that was missing,
    // results in that other child file using it.

    auto contents {[](const std::string &pFileName) {
        return libOpenCOR::fileContents(libOpenCOR::resourcePath("support/cellml/model_with_nested_imports/" + pFileName));
    }};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/dataset_135.omex"))};
    auto modelFile {file->setChildFileContents("model.cellml", contents("model.cellml"))};
    auto unresolvedReferences {modelFile->unresolvedReferences()};

    EXPECT_TRUE(modelFile->hasErrors());

    auto componentFile {file->setChildFileContents("components/component.cellml", contents("components/component.cellml"))};

    EXPECT_EQ(unresolvedReferences, libOpenCOR::Strings({componentFile->path()}));

    unresolvedReferences = modelFile->unresolvedReferences();

    EXPECT_TRUE(modelFile->hasErrors());

    auto unitsFile {file->setChildFileContents("units.cellml", contents("units.cellml"))};

    EXPECT_EQ(unresolvedReferences, libOpenCOR::Strings({unitsFile->path()}));
    EXPECT_FALSE(modelFile->hasIssues());
    EXPECT_TRUE(modelFile->unresolvedReferences().empty());
}

TEST(ChildFileTest, omexContents)
{
    // The contents of an OMEX file are rebuilt using the current contents of its child files and, if given, the
    // serialisation of a simulation experiment description that was created from it, which is written to its master
    // file or, if its master file is a CellML file, to a new SED-ML file, which becomes its master file.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("unknown_file.txt"))};

    EXPECT_TRUE(file->omexContents().empty());

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/cellml_file_as_master_file.omex"));

    auto someContents {libOpenCOR::charArrayToUnsignedChars("Some contents.")};
    auto otherFile {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.omex"))};

    file->setChildFileContents("file.txt", someContents);

    EXPECT_TRUE(file->omexContents(libOpenCOR::SedDocument::create(otherFile)).empty());

    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "file.txt"}));
    EXPECT_EQ(omexFile->childFile("file.txt")->contents(), someContents);
    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("cellml_2.cellml"));

    auto document {libOpenCOR::SedDocument::create(file)};

    omexFile->setContents(file->omexContents(document));

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "file.txt", "cellml_2.sedml"}));
    EXPECT_EQ(omexFile->childFile("file.txt")->contents(), someContents);
    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("cellml_2.sedml"));
    EXPECT_EQ(libOpenCOR::toString(omexFile->masterFile()->contents()), document->serialise());
}

TEST(ChildFileTest, omexContentsWithNoMasterFile)
{
    // A simulation experiment description that was created from an OMEX file with no master file has no file to be
    // written to, so nothing is returned rather than an OMEX file without it. The OMEX file can, however, still be
    // rebuilt on its own.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_several_cellml_files.omex"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    EXPECT_TRUE(file->omexContents(document).empty());

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2_a.cellml", "cellml_2_b.cellml"}));
    EXPECT_EQ(omexFile->masterFile(), nullptr);
}

TEST(ChildFileTest, omexContentsWithUnknownMasterFile)
{
    // A simulation experiment description that was created from an OMEX file with an unknown master file (i.e. neither
    // a CellML file nor a SED-ML file) has no file to be written to either.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/unknown_direct_cellml_file.omex"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    EXPECT_TRUE(file->omexContents(document).empty());

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"file.cellml"}));
    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("file.cellml"));
    EXPECT_EQ(omexFile->masterFile()->contents(), file->masterFile()->contents());
}

TEST(ChildFileTest, omexContentsWithModifiedMasterFile)
{
    // A simulation experiment description that was created from a CellML file is written to a new SED-ML file, even if
    // the contents of the CellML file have since been set to something that is not a CellML file.

    auto cellmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str())};
    auto sedmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.sedml")).c_str())};
    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    for (const auto &contents : {libOpenCOR::charArrayToUnsignedChars("Some contents."), sedmlContents}) {
        auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_cellml_file.omex"))};
        auto document {libOpenCOR::SedDocument::create(file)};

        file->setChildFileContents("cellml_2.cellml", contents);

        omexFile->setContents(file->omexContents(document));

        EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "cellml_2.sedml"}));
        EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("cellml_2.sedml"));
        EXPECT_EQ(omexFile->childFile("cellml_2.cellml")->contents(), contents);
        EXPECT_EQ(libOpenCOR::toString(omexFile->masterFile()->contents()), document->serialise());

        libOpenCOR::FileManager::instance().unmanage(file);
    }

    // On the other hand, a simulation experiment description that was created from an OMEX file with an unknown master
    // file still cannot be written to the OMEX file, even if that master file has since become a CellML file.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/unknown_direct_cellml_file.omex"))};
    auto document {libOpenCOR::SedDocument::create(file)};

    file->setChildFileContents("file.cellml", cellmlContents);

    EXPECT_TRUE(file->omexContents(document).empty());

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"file.cellml"}));
    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("file.cellml"));
    EXPECT_EQ(omexFile->masterFile()->contents(), cellmlContents);
}

TEST(ChildFileTest, omexContentsWithUnlistedFiles)
{
    // The files of an OMEX file that are not listed in its manifest are not child files, but they are kept when the
    // OMEX file is rebuilt. This means that a new SED-ML file cannot be named after one of them, be it in the original
    // OMEX file or in a rebuilt one, but such a file can be replaced by adding a child file with the same name.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/unlisted_files.omex"))};

    EXPECT_EQ(file->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml"}));

    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    omexFile->setContents(file->omexContents(libOpenCOR::SedDocument::create(file)));

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "cellml_2_1.sedml"}));

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml"}));

    omexFile->setContents(omexFile->omexContents(libOpenCOR::SedDocument::create(omexFile)));

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "cellml_2_1.sedml"}));

    auto someContents {libOpenCOR::charArrayToUnsignedChars("Some contents.")};

    file->setChildFileContents("README.txt", someContents);
    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "README.txt"}));
    EXPECT_EQ(omexFile->childFile("README.txt")->contents(), someContents);
}

TEST(ChildFileTest, omexContentsWithPercentEncodedUnlistedFile)
{
    // A file that is not listed in the manifest of an OMEX file, whether it can be read or not, can also be replaced by
    // adding a child file with a percent-encoded version of its name.

    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};
    auto someContents {libOpenCOR::charArrayToUnsignedChars("Some contents.")};

    for (const auto &[omexFileName, fileName] : {std::pair {"api/file/unlisted_files.omex", "README%2Etxt"},
                                                 std::pair {"support/omex/unreadable_unlisted_files.omex", "unsupported%2Etxt"}}) {
        auto file {libOpenCOR::File::create(libOpenCOR::resourcePath(omexFileName))};

        file->setChildFileContents(fileName, someContents);
        omexFile->setContents(file->omexContents());

        EXPECT_FALSE(omexFile->hasIssues());
        EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", fileName}));
        EXPECT_EQ(omexFile->childFile(fileName)->contents(), someContents);
    }
}

TEST(ChildFileTest, omexContentsWithUnreadableIgnoredFiles)
{
    // The files of an OMEX file that are listed in its manifest, but that are ignored, are kept when the OMEX file is
    // rebuilt, unless they cannot be read (e.g. because they use an unsupported compression method or are corrupted).
    // In the OMEX file below, one of the latter is the same as other.cellml and is flagged as the master file, so
    // other.cellml must remain the master file.

    static const auto IGNORED_FILE_COUNT {4U};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/unreadable_ignored_files.omex"))};
    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    EXPECT_EQ(file->issueCount(), IGNORED_FILE_COUNT);
    EXPECT_EQ(file->masterFile(), file->childFile("other.cellml"));

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->issueCount(), 1U);
    EXPECT_EQ(omexFile->issue(0)->description(), "OMEX file: the file '../readable.txt' is not located within the OMEX file. It has been ignored.");
    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "other.cellml"}));
    EXPECT_EQ(omexFile->childFile("cellml_2.cellml")->contents(), file->childFile("cellml_2.cellml")->contents());
    EXPECT_EQ(omexFile->childFile("other.cellml")->contents(), file->childFile("other.cellml")->contents());
    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("other.cellml"));

    // The file that is flagged as the master file is located outside of the OMEX file, so it is not our master file.

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/unreadable_ignored_master_file.omex"));

    omexFile->setContents(file->omexContents());

    EXPECT_FALSE(omexFile->hasIssues());
    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml"}));
    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("cellml_2.cellml"));
}

TEST(ChildFileTest, omexFileWithUnreadableFiles)
{
    // A child file that cannot be read (e.g. because it uses an unsupported compression method or is corrupted) has no
    // contents, but it can still be the master file and have its contents set. The same is true for a child file that
    // is missing from the OMEX file, but not for the manifest if it lists itself, in which case we don't get told about
    // it.

    static const auto UNREADABLE_OR_MISSING_FILE_COUNT {6U};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/unreadable_files.omex"))};
    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};
    auto someContents {libOpenCOR::charArrayToUnsignedChars("Some contents.")};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_EQ(file->issueCount(), UNREADABLE_OR_MISSING_FILE_COUNT);
    EXPECT_EQ(file->issue(0)->description(), "OMEX file: the file 'cellml_2.sedml' cannot be extracted from the OMEX file. Its contents have been left empty.");
    EXPECT_EQ(file->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "cellml_2.sedml", "unsupported%20file.txt", "corrupted.txt", "truncated.txt", "metadata.rdf", "missing.txt", "manifest.xml"}));
    EXPECT_EQ(file->childFile("cellml_2.cellml")->type(), libOpenCOR::File::Type::CELLML_FILE);
    EXPECT_EQ(file->masterFile(), file->childFile("cellml_2.sedml"));

    for (const auto &fileName : {"cellml_2.sedml", "unsupported%20file.txt", "corrupted.txt", "truncated.txt", "metadata.rdf", "missing.txt", "manifest.xml"}) {
        EXPECT_TRUE(file->childFile(fileName)->contents().empty());
    }

    file->setChildFileContents("unsupported%20file.txt", someContents);

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->issueCount(), 1U);
    EXPECT_EQ(omexFile->issue(0)->description(), "OMEX file: the file 'missing.txt' is missing from the OMEX file. Its contents have been left empty.");
    EXPECT_EQ(omexFile->childFileNames(), file->childFileNames());
    EXPECT_EQ(omexFile->childFile("cellml_2.cellml")->contents(), file->childFile("cellml_2.cellml")->contents());
    EXPECT_EQ(omexFile->childFile("unsupported%20file.txt")->contents(), someContents);
    EXPECT_TRUE(omexFile->childFile("corrupted.txt")->contents().empty());
    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("cellml_2.sedml"));
}

TEST(ChildFileTest, omexFileWithMissingFiles)
{
    // A file that is listed in the manifest, but that is missing from the OMEX file (e.g. because it is a remote file),
    // is still missing from the rebuilt OMEX file, unless its contents have been set, even if to some empty contents.

    static const std::string OUTSIDE_WARNING {"OMEX file: the file '../file.txt' is not located within the OMEX file. It has been ignored."};
    static const std::string MISSING_WARNING {"OMEX file: the file './missing%20file.txt' is missing from the OMEX file. Its contents have been left empty."};
    static const std::string REMOTE_WARNING {"OMEX file: the file 'https://example.com/file.txt' is missing from the OMEX file. Its contents have been left empty."};
    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES {{
        {libOpenCOR::Issue::Type::WARNING, MISSING_WARNING},
        {libOpenCOR::Issue::Type::WARNING, REMOTE_WARNING},
        {libOpenCOR::Issue::Type::WARNING, OUTSIDE_WARNING},
    }};
    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES_WITH_NO_MISSING_FILE {{
        {libOpenCOR::Issue::Type::WARNING, REMOTE_WARNING},
        {libOpenCOR::Issue::Type::WARNING, OUTSIDE_WARNING},
    }};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/missing_files.omex"))};

    EXPECT_EQ_ISSUES(file, EXPECTED_ISSUES);
    EXPECT_EQ(file->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "empty.txt", "./missing%20file.txt", "https://example.com/file.txt"}));

    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    omexFile->setContents(file->omexContents());

    EXPECT_EQ_ISSUES(omexFile, EXPECTED_ISSUES);
    EXPECT_EQ(omexFile->childFileNames(), file->childFileNames());
    EXPECT_EQ(omexFile->childFile("cellml_2.cellml")->contents(), file->childFile("cellml_2.cellml")->contents());

    for (const auto &contents : {libOpenCOR::charArrayToUnsignedChars("Some contents."), libOpenCOR::UnsignedChars {}}) {
        file->setChildFileContents("missing file.txt", contents);

        omexFile->setContents(file->omexContents());

        EXPECT_EQ_ISSUES(omexFile, EXPECTED_ISSUES_WITH_NO_MISSING_FILE);
        EXPECT_EQ(omexFile->childFileNames(), file->childFileNames());
        EXPECT_EQ(omexFile->childFile("missing file.txt")->contents(), contents);
    }
}

TEST(ChildFileTest, omexFileWithUnreadableManifestFile)
{
    // An OMEX file with a manifest that cannot be read is similar to one with no manifest, except that we get told
    // about it.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/unreadable_manifest_file.omex"))};
    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};
    auto someContents {libOpenCOR::charArrayToUnsignedChars("Some contents.")};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_EQ(file->issueCount(), 1U);
    EXPECT_EQ(file->issue(0)->description(), "OMEX file: the manifest of the OMEX file cannot be extracted. The files in the OMEX file have been ignored.");
    EXPECT_FALSE(file->hasChildFiles());
    EXPECT_EQ(file->omexContents(), file->contents());

    file->setChildFileContents("file.txt", someContents);

    omexFile->setContents(file->omexContents());

    EXPECT_FALSE(omexFile->hasIssues());
    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"file.txt"}));
    EXPECT_EQ(omexFile->childFile("file.txt")->contents(), someContents);
}

TEST(ChildFileTest, omexContentsWithNoManifestFile)
{
    // An OMEX file with no manifest has no child files, so its contents are returned as is, unless some child files are
    // added to it, in which case a manifest is created for them and the original files are kept, but are not listed in
    // that manifest. It also has no master file, so a simulation experiment description that is created from it cannot
    // be written to it, unless a CellML file is added to it beforehand.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_manifest_file.omex"))};

    EXPECT_EQ(file->childFileCount(), 0);
    EXPECT_EQ(file->omexContents(), file->contents());
    EXPECT_TRUE(file->omexContents(libOpenCOR::SedDocument::create(file)).empty());

    file->setChildFileContents("cellml_2.cellml", libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str()));

    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml"}));

    omexFile->setContents(file->omexContents(libOpenCOR::SedDocument::create(file)));

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "cellml_2_1.sedml"}));
}

TEST(ChildFileTest, omexContentsWithInvalidZipFile)
{
    // A file that starts like a ZIP file is considered to be an OMEX file, even if it is not actually a ZIP file. It
    // has no child files, so its contents are returned as is, unless some child files are added to it, in which case an
    // actual OMEX file is created for them. It also has no master file, so a simulation experiment description that is
    // created from it cannot be written to it, unless a CellML file is added to it beforehand.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/invalid.omex"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars("PK\x03\x04Some contents."));

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_EQ(file->childFileCount(), 0);
    EXPECT_EQ(file->omexContents(), file->contents());
    EXPECT_TRUE(file->omexContents(libOpenCOR::SedDocument::create(file)).empty());

    file->setChildFileContents("cellml_2.cellml", libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str()));

    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml"}));

    omexFile->setContents(file->omexContents(libOpenCOR::SedDocument::create(file)));

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "cellml_2.sedml"}));
}

TEST(ChildFileTest, omexContentsWithNestedOmexFiles)
{
    // The changes made to the child files of a nested OMEX file, whatever its level, are part of the rebuilt OMEX file,
    // while a nested OMEX file that has not changed is kept as is.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.omex"))};

    file->setChildFileContents("nested.omex", file->contents());
    file->setChildFileContents("nested.omex", file->omexContents());

    auto nestedFile {file->childFile("nested.omex")};
    auto innerNestedFile {nestedFile->childFile("nested.omex")};
    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->childFile("nested.omex")->contents(), nestedFile->contents());

    // Directly set the contents of an existing child file.

    auto someContents {libOpenCOR::charArrayToUnsignedChars("Some contents.")};

    innerNestedFile->childFile("cellml_2.cellml")->setContents(someContents);

    omexFile->setContents(file->omexContents());

    auto rebuiltNestedFile {omexFile->childFile("nested.omex")};
    auto rebuiltInnerNestedFile {rebuiltNestedFile->childFile("nested.omex")};

    EXPECT_EQ(rebuiltNestedFile->childFile("cellml_2.cellml")->contents(), nestedFile->childFile("cellml_2.cellml")->contents());
    EXPECT_EQ(rebuiltInnerNestedFile->childFile("cellml_2.cellml")->contents(), someContents);
    EXPECT_EQ(rebuiltInnerNestedFile->childFile("file.txt"), nullptr);

    // Add a new child file.

    innerNestedFile->setChildFileContents("file.txt", someContents);

    omexFile->setContents(file->omexContents());

    rebuiltInnerNestedFile = omexFile->childFile("nested.omex")->childFile("nested.omex");

    EXPECT_EQ(rebuiltInnerNestedFile->childFile("cellml_2.cellml")->contents(), someContents);
    EXPECT_EQ(rebuiltInnerNestedFile->childFile("file.txt")->contents(), someContents);
}

TEST(ChildFileTest, omexContentsWithNestedOmexFileWithMissingImport)
{
    // A nested OMEX file that has not changed is kept as is, even if it has a SED-ML file which model, listed before it
    // in the manifest, has a missing import, i.e. even if loading the nested OMEX file results in that model trying to
    // resolve its imports again.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.omex"))};
    auto omexContents {libOpenCOR::File::create(libOpenCOR::resourcePath("support/omex/model_with_missing_import.omex"))->contents()};
    auto nestedFile {file->setChildFileContents("nested.omex", omexContents)};

    EXPECT_EQ(nestedFile->childFileNames(), libOpenCOR::Strings({"./model.cellml", "./simulation.sedml"}));
    EXPECT_EQ(nestedFile->unresolvedReferences().size(), 1);

    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->childFile("nested.omex")->contents(), omexContents);
}

TEST(ChildFileTest, omexContentsWithMetadataFile)
{
    // An OMEX metadata file is not a child file, but its contents can be set, in which case it becomes one. Its entry
    // in the manifest is then used as is rather than a second one being added for it, even if its location is not the
    // one that was used to set its contents.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/metadata_file.omex"))};

    EXPECT_EQ(file->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml"}));

    auto someContents {libOpenCOR::charArrayToUnsignedChars("Some contents.")};

    file->setChildFileContents("metadata.rdf", someContents);
    file->setChildFileContents("file.txt", someContents);

    EXPECT_EQ(file->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "metadata.rdf", "file.txt"}));

    // Note: the new contents are not some valid OMEX metadata, so the file is a child file of the rebuilt OMEX file.

    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    omexFile->setContents(file->omexContents());

    EXPECT_FALSE(omexFile->hasIssues());
    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "./metadata.rdf", "file.txt"}));
    EXPECT_EQ(omexFile->childFile("metadata.rdf")->contents(), someContents);
    EXPECT_EQ(omexFile->childFile("file.txt")->contents(), someContents);
}

TEST(ChildFileTest, omexContentsWithNewCellmlAndSedmlFiles)
{
    // CellML and SED-ML files that are added to an OMEX file are taken into account when creating a simulation
    // experiment description from it, and they are part of the rebuilt OMEX file.

    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES {{
        {libOpenCOR::Issue::Type::ERROR, "A simulation experiment description cannot be created using an OMEX file with no master file and several SED-ML files."},
    }};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_several_cellml_files.omex"))};
    auto cellmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str())};
    auto sedmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.sedml")).c_str())};

    file->setChildFileContents("cellml_2_c.cellml", cellmlContents);
    file->setChildFileContents("cellml_2_a.sedml", sedmlContents);
    file->setChildFileContents("cellml_2_b.sedml", sedmlContents);

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ_ISSUES(document, EXPECTED_ISSUES);

    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2_a.cellml", "cellml_2_b.cellml", "cellml_2_c.cellml", "cellml_2_a.sedml", "cellml_2_b.sedml"}));
    EXPECT_EQ(omexFile->childFile("cellml_2_c.cellml")->type(), libOpenCOR::File::Type::CELLML_FILE);
    EXPECT_EQ(omexFile->childFile("cellml_2_a.sedml")->type(), libOpenCOR::File::Type::SEDML_FILE);
    EXPECT_EQ(omexFile->childFile("cellml_2_b.sedml")->type(), libOpenCOR::File::Type::SEDML_FILE);
    EXPECT_EQ(omexFile->masterFile(), nullptr);
}

namespace {

libOpenCOR::Strings utf8ZipEntryNames(const libOpenCOR::UnsignedChars &pContents)
{
    // Return the names, in the local file headers and then in the central directory, of the entries of the given ZIP
    // file that are flagged as being encoded in UTF-8.

    static const std::string LOCAL_FILE_HEADER_SIGNATURE {"PK\x03\x04"};
    static const std::string CENTRAL_DIRECTORY_HEADER_SIGNATURE {"PK\x01\x02"};
    static constexpr size_t LOCAL_FILE_HEADER_FLAGS_OFFSET {6};
    static constexpr size_t LOCAL_FILE_HEADER_NAME_SIZE_OFFSET {26};
    static constexpr size_t LOCAL_FILE_HEADER_NAME_OFFSET {30};
    static constexpr size_t CENTRAL_DIRECTORY_HEADER_FLAGS_OFFSET {8};
    static constexpr size_t CENTRAL_DIRECTORY_HEADER_NAME_SIZE_OFFSET {28};
    static constexpr size_t CENTRAL_DIRECTORY_HEADER_NAME_OFFSET {46};
    static constexpr auto UTF8_FLAG {0x08U};

    const std::string contents {pContents.begin(), pContents.end()};
    libOpenCOR::Strings res;

    for (const auto &[signature, flagsOffset, nameSizeOffset, nameOffset] : {std::tuple {LOCAL_FILE_HEADER_SIGNATURE, LOCAL_FILE_HEADER_FLAGS_OFFSET, LOCAL_FILE_HEADER_NAME_SIZE_OFFSET, LOCAL_FILE_HEADER_NAME_OFFSET},
                                                                             std::tuple {CENTRAL_DIRECTORY_HEADER_SIGNATURE, CENTRAL_DIRECTORY_HEADER_FLAGS_OFFSET, CENTRAL_DIRECTORY_HEADER_NAME_SIZE_OFFSET, CENTRAL_DIRECTORY_HEADER_NAME_OFFSET}}) {
        for (auto i {contents.find(signature)}; i != std::string::npos; i = contents.find(signature, i + 1)) {
            if ((pContents[i + flagsOffset + 1] & UTF8_FLAG) != 0) {
                res.push_back(contents.substr(i + nameOffset, pContents[i + nameSizeOffset]));
            }
        }
    }

    return res;
}

} // namespace

TEST(ChildFileTest, omexContentsWithNonAsciiFileNames)
{
    // The non-ASCII file names of a rebuilt OMEX file are flagged as being encoded in UTF-8, so that other tools don't
    // garble them, unless they are not valid UTF-8.

    static const libOpenCOR::Strings EXPECTED_NAMES {"mod\xC3\xA8le.txt", "mod\xC3\xA8le.txt"};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.omex"))};
    auto someContents {libOpenCOR::charArrayToUnsignedChars("Some contents.")};

    EXPECT_EQ(utf8ZipEntryNames(file->omexContents()), libOpenCOR::Strings {});

    file->setChildFileContents("mod%C3%A8le.txt", someContents);
    file->setChildFileContents("mod%E8le.txt", someContents);

    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    omexFile->setContents(file->omexContents());

    EXPECT_FALSE(omexFile->hasIssues());
    EXPECT_EQ(utf8ZipEntryNames(omexFile->contents()), EXPECTED_NAMES);
    EXPECT_EQ(omexFile->childFile("mod%C3%A8le.txt")->contents(), someContents);
    EXPECT_EQ(omexFile->childFile("mod%E8le.txt")->contents(), someContents);
}

TEST(ChildFileTest, masterFileAfterSettingChildFileContents)
{
    // Setting the contents of a child file, be it an existing one or a new one, may change the master file, unless it
    // is flagged as such in the manifest. If there are then several candidates, the master file is the one that the
    // OMEX file had when it was loaded, if it is one of them.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_cellml_file.omex"))};
    auto cellmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str())};
    auto sedmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.sedml")).c_str())};
    auto someContents {libOpenCOR::charArrayToUnsignedChars("Some contents.")};

    file->setChildFileContents("other.cellml", cellmlContents);

    EXPECT_EQ(file->masterFile(), file->childFile("cellml_2.cellml"));

    file->setChildFileContents("simulation.sedml", sedmlContents);

    EXPECT_EQ(file->masterFile(), file->childFile("simulation.sedml"));

    file->setChildFileContents("other.sedml", someContents);

    EXPECT_EQ(file->masterFile(), nullptr);

    file->setChildFileContents("other.sedml", cellmlContents);

    EXPECT_EQ(file->masterFile(), file->childFile("simulation.sedml"));

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_sedml_file.omex"));

    file->setChildFileContents("other.sedml", sedmlContents);

    EXPECT_EQ(file->masterFile(), file->childFile("cellml_2.sedml"));

    file->setChildFileContents("cellml_2.sedml", cellmlContents);

    EXPECT_EQ(file->masterFile(), file->childFile("other.sedml"));

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/cellml_file_as_master_file.omex"));

    file->setChildFileContents("simulation.sedml", sedmlContents);

    EXPECT_EQ(file->masterFile(), file->childFile("cellml_2.cellml"));

    // Check that the master file that an OMEX file had when it was loaded is kept even if it comes after another
    // candidate.

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_cellml_file.omex"));

    auto omexContents {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.omex"))->contents()};
    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    file->setChildFileContents("cellml_2.cellml", omexContents);
    file->setChildFileContents("other.cellml", cellmlContents);

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("other.cellml"));

    omexFile->setChildFileContents("cellml_2.cellml", cellmlContents);

    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("other.cellml"));

    file->setChildFileContents("simulation.sedml", sedmlContents);

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("simulation.sedml"));

    omexFile->setChildFileContents("cellml_2.cellml", sedmlContents);

    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("simulation.sedml"));
}

TEST(ChildFileTest, masterFileAfterDirectlySettingChildFileContents)
{
    // Setting the contents of a child file directly, rather than through its OMEX file, may also change the master file
    // or result in several candidates, in which case the master file is flagged as such in the rebuilt OMEX file.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_sedml_file.omex"))};
    auto cellmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str())};
    auto sedmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.sedml")).c_str())};
    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    file->childFile("cellml_2.cellml")->setContents(sedmlContents);

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(file->masterFile(), file->childFile("cellml_2.sedml"));
    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("cellml_2.sedml"));

    file->childFile("cellml_2.sedml")->setContents(cellmlContents);

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(file->masterFile(), file->childFile("cellml_2.cellml"));
    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("cellml_2.cellml"));
}

TEST(ChildFileTest, concurrentMasterFileRetrievals)
{
    // The master file of an OMEX file is determined every time it is needed, which must be possible from several threads
    // at the same time.
    // Note: this has no JavaScript equivalent since JavaScript code cannot share a file between threads.

    static constexpr size_t THREAD_COUNT {8};
    static constexpr size_t RETRIEVAL_COUNT {100};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_sedml_file.omex"))};
    auto masterFile {file->childFile("cellml_2.sedml")};
    auto omexContents {file->omexContents()};
    std::vector<size_t> validRetrievalCounts(THREAD_COUNT);
    std::vector<std::thread> threads;

    threads.reserve(THREAD_COUNT);

    for (size_t i {0}; i < THREAD_COUNT; ++i) {
        threads.emplace_back([&, i] {
            for (size_t j {0}; j < RETRIEVAL_COUNT; ++j) {
                if (file->masterFile() == masterFile) {
                    ++validRetrievalCounts[i];
                }
            }

            if (file->omexContents().size() != omexContents.size()) {
                validRetrievalCounts[i] = 0;
            }
        });
    }

    for (auto &thread : threads) {
        thread.join();
    }

    EXPECT_EQ(validRetrievalCounts, std::vector<size_t>(THREAD_COUNT, RETRIEVAL_COUNT));
}

TEST(ChildFileTest, omexContentsWithSeveralMasterFileCandidates)
{
    // If several child files could be the master file, then the master file is flagged as such in the rebuilt OMEX
    // file, so that it remains the master file when the rebuilt OMEX file is loaded.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_sedml_file.omex"))};
    auto cellmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.cellml")).c_str())};
    auto sedmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.sedml")).c_str())};
    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    file->setChildFileContents("other.sedml", sedmlContents);

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.sedml", "cellml_2.cellml", "other.sedml"}));
    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("cellml_2.sedml"));

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_cellml_file.omex"));

    file->setChildFileContents("other.cellml", cellmlContents);

    omexFile->setContents(file->omexContents());

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "other.cellml"}));
    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("cellml_2.cellml"));
}

TEST(ChildFileTest, omexContentsWithFormerMasterFile)
{
    // A simulation experiment description is written to the file from which it was created or, if that file is a CellML
    // file, to a new SED-ML file, even if that file is not the master file anymore. The file to which the simulation
    // experiment description is written then becomes the master file.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_cellml_file.omex"))};
    auto sedmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.sedml")).c_str())};
    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};
    auto document {libOpenCOR::SedDocument::create(file)};

    file->setChildFileContents("simulation.sedml", sedmlContents);

    omexFile->setContents(file->omexContents(document));

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "simulation.sedml", "cellml_2.sedml"}));
    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("cellml_2.sedml"));
    EXPECT_EQ(omexFile->childFile("simulation.sedml")->contents(), sedmlContents);
    EXPECT_EQ(libOpenCOR::toString(omexFile->masterFile()->contents()), document->serialise());

    document = libOpenCOR::SedDocument::create(file);

    file->setChildFileContents("other.sedml", sedmlContents);

    EXPECT_EQ(file->masterFile(), nullptr);

    omexFile->setContents(file->omexContents(document));

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "simulation.sedml", "other.sedml"}));
    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("simulation.sedml"));
    EXPECT_EQ(omexFile->childFile("other.sedml")->contents(), sedmlContents);
    EXPECT_EQ(libOpenCOR::toString(omexFile->masterFile()->contents()), document->serialise());
}

TEST(ChildFileTest, omexContentsAfterSettingContents)
{
    // A simulation experiment description can still be written to the OMEX file from which it was created after the
    // contents of that OMEX file have been set (e.g. after having been saved), in which case it is always written to
    // the same file, which becomes the master file (again).

    static const auto OUTPUT_END_TIME {5.0};
    static const auto OTHER_OUTPUT_END_TIME {7.0};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_sedml_file.omex"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    auto simulation {std::dynamic_pointer_cast<libOpenCOR::SedUniformTimeCourse>(document->simulations()[0])};

    for (const auto &outputEndTime : {OUTPUT_END_TIME, OTHER_OUTPUT_END_TIME}) {
        simulation->setOutputEndTime(outputEndTime);
        file->setContents(file->omexContents(document));

        EXPECT_EQ(file->childFileNames(), libOpenCOR::Strings({"cellml_2.sedml", "cellml_2.cellml"}));
        EXPECT_EQ(file->masterFile(), file->childFile("cellml_2.sedml"));
        EXPECT_EQ(libOpenCOR::toString(file->masterFile()->contents()), document->serialise());
    }

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_cellml_file.omex"));
    document = libOpenCOR::SedDocument::create(file);
    simulation = std::dynamic_pointer_cast<libOpenCOR::SedUniformTimeCourse>(document->simulations()[0]);

    auto otherDocument {libOpenCOR::SedDocument::create(file)};

    for (const auto &outputEndTime : {OUTPUT_END_TIME, OTHER_OUTPUT_END_TIME}) {
        simulation->setOutputEndTime(outputEndTime);
        file->setContents(file->omexContents(document));

        EXPECT_EQ(file->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "cellml_2.sedml"}));
        EXPECT_EQ(file->masterFile(), file->childFile("cellml_2.sedml"));
        EXPECT_EQ(libOpenCOR::toString(file->masterFile()->contents()), document->serialise());
    }

    // Another simulation experiment description that was created from the same CellML file is written to its own SED-ML
    // file.

    file->setContents(file->omexContents(otherDocument));

    EXPECT_EQ(file->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "cellml_2.sedml", "cellml_2_1.sedml"}));
    EXPECT_EQ(file->masterFile(), file->childFile("cellml_2_1.sedml"));
    EXPECT_EQ(libOpenCOR::toString(file->masterFile()->contents()), otherDocument->serialise());

    file->setContents(file->omexContents(document));

    EXPECT_EQ(file->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "cellml_2.sedml", "cellml_2_1.sedml"}));
    EXPECT_EQ(file->masterFile(), file->childFile("cellml_2.sedml"));
    EXPECT_EQ(libOpenCOR::toString(file->masterFile()->contents()), document->serialise());
    EXPECT_EQ(libOpenCOR::toString(file->childFile("cellml_2_1.sedml")->contents()), otherDocument->serialise());

    // A simulation experiment description cannot be written to an OMEX file that doesn't have its original master file
    // anymore.

    file->setContents(libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/unknown_direct_cellml_file.omex"))->contents());

    EXPECT_TRUE(file->omexContents(document).empty());
}

TEST(ChildFileTest, omexContentsAfterReleasingFile)
{
    // A simulation experiment description can still be written to the OMEX file from which it was created after that
    // OMEX file has been released and then retrieved again.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_cellml_file.omex"))};
    auto document {libOpenCOR::SedDocument::create(file)};

    file = nullptr;
    file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_cellml_file.omex"));

    file->setContents(file->omexContents(document));

    EXPECT_EQ(file->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "cellml_2.sedml"}));
    EXPECT_EQ(file->masterFile(), file->childFile("cellml_2.sedml"));
    EXPECT_EQ(libOpenCOR::toString(file->masterFile()->contents()), document->serialise());
}

TEST(ChildFileTest, omexContentsWithAddedSedmlFile)
{
    // A simulation experiment description that was created from a CellML file must not replace a SED-ML file that was
    // added since then, even if it has the name of the SED-ML file to which that description would have been written.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/no_master_file_with_one_cellml_file.omex"))};
    auto sedmlContents {libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.sedml")).c_str())};
    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_FALSE(file->omexContents(document).empty());

    file->setChildFileContents("cellml_2.sedml", sedmlContents);
    file->setContents(file->omexContents(document));

    EXPECT_EQ(file->childFileNames(), libOpenCOR::Strings({"cellml_2.cellml", "cellml_2.sedml", "cellml_2_1.sedml"}));
    EXPECT_EQ(file->masterFile(), file->childFile("cellml_2_1.sedml"));
    EXPECT_EQ(file->childFile("cellml_2.sedml")->contents(), sedmlContents);
    EXPECT_EQ(libOpenCOR::toString(file->masterFile()->contents()), document->serialise());
}

TEST(ChildFileTest, updatedOmexFile)
{
    // Saving an OMEX file (e.g. after some of its simulation settings and the contents of its simulation.json file have
    // been changed in OpenCOR's Interactive view) must only change those simulation settings and child files, i.e.
    // everything else (e.g. data generators, outputs, and annotations) must be kept as is.

    static const auto OUTPUT_END_TIME {5.0};
    static const auto MAXIMUM_STEP {0.01};
    static const auto ORIGINAL_OUTPUT_END_TIME {3.0};
    static const auto ORIGINAL_MAXIMUM_STEP {0.0};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/dataset_157.omex"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    auto simulation {std::dynamic_pointer_cast<libOpenCOR::SedUniformTimeCourse>(document->simulations()[0])};
    auto cvode {std::dynamic_pointer_cast<libOpenCOR::SolverCvode>(simulation->odeSolver())};
    auto someContents {libOpenCOR::charArrayToUnsignedChars("Some contents.")};

    simulation->setOutputEndTime(OUTPUT_END_TIME);
    cvode->setMaximumStep(MAXIMUM_STEP);
    file->setChildFileContents("simulation.json", someContents);

    auto omexFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/rebuilt.omex"), false)};

    omexFile->setContents(file->omexContents(document));

    EXPECT_EQ(omexFile->childFileNames(), libOpenCOR::Strings({"fabbri_et_al_based_composite_SAN_model.sedml", "fabbri_et_al_based_composite_SAN_model.cellml", "simulation.json"}));
    EXPECT_EQ(omexFile->masterFile(), omexFile->childFile("fabbri_et_al_based_composite_SAN_model.sedml"));
    EXPECT_EQ(omexFile->childFile("fabbri_et_al_based_composite_SAN_model.cellml")->contents(), file->childFile("fabbri_et_al_based_composite_SAN_model.cellml")->contents());
    EXPECT_EQ(omexFile->childFile("simulation.json")->contents(), someContents);
    EXPECT_EQ(libOpenCOR::toString(omexFile->masterFile()->contents()), document->serialise());

    auto rebuiltDocument {libOpenCOR::SedDocument::create(omexFile)};
    auto rebuiltSimulation {std::dynamic_pointer_cast<libOpenCOR::SedUniformTimeCourse>(rebuiltDocument->simulations()[0])};
    auto rebuiltCvode {std::dynamic_pointer_cast<libOpenCOR::SolverCvode>(rebuiltSimulation->odeSolver())};

    EXPECT_EQ(rebuiltSimulation->outputEndTime(), OUTPUT_END_TIME);
    EXPECT_EQ(rebuiltCvode->maximumStep(), MAXIMUM_STEP);

    rebuiltSimulation->setOutputEndTime(ORIGINAL_OUTPUT_END_TIME);
    rebuiltCvode->setMaximumStep(ORIGINAL_MAXIMUM_STEP);

    EXPECT_EQ(rebuiltDocument->serialise(), libOpenCOR::SedDocument::create(file)->serialise());
}

TEST(ChildFileTest, dataset135)
{
    doTestDataset("135", {"HumanSAN_Fabbri_Fantini_Wilders_Severi_2017.cellml"});
}

TEST(ChildFileTest, dataset157)
{
    doTestDataset("157", {"fabbri_et_al_based_composite_SAN_model.cellml", "fabbri_et_al_based_composite_SAN_model.sedml"});
}

TEST(ChildFileTest, remoteVirtualOmexFiles)
{
    // Two remote OMEX files that are not downloaded must not share their child files.

    auto file135 {libOpenCOR::File::create(std::string(libOpenCOR::REMOTE_BASE_PATH) + "/api/file/dataset_135.omex", false)};
    auto file157 {libOpenCOR::File::create(std::string(libOpenCOR::REMOTE_BASE_PATH) + "/api/file/dataset_157.omex", false)};

    file135->setContents(libOpenCOR::fileContents(libOpenCOR::resourcePath("api/file/dataset_135.omex")));
    file157->setContents(libOpenCOR::fileContents(libOpenCOR::resourcePath("api/file/dataset_157.omex")));

    EXPECT_EQ(file135->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_EQ(file157->type(), libOpenCOR::File::Type::OMEX_FILE);

    auto simulationFile135 {file135->childFile("simulation.json")};
    auto simulationFile157 {file157->childFile("simulation.json")};

    GTEST_ASSERT_NE(simulationFile135, nullptr);
    GTEST_ASSERT_NE(simulationFile157, nullptr);
    EXPECT_NE(simulationFile135, simulationFile157);
    EXPECT_EQ(libOpenCOR::toString(simulationFile135->contents()), libOpenCOR::textFileContents(libOpenCOR::resourcePath("api/file/dataset_135.json")));
    EXPECT_EQ(libOpenCOR::toString(simulationFile157->contents()), libOpenCOR::textFileContents(libOpenCOR::resourcePath("api/file/dataset_157.json")));
}

TEST(ChildFileTest, remoteOmexFile)
{
    // The child files of a remote OMEX file must be retrievable using their file name, even if the local copy of the
    // OMEX file is in a directory that is accessed through a symbolic link (e.g. on macOS, the temporary directory is
    // "/var/...", which is a symbolic link to "/private/var/...").
    // Note: this has no JavaScript equivalent since our JavaScript bindings never retrieve the contents of a file, so a
    //       remote file is never downloaded.

    auto file {libOpenCOR::File::create(std::string(libOpenCOR::REMOTE_BASE_PATH) + "/api/file/dataset_135.omex")};
    auto simulationFile {file->childFile("simulation.json")};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::OMEX_FILE);
    GTEST_ASSERT_NE(simulationFile, nullptr);
    EXPECT_EQ(libOpenCOR::toString(simulationFile->contents()), libOpenCOR::textFileContents(libOpenCOR::resourcePath("api/file/dataset_135.json")));
}

TEST(ChildFileTest, omexFileReplacedWithOtherContents)
{
    // Replacing the contents of an OMEX file with some other contents must release its child files.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.omex"))};
    auto &fileManager {libOpenCOR::FileManager::instance()};

    EXPECT_EQ(fileManager.fileCount(), 3U);

    file->setContents(libOpenCOR::fileContents(libOpenCOR::resourcePath("cellml_2.cellml")));

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::CELLML_FILE);
    EXPECT_FALSE(file->hasChildFiles());
    EXPECT_EQ(fileManager.fileCount(), 1U);
}

TEST(ChildFileTest, omexFileWithFilesOutsideOfIt)
{
    // An OMEX file may reference files that are located outside of it (e.g. "../sibling.cellml" or even the OMEX file
    // itself), in which case they must be ignored rather than replace the contents of another managed file (or result
    // in an infinite recursion).

    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES {{
        {libOpenCOR::Issue::Type::WARNING, "OMEX file: the file '../sibling.cellml' is not located within the OMEX file. It has been ignored."},
        {libOpenCOR::Issue::Type::WARNING, "OMEX file: the file '%2E%2E/encoded_sibling.cellml' is not located within the OMEX file. It has been ignored."},
        {libOpenCOR::Issue::Type::WARNING, "OMEX file: the file '../entries_outside_of_archive.omex' is not located within the OMEX file. It has been ignored."},
    }};

    auto sibling {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/sibling.cellml"), false)};
    auto someContents {libOpenCOR::charArrayToUnsignedChars("Some contents.")};

    sibling->setContents(someContents);

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/entries_outside_of_archive.omex"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_EQ(file->childFileCount(), 1U);
    EXPECT_NE(file->childFile("model.cellml"), nullptr);
    EXPECT_EQ_ISSUES(file, EXPECTED_ISSUES);
    EXPECT_EQ(sibling->contents(), someContents);
    EXPECT_EQ(libOpenCOR::FileManager::instance().fileCount(), 3U);
}

#ifndef BUILDING_ON_WINDOWS
TEST(ChildFileTest, omexFileWithFilesOutsideOfItThroughSymbolicLink)
{
    // The files of an OMEX file are located in a directory which name is that of the OMEX file followed by ".contents".
    // If such a directory happens to exist and to be a symbolic link then the ".." components that follow it are kept
    // (see canonicalFileName()), but the files they refer to are still located outside of the OMEX file, so they must
    // still be ignored.
    // Note: a symbolic link usually requires some special privileges on Windows.

    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES {{
        {libOpenCOR::Issue::Type::WARNING, "OMEX file: the file '../sibling.cellml' is not located within the OMEX file. It has been ignored."},
        {libOpenCOR::Issue::Type::WARNING, "OMEX file: the file '%2E%2E/encoded_sibling.cellml' is not located within the OMEX file. It has been ignored."},
        {libOpenCOR::Issue::Type::WARNING, "OMEX file: the file '../entries_outside_of_archive.omex' is not located within the OMEX file. It has been ignored."},
    }};

    auto dir {std::filesystem::temp_directory_path() / "libopencor_omex_file_with_files_outside_of_it_through_symbolic_link"};

    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir / "real");
    std::filesystem::create_directories(dir / "cwd");
    std::filesystem::copy_file(libOpenCOR::resourcePath("api/file/entries_outside_of_archive.omex"), dir / "cwd/entries_outside_of_archive.omex");
    std::filesystem::create_directory_symlink("../real", dir / "cwd/entries_outside_of_archive.omex.contents");

    auto origDir {std::filesystem::current_path()};

    std::filesystem::current_path(dir / "cwd");

    auto file {libOpenCOR::File::create("entries_outside_of_archive.omex")};

    std::filesystem::current_path(origDir);

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_EQ(file->childFileCount(), 1U);
    EXPECT_NE(file->childFile("model.cellml"), nullptr);
    EXPECT_EQ_ISSUES(file, EXPECTED_ISSUES);
    EXPECT_EQ(libOpenCOR::FileManager::instance().fileCount(), 2U);

    std::filesystem::remove_all(dir);
}
#endif

TEST(ChildFileTest, omexFileWithPercentEncodedLocations)
{
    // A location is a URI reference, so it may be percent-encoded (e.g. "./my%20file.txt"), in which case the name of
    // its ZIP entry should be its decoded location (e.g. "my file.txt"), although some tools use the location itself
    // (e.g. "other%20file.txt"). Either way, a child file must have the contents of its ZIP entry and be retrievable
    // using either its location or its file name.
    // Note: the ZIP entry for "./my%2520file.txt" is "my%20file.txt", so it must not be used for "./my%20file.txt".

    static const std::vector<std::pair<std::string, std::string>> LOCATIONS_AND_FILE_NAMES {
        {"./file.txt", "file.txt"},
        {"./my%20file.txt", "my file.txt"},
        {"./my%2520file.txt", "my%20file.txt"},
        {"./other%20file.txt", "other file.txt"},
    };

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/percent_encoded_locations.omex"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_FALSE(file->hasIssues());
    EXPECT_EQ(file->childFileCount(), LOCATIONS_AND_FILE_NAMES.size());

    for (size_t i {0}; i < LOCATIONS_AND_FILE_NAMES.size(); ++i) {
        const auto &[location, fileName] {LOCATIONS_AND_FILE_NAMES[i]};
        auto childFile {file->childFile(location)};

        GTEST_ASSERT_NE(childFile, nullptr);
        EXPECT_EQ(file->childFileNames()[i], location);
        EXPECT_EQ(file->childFile(i), childFile);
        EXPECT_EQ(file->childFile(fileName), childFile);
        EXPECT_EQ(libOpenCOR::toString(childFile->contents()), fileName);
    }
}

TEST(ChildFileTest, omexFileWithNonUtf8Locations)
{
    // A location may get percent-decoded to a file name that is not valid UTF-8 (e.g. "./%FF.txt" gets decoded to
    // "\xFF.txt") or that has a character outside of the Basic Multilingual Plane (e.g. "./%F0%9F%98%80.txt" gets
    // decoded to an emoji), which must not result in an exception being thrown. Either way, a child file must have the
    // contents of its ZIP entry and be retrievable using either its location or its file name.
    // Note: the contents of a ZIP entry is the location of its child file.

    static const std::vector<std::pair<std::string, std::string>> LOCATIONS_AND_FILE_NAMES {
        {"./%FF.txt", "\xFF.txt"},
        {"./%F0%9F%98%80.txt", "\xF0\x9F\x98\x80.txt"},
    };

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/non_utf8_locations.omex"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_FALSE(file->hasIssues());
    EXPECT_EQ(file->childFileCount(), LOCATIONS_AND_FILE_NAMES.size());

    for (size_t i {0}; i < LOCATIONS_AND_FILE_NAMES.size(); ++i) {
        const auto &[location, fileName] {LOCATIONS_AND_FILE_NAMES[i]};
        auto childFile {file->childFile(location)};

        GTEST_ASSERT_NE(childFile, nullptr);
        EXPECT_EQ(file->childFileNames()[i], location);
        EXPECT_EQ(file->childFile(i), childFile);
        EXPECT_EQ(file->childFile(fileName), childFile);
        EXPECT_TRUE(childFile->fileName().ends_with(fileName));
        EXPECT_EQ(libOpenCOR::toString(childFile->contents()), location);
    }
}

TEST(ChildFileTest, omexFileWithDuplicateLocations)
{
    // Different locations may refer to the same file (e.g. "./my%20file.txt" and "./my file.txt", or "./file.txt" and
    // "file.txt"), in which case only the first one is kept and the other ones are ignored. The ignored locations can,
    // however, still be used to retrieve the child file since they refer to the same file.

    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES {{
        {libOpenCOR::Issue::Type::WARNING, "OMEX file: the file 'file.txt' is the same as the file './file.txt'. It has been ignored."},
        {libOpenCOR::Issue::Type::WARNING, "OMEX file: the file './my file.txt' is the same as the file './my%20file.txt'. It has been ignored."},
        {libOpenCOR::Issue::Type::WARNING, "OMEX file: the file './other%20file.txt' is the same as the file './other file.txt'. It has been ignored."},
    }};
    static const std::vector<std::tuple<std::string, std::string, std::string>> LOCATIONS_FILE_NAMES_AND_DUPLICATE_LOCATIONS {
        {"./file.txt", "file.txt", "file.txt"},
        {"./my%20file.txt", "my file.txt", "./my file.txt"},
        {"./other file.txt", "other file.txt", "./other%20file.txt"},
    };

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/duplicate_locations.omex"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_EQ_ISSUES(file, EXPECTED_ISSUES);
    EXPECT_EQ(file->childFileCount(), LOCATIONS_FILE_NAMES_AND_DUPLICATE_LOCATIONS.size());

    for (size_t i {0}; i < LOCATIONS_FILE_NAMES_AND_DUPLICATE_LOCATIONS.size(); ++i) {
        const auto &[location, fileName, duplicateLocation] {LOCATIONS_FILE_NAMES_AND_DUPLICATE_LOCATIONS[i]};
        auto childFile {file->childFile(location)};

        GTEST_ASSERT_NE(childFile, nullptr);
        EXPECT_EQ(file->childFileNames()[i], location);
        EXPECT_EQ(file->childFile(i), childFile);
        EXPECT_EQ(file->childFile(fileName), childFile);
        EXPECT_EQ(file->childFile(duplicateLocation), childFile);
        EXPECT_EQ(libOpenCOR::toString(childFile->contents()), fileName);
    }

    EXPECT_EQ(libOpenCOR::FileManager::instance().fileCount(), 4U);
}

TEST(ChildFileTest, omexFileWithSelfReferencingLocations)
{
    // Locations that refer to the OMEX file itself (e.g. ".", "./", or "/") are not child files of the OMEX file.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/file/self_referencing_locations.omex"))};

    EXPECT_EQ(file->type(), libOpenCOR::File::Type::OMEX_FILE);
    EXPECT_FALSE(file->hasIssues());
    EXPECT_EQ(file->childFileCount(), 1U);
    EXPECT_EQ(file->childFileNames()[0], "./file.txt");
    EXPECT_EQ(libOpenCOR::toString(file->childFile(0)->contents()), "file.txt");
    EXPECT_EQ(file->childFile("./"), nullptr);
    EXPECT_EQ(file->childFile("/"), nullptr);
    EXPECT_EQ(libOpenCOR::FileManager::instance().fileCount(), 2U);
}
