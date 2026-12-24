# Copyright libOpenCOR contributors.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.


import libopencor as loc
import os
import platform
import pytest
import shutil
import tempfile
import threading
import utils


def do_test_dataset(number, specific_child_file_names):
    file = loc.File(utils.resource_path("api/file/dataset_" + str(number) + ".omex"))

    assert file.has_child_files
    assert file.child_file_count == len(specific_child_file_names) + 1
    assert len(file.child_file_names) == len(specific_child_file_names) + 1
    assert len(file.child_files) == len(specific_child_file_names) + 1

    index = 0
    simulation_file = file.child_file("simulation.json")

    assert file.child_file(index) is not None
    assert simulation_file is not None

    for specific_child_file_name in specific_child_file_names:
        index += 1

        assert file.child_file(index) is not None
        assert file.child_file(specific_child_file_name) is not None

    assert file.child_file(index + 1) is None
    assert file.child_file(utils.resource_path("unknown_file.txt")) is None

    assert utils.to_string(simulation_file.contents) == utils.text_file_contents(
        utils.resource_path("api/file/dataset_" + str(number) + ".json")
    )


def test_no_child_files():
    file_path = utils.resource_path("unknown_file.txt")
    file = loc.File(file_path)

    assert not file.has_child_files
    assert file.child_file_count == 0
    assert len(file.child_file_names) == 0
    assert len(file.child_files) == 0
    assert file.child_file(0) is None
    assert file.child_file(file_path) is None
    assert file.master_file is None


def test_master_file():
    # A master file may be flagged as such in the manifest or, if no file is flagged as such, be the only SED-ML file
    # or, if there is no SED-ML file, the only CellML file. Otherwise, there is no master file.

    file = loc.File(utils.resource_path("api/sed/cellml_file_as_master_file.omex"))

    assert file.master_file == file.child_file(0)
    assert file.master_file.type == loc.File.Type.CellmlFile

    file = loc.File(utils.resource_path("cellml_2.omex"))

    assert file.master_file == file.child_file(0)
    assert file.master_file.type == loc.File.Type.SedmlFile

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_one_cellml_file.omex")
    )

    assert file.master_file == file.child_file(0)
    assert file.master_file.type == loc.File.Type.CellmlFile

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_one_sedml_file.omex")
    )

    assert file.master_file == file.child_file(0)
    assert file.master_file.type == loc.File.Type.SedmlFile

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_several_cellml_files.omex")
    )

    assert file.master_file is None

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_several_sedml_files.omex")
    )

    assert file.master_file is None


def test_set_child_file_contents():
    # Setting the contents of a child file replaces the contents of an existing child file or adds a new child file, but
    # only for an OMEX file and only if the child file is located within the OMEX file.

    file = loc.File(utils.resource_path("unknown_file.txt"))
    some_contents = utils.text_to_list("Some contents.")

    assert file.set_child_file_contents("file.txt", some_contents) is None

    file = loc.File(utils.resource_path("api/file/dataset_135.omex"))

    assert file.set_child_file_contents("../file.txt", some_contents) is None
    assert file.set_child_file_contents(
        "./simulation.json", some_contents
    ) == file.child_file("simulation.json")
    assert file.child_file("simulation.json").contents == some_contents
    assert file.child_file_count == 2

    child_file = file.set_child_file_contents("file.txt", some_contents)

    assert child_file == file.child_file("file.txt")
    assert child_file.contents == some_contents
    assert file.child_file_count == 3


def test_set_child_file_contents_with_unusable_location():
    # A child file cannot be added using the location of a directory or a location that is not normalised, but such a
    # location can be used to set the contents of an existing child file, as long as it is not that of a directory.

    file = loc.File(utils.resource_path("cellml_2.omex"))
    some_contents = utils.text_to_list("Some contents.")

    for file_name in [
        "new/",
        "new%2F",
        "new/.",
        "a/../b.txt",
        "a/%2E%2E/b.txt",
        "a/./b.txt",
        "././b.txt",
        "a//b.txt",
        "//b.txt",
    ]:
        assert file.set_child_file_contents(file_name, some_contents) is None

    assert file.set_child_file_contents("cellml_2.cellml/", some_contents) is None
    assert file.child_file_count == 2

    assert file.set_child_file_contents(
        "a/../cellml_2.cellml", some_contents
    ) == file.child_file("cellml_2.cellml")
    assert file.child_file_count == 2

    for file_name in ["a.txt", "./b.txt", "/c.txt", "d/e%20f.txt", "..g.txt"]:
        assert file.set_child_file_contents(file_name, some_contents) is not None

    assert file.child_file_count == 7


def test_set_child_file_contents_of_imported_file():
    # Setting the contents of a child file that is imported, be it directly or indirectly, by some other child files
    # results in those other child files using its new contents.

    VARIABLE_VALUES_FILE_NAME = "components/default-variable-values.cellml"
    UNITS_FILE_NAME = "components/units.cellml"
    INITIAL_VALUE = 'initial_value="0" name="V_initial"'
    NEW_INITIAL_VALUE = 'initial_value="10" name="V_initial"'
    V_INDEX = 0
    V_INITIAL = 0.0
    NEW_V_INITIAL = 10.0

    file = loc.File(utils.resource_path("api/file/hh52_with_imports.omex"))
    cellml_file = file.child_file("hh52.cellml")
    variable_values_file = file.child_file(VARIABLE_VALUES_FILE_NAME)
    variable_values_contents = variable_values_file.contents
    units_contents = file.child_file(UNITS_FILE_NAME).contents
    new_variable_values = utils.to_string(variable_values_contents)
    some_contents = utils.text_to_list("Some contents.")
    document = loc.SedDocument(file)
    instance = document.instantiate()

    new_variable_values = new_variable_values.replace(INITIAL_VALUE, NEW_INITIAL_VALUE)

    instance.run()

    assert instance.tasks[0].state_name(V_INDEX) == "_model/V"
    assert instance.tasks[0].state(V_INDEX)[0] == V_INITIAL

    # Change the contents of a file that is directly imported.

    file.set_child_file_contents(
        VARIABLE_VALUES_FILE_NAME, utils.text_to_list(new_variable_values)
    )

    new_instance = document.instantiate()

    new_instance.run()

    assert not new_instance.has_issues
    assert new_instance.tasks[0].state(V_INDEX)[0] == NEW_V_INITIAL

    # An instance that was created before the change is unaffected by it.

    instance.run()

    assert not instance.has_issues
    assert instance.tasks[0].state(V_INDEX)[0] == V_INITIAL

    # Break and then fix a file that is directly imported.

    file.set_child_file_contents(VARIABLE_VALUES_FILE_NAME, some_contents)

    assert cellml_file.has_errors
    assert document.instantiate().has_errors

    file.set_child_file_contents(VARIABLE_VALUES_FILE_NAME, variable_values_contents)

    assert not cellml_file.has_errors
    assert not document.instantiate().has_errors

    # Break and then fix a file that is both directly and indirectly imported.

    file.set_child_file_contents(UNITS_FILE_NAME, some_contents)

    assert cellml_file.has_errors
    assert variable_values_file.has_errors

    file.set_child_file_contents(UNITS_FILE_NAME, units_contents)

    assert not cellml_file.has_errors
    assert not variable_values_file.has_errors


def test_set_child_file_contents_of_missing_imported_file():
    # Adding a child file that is imported, be it directly or indirectly, by another child file, but that was missing,
    # results in that other child file using it.

    def contents(file_name):
        return utils.text_to_list(
            utils.text_file_contents(
                utils.resource_path(
                    "support/cellml/model_with_nested_imports/" + file_name
                )
            )
        )

    file = loc.File(utils.resource_path("api/file/dataset_135.omex"))
    model_file = file.set_child_file_contents("model.cellml", contents("model.cellml"))
    unresolved_references = model_file.unresolved_references

    assert model_file.has_errors

    component_file = file.set_child_file_contents(
        "components/component.cellml", contents("components/component.cellml")
    )

    assert unresolved_references == [component_file.path]

    unresolved_references = model_file.unresolved_references

    assert model_file.has_errors

    units_file = file.set_child_file_contents("units.cellml", contents("units.cellml"))

    assert unresolved_references == [units_file.path]
    assert not model_file.has_issues
    assert model_file.unresolved_references == []


def test_omex_contents():
    # The contents of an OMEX file are rebuilt using the current contents of its child files and, if given, the
    # serialisation of a simulation experiment description that was created from it, which is written to its master file
    # or, if its master file is a CellML file, to a new SED-ML file, which becomes its master file.

    file = loc.File(utils.resource_path("unknown_file.txt"))

    assert file.omex_contents() == []

    file = loc.File(utils.resource_path("api/sed/cellml_file_as_master_file.omex"))

    some_contents = utils.text_to_list("Some contents.")
    other_file = loc.File(utils.resource_path("cellml_2.omex"))

    file.set_child_file_contents("file.txt", some_contents)

    assert file.omex_contents(loc.SedDocument(other_file)) == []

    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    omex_file.contents = file.omex_contents()

    assert omex_file.child_file_names == ["cellml_2.cellml", "file.txt"]
    assert omex_file.child_file("file.txt").contents == some_contents
    assert omex_file.master_file == omex_file.child_file("cellml_2.cellml")

    document = loc.SedDocument(file)

    omex_file.contents = file.omex_contents(document)

    assert omex_file.child_file_names == [
        "cellml_2.cellml",
        "file.txt",
        "cellml_2.sedml",
    ]
    assert omex_file.child_file("file.txt").contents == some_contents
    assert omex_file.master_file == omex_file.child_file("cellml_2.sedml")
    assert utils.to_string(omex_file.master_file.contents) == document.serialise()


def test_omex_contents_with_no_master_file():
    # A simulation experiment description that was created from an OMEX file with no master file has no file to be
    # written to, so nothing is returned rather than an OMEX file without it. The OMEX file can, however, still be
    # rebuilt on its own.

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_several_cellml_files.omex")
    )
    document = loc.SedDocument(file)
    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    assert file.omex_contents(document) == []

    omex_file.contents = file.omex_contents()

    assert omex_file.child_file_names == ["cellml_2_a.cellml", "cellml_2_b.cellml"]
    assert omex_file.master_file is None


def test_omex_contents_with_unknown_master_file():
    # A simulation experiment description that was created from an OMEX file with an unknown master file (i.e. neither a
    # CellML file nor a SED-ML file) has no file to be written to either.

    file = loc.File(utils.resource_path("api/sed/unknown_direct_cellml_file.omex"))
    document = loc.SedDocument(file)
    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    assert file.omex_contents(document) == []

    omex_file.contents = file.omex_contents()

    assert omex_file.child_file_names == ["file.cellml"]
    assert omex_file.master_file == omex_file.child_file("file.cellml")
    assert omex_file.master_file.contents == file.master_file.contents


def test_omex_contents_with_modified_master_file():
    # A simulation experiment description that was created from a CellML file is written to a new SED-ML file, even if
    # the contents of the CellML file have since been set to something that is not a CellML file.

    cellml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )
    sedml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.sedml"))
    )
    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    for contents in [utils.text_to_list("Some contents."), sedml_contents]:
        file = loc.File(
            utils.resource_path("api/sed/no_master_file_with_one_cellml_file.omex")
        )
        document = loc.SedDocument(file)

        file.set_child_file_contents("cellml_2.cellml", contents)

        omex_file.contents = file.omex_contents(document)

        assert omex_file.child_file_names == ["cellml_2.cellml", "cellml_2.sedml"]
        assert omex_file.master_file == omex_file.child_file("cellml_2.sedml")
        assert omex_file.child_file("cellml_2.cellml").contents == contents
        assert utils.to_string(omex_file.master_file.contents) == document.serialise()

        loc.FileManager.instance().unmanage(file)

    # On the other hand, a simulation experiment description that was created from an OMEX file with an unknown master
    # file still cannot be written to the OMEX file, even if that master file has since become a CellML file.

    file = loc.File(utils.resource_path("api/sed/unknown_direct_cellml_file.omex"))
    document = loc.SedDocument(file)

    file.set_child_file_contents("file.cellml", cellml_contents)

    assert file.omex_contents(document) == []

    omex_file.contents = file.omex_contents()

    assert omex_file.child_file_names == ["file.cellml"]
    assert omex_file.master_file == omex_file.child_file("file.cellml")
    assert omex_file.master_file.contents == cellml_contents


def test_omex_contents_with_unlisted_files():
    # The files of an OMEX file that are not listed in its manifest are not child files, but they are kept when the OMEX
    # file is rebuilt. This means that a new SED-ML file cannot be named after one of them, be it in the original OMEX
    # file or in a rebuilt one, but such a file can be replaced by adding a child file with the same name.

    file = loc.File(utils.resource_path("api/file/unlisted_files.omex"))

    assert file.child_file_names == ["cellml_2.cellml"]

    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    omex_file.contents = file.omex_contents(loc.SedDocument(file))

    assert omex_file.child_file_names == ["cellml_2.cellml", "cellml_2_1.sedml"]

    omex_file.contents = file.omex_contents()

    assert omex_file.child_file_names == ["cellml_2.cellml"]

    omex_file.contents = omex_file.omex_contents(loc.SedDocument(omex_file))

    assert omex_file.child_file_names == ["cellml_2.cellml", "cellml_2_1.sedml"]

    some_contents = utils.text_to_list("Some contents.")

    file.set_child_file_contents("README.txt", some_contents)
    omex_file.contents = file.omex_contents()

    assert omex_file.child_file_names == ["cellml_2.cellml", "README.txt"]
    assert omex_file.child_file("README.txt").contents == some_contents


def test_omex_contents_with_percent_encoded_unlisted_file():
    # A file that is not listed in the manifest of an OMEX file, whether it can be read or not, can also be replaced by
    # adding a child file with a percent-encoded version of its name.

    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)
    some_contents = utils.text_to_list("Some contents.")

    for omex_file_name, file_name in [
        ("api/file/unlisted_files.omex", "README%2Etxt"),
        ("support/omex/unreadable_unlisted_files.omex", "unsupported%2Etxt"),
    ]:
        file = loc.File(utils.resource_path(omex_file_name))

        file.set_child_file_contents(file_name, some_contents)
        omex_file.contents = file.omex_contents()

        assert not omex_file.has_issues
        assert omex_file.child_file_names == ["cellml_2.cellml", file_name]
        assert omex_file.child_file(file_name).contents == some_contents


def test_omex_contents_with_unreadable_ignored_files():
    # The files of an OMEX file that are listed in its manifest, but that are ignored, are kept when the OMEX file is
    # rebuilt, unless they cannot be read (e.g. because they use an unsupported compression method or are corrupted). In
    # the OMEX file below, one of the latter is the same as other.cellml and is flagged as the master file, so
    # other.cellml must remain the master file.

    IGNORED_FILE_COUNT = 4

    file = loc.File(utils.resource_path("api/file/unreadable_ignored_files.omex"))
    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    assert file.issue_count == IGNORED_FILE_COUNT
    assert file.master_file == file.child_file("other.cellml")

    omex_file.contents = file.omex_contents()

    assert omex_file.issue_count == 1
    assert (
        omex_file.issue(0).description
        == "OMEX file: the file '../readable.txt' is not located within the OMEX file. It has been ignored."
    )
    assert omex_file.child_file_names == ["cellml_2.cellml", "other.cellml"]
    assert (
        omex_file.child_file("cellml_2.cellml").contents
        == file.child_file("cellml_2.cellml").contents
    )
    assert (
        omex_file.child_file("other.cellml").contents
        == file.child_file("other.cellml").contents
    )
    assert omex_file.master_file == omex_file.child_file("other.cellml")

    # The file that is flagged as the master file is located outside of the OMEX file, so it is not our master file.

    file = loc.File(utils.resource_path("api/file/unreadable_ignored_master_file.omex"))

    omex_file.contents = file.omex_contents()

    assert not omex_file.has_issues
    assert omex_file.child_file_names == ["cellml_2.cellml"]
    assert omex_file.master_file == omex_file.child_file("cellml_2.cellml")


def test_omex_file_with_unreadable_files():
    # A child file that cannot be read (e.g. because it uses an unsupported compression method or is corrupted) has no
    # contents, but it can still be the master file and have its contents set. The same is true for a child file that is
    # missing from the OMEX file, but not for the manifest if it lists itself, in which case we don't get told about it.

    UNREADABLE_OR_MISSING_FILE_COUNT = 6

    file = loc.File(utils.resource_path("api/file/unreadable_files.omex"))
    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)
    some_contents = utils.text_to_list("Some contents.")

    assert file.type == loc.File.Type.OmexFile
    assert file.issue_count == UNREADABLE_OR_MISSING_FILE_COUNT
    assert (
        file.issue(0).description
        == "OMEX file: the file 'cellml_2.sedml' cannot be extracted from the OMEX file. Its contents have been left empty."
    )
    assert file.child_file_names == [
        "cellml_2.cellml",
        "cellml_2.sedml",
        "unsupported%20file.txt",
        "corrupted.txt",
        "truncated.txt",
        "metadata.rdf",
        "missing.txt",
        "manifest.xml",
    ]
    assert file.child_file("cellml_2.cellml").type == loc.File.Type.CellmlFile
    assert file.master_file == file.child_file("cellml_2.sedml")

    for file_name in [
        "cellml_2.sedml",
        "unsupported%20file.txt",
        "corrupted.txt",
        "truncated.txt",
        "metadata.rdf",
        "missing.txt",
        "manifest.xml",
    ]:
        assert len(file.child_file(file_name).contents) == 0

    file.set_child_file_contents("unsupported%20file.txt", some_contents)

    omex_file.contents = file.omex_contents()

    assert omex_file.issue_count == 1
    assert (
        omex_file.issue(0).description
        == "OMEX file: the file 'missing.txt' is missing from the OMEX file. Its contents have been left empty."
    )
    assert omex_file.child_file_names == file.child_file_names
    assert (
        omex_file.child_file("cellml_2.cellml").contents
        == file.child_file("cellml_2.cellml").contents
    )
    assert omex_file.child_file("unsupported%20file.txt").contents == some_contents
    assert len(omex_file.child_file("corrupted.txt").contents) == 0
    assert omex_file.master_file == omex_file.child_file("cellml_2.sedml")


def test_omex_file_with_missing_files():
    # A file that is listed in the manifest, but that is missing from the OMEX file (e.g. because it is a remote file),
    # is still missing from the rebuilt OMEX file, unless its contents have been set, even if to some empty contents.

    OUTSIDE_WARNING = "OMEX file: the file '../file.txt' is not located within the OMEX file. It has been ignored."
    MISSING_WARNING = "OMEX file: the file './missing%20file.txt' is missing from the OMEX file. Its contents have been left empty."
    REMOTE_WARNING = "OMEX file: the file 'https://example.com/file.txt' is missing from the OMEX file. Its contents have been left empty."
    EXPECTED_ISSUES = [
        [loc.Issue.Type.Warning, MISSING_WARNING],
        [loc.Issue.Type.Warning, REMOTE_WARNING],
        [loc.Issue.Type.Warning, OUTSIDE_WARNING],
    ]
    EXPECTED_ISSUES_WITH_NO_MISSING_FILE = [
        [loc.Issue.Type.Warning, REMOTE_WARNING],
        [loc.Issue.Type.Warning, OUTSIDE_WARNING],
    ]

    file = loc.File(utils.resource_path("api/file/missing_files.omex"))

    utils.assert_issues(file, EXPECTED_ISSUES)
    assert file.child_file_names == [
        "cellml_2.cellml",
        "empty.txt",
        "./missing%20file.txt",
        "https://example.com/file.txt",
    ]

    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    omex_file.contents = file.omex_contents()

    utils.assert_issues(omex_file, EXPECTED_ISSUES)
    assert omex_file.child_file_names == file.child_file_names
    assert (
        omex_file.child_file("cellml_2.cellml").contents
        == file.child_file("cellml_2.cellml").contents
    )

    for contents in [utils.text_to_list("Some contents."), []]:
        file.set_child_file_contents("missing file.txt", contents)

        omex_file.contents = file.omex_contents()

        utils.assert_issues(omex_file, EXPECTED_ISSUES_WITH_NO_MISSING_FILE)
        assert omex_file.child_file_names == file.child_file_names
        assert omex_file.child_file("missing file.txt").contents == contents


def test_omex_file_with_unreadable_manifest_file():
    # An OMEX file with a manifest that cannot be read is similar to one with no manifest, except that we get told about
    # it.

    file = loc.File(utils.resource_path("api/file/unreadable_manifest_file.omex"))
    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)
    some_contents = utils.text_to_list("Some contents.")

    assert file.type == loc.File.Type.OmexFile
    assert file.issue_count == 1
    assert (
        file.issue(0).description
        == "OMEX file: the manifest of the OMEX file cannot be extracted. The files in the OMEX file have been ignored."
    )
    assert not file.has_child_files
    assert file.omex_contents() == file.contents

    file.set_child_file_contents("file.txt", some_contents)

    omex_file.contents = file.omex_contents()

    assert not omex_file.has_issues
    assert omex_file.child_file_names == ["file.txt"]
    assert omex_file.child_file("file.txt").contents == some_contents


def test_omex_contents_with_no_manifest_file():
    # An OMEX file with no manifest has no child files, so its contents are returned as is, unless some child files are
    # added to it, in which case a manifest is created for them and the original files are kept, but are not listed in
    # that manifest. It also has no master file, so a simulation experiment description that is created from it cannot
    # be written to it, unless a CellML file is added to it beforehand.

    file = loc.File(utils.resource_path("api/sed/no_manifest_file.omex"))

    assert file.child_file_count == 0
    assert file.omex_contents() == file.contents
    assert file.omex_contents(loc.SedDocument(file)) == []

    file.set_child_file_contents(
        "cellml_2.cellml",
        utils.text_to_list(
            utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
        ),
    )

    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    omex_file.contents = file.omex_contents()

    assert omex_file.child_file_names == ["cellml_2.cellml"]

    omex_file.contents = file.omex_contents(loc.SedDocument(file))

    assert omex_file.child_file_names == ["cellml_2.cellml", "cellml_2_1.sedml"]


def test_omex_contents_with_invalid_zip_file():
    # A file that starts like a ZIP file is considered to be an OMEX file, even if it is not actually a ZIP file. It
    # has no child files, so its contents are returned as is, unless some child files are added to it, in which case an
    # actual OMEX file is created for them. It also has no master file, so a simulation experiment description that is
    # created from it cannot be written to it, unless a CellML file is added to it beforehand.

    file = loc.File(utils.resource_path("api/file/invalid.omex"), False)

    file.contents = utils.text_to_list("PK\x03\x04Some contents.")

    assert file.type == loc.File.Type.OmexFile
    assert file.child_file_count == 0
    assert file.omex_contents() == file.contents
    assert file.omex_contents(loc.SedDocument(file)) == []

    file.set_child_file_contents(
        "cellml_2.cellml",
        utils.text_to_list(
            utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
        ),
    )

    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    omex_file.contents = file.omex_contents()

    assert omex_file.child_file_names == ["cellml_2.cellml"]

    omex_file.contents = file.omex_contents(loc.SedDocument(file))

    assert omex_file.child_file_names == ["cellml_2.cellml", "cellml_2.sedml"]


def test_omex_contents_with_nested_omex_files():
    # The changes made to the child files of a nested OMEX file, whatever its level, are part of the rebuilt OMEX file,
    # while a nested OMEX file that has not changed is kept as is.

    file = loc.File(utils.resource_path("cellml_2.omex"))

    file.set_child_file_contents("nested.omex", file.contents)
    file.set_child_file_contents("nested.omex", file.omex_contents())

    nested_file = file.child_file("nested.omex")
    inner_nested_file = nested_file.child_file("nested.omex")
    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    omex_file.contents = file.omex_contents()

    assert omex_file.child_file("nested.omex").contents == nested_file.contents

    # Directly set the contents of an existing child file.

    some_contents = utils.text_to_list("Some contents.")

    inner_nested_file.child_file("cellml_2.cellml").contents = some_contents

    omex_file.contents = file.omex_contents()

    rebuilt_nested_file = omex_file.child_file("nested.omex")
    rebuilt_inner_nested_file = rebuilt_nested_file.child_file("nested.omex")

    assert (
        rebuilt_nested_file.child_file("cellml_2.cellml").contents
        == nested_file.child_file("cellml_2.cellml").contents
    )
    assert (
        rebuilt_inner_nested_file.child_file("cellml_2.cellml").contents
        == some_contents
    )
    assert rebuilt_inner_nested_file.child_file("file.txt") is None

    # Add a new child file.

    inner_nested_file.set_child_file_contents("file.txt", some_contents)

    omex_file.contents = file.omex_contents()

    rebuilt_inner_nested_file = omex_file.child_file("nested.omex").child_file(
        "nested.omex"
    )

    assert (
        rebuilt_inner_nested_file.child_file("cellml_2.cellml").contents
        == some_contents
    )
    assert rebuilt_inner_nested_file.child_file("file.txt").contents == some_contents


def test_omex_contents_with_nested_omex_file_with_missing_import():
    # A nested OMEX file that has not changed is kept as is, even if it has a SED-ML file which model, listed before it
    # in the manifest, has a missing import, i.e. even if loading the nested OMEX file results in that model trying to
    # resolve its imports again.

    file = loc.File(utils.resource_path("cellml_2.omex"))
    omex_contents = loc.File(
        utils.resource_path("support/omex/model_with_missing_import.omex")
    ).contents
    nested_file = file.set_child_file_contents("nested.omex", omex_contents)

    assert nested_file.child_file_names == ["./model.cellml", "./simulation.sedml"]
    assert len(nested_file.unresolved_references) == 1

    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    omex_file.contents = file.omex_contents()

    assert omex_file.child_file("nested.omex").contents == omex_contents


def test_omex_contents_with_metadata_file():
    # An OMEX metadata file is not a child file, but its contents can be set, in which case it becomes one. Its entry in
    # the manifest is then used as is rather than a second one being added for it, even if its location is not the one
    # that was used to set its contents.

    file = loc.File(utils.resource_path("api/file/metadata_file.omex"))

    assert file.child_file_names == ["cellml_2.cellml"]

    some_contents = utils.text_to_list("Some contents.")

    file.set_child_file_contents("metadata.rdf", some_contents)
    file.set_child_file_contents("file.txt", some_contents)

    assert file.child_file_names == ["cellml_2.cellml", "metadata.rdf", "file.txt"]

    # Note: the new contents are not some valid OMEX metadata, so the file is a child file of the rebuilt OMEX file.

    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    omex_file.contents = file.omex_contents()

    assert not omex_file.has_issues
    assert omex_file.child_file_names == [
        "cellml_2.cellml",
        "./metadata.rdf",
        "file.txt",
    ]
    assert omex_file.child_file("metadata.rdf").contents == some_contents
    assert omex_file.child_file("file.txt").contents == some_contents


def test_omex_contents_with_new_cellml_and_sedml_files():
    # CellML and SED-ML files that are added to an OMEX file are taken into account when creating a simulation
    # experiment description from it, and they are part of the rebuilt OMEX file.

    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "A simulation experiment description cannot be created using an OMEX file with no master file and several SED-ML files.",
        ],
    ]

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_several_cellml_files.omex")
    )
    cellml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )
    sedml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.sedml"))
    )

    file.set_child_file_contents("cellml_2_c.cellml", cellml_contents)
    file.set_child_file_contents("cellml_2_a.sedml", sedml_contents)
    file.set_child_file_contents("cellml_2_b.sedml", sedml_contents)

    document = loc.SedDocument(file)

    utils.assert_issues(document, EXPECTED_ISSUES)

    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    omex_file.contents = file.omex_contents()

    assert omex_file.child_file_names == [
        "cellml_2_a.cellml",
        "cellml_2_b.cellml",
        "cellml_2_c.cellml",
        "cellml_2_a.sedml",
        "cellml_2_b.sedml",
    ]
    assert omex_file.child_file("cellml_2_c.cellml").type == loc.File.Type.CellmlFile
    assert omex_file.child_file("cellml_2_a.sedml").type == loc.File.Type.SedmlFile
    assert omex_file.child_file("cellml_2_b.sedml").type == loc.File.Type.SedmlFile
    assert omex_file.master_file is None


def utf8_zip_entry_names(contents):
    # Return the names, in the local file headers and then in the central directory, of the entries of the given ZIP
    # file that are flagged as being encoded in UTF-8.

    LOCAL_FILE_HEADER_SIGNATURE = b"PK\x03\x04"
    CENTRAL_DIRECTORY_HEADER_SIGNATURE = b"PK\x01\x02"
    LOCAL_FILE_HEADER_FLAGS_OFFSET = 6
    LOCAL_FILE_HEADER_NAME_SIZE_OFFSET = 26
    LOCAL_FILE_HEADER_NAME_OFFSET = 30
    CENTRAL_DIRECTORY_HEADER_FLAGS_OFFSET = 8
    CENTRAL_DIRECTORY_HEADER_NAME_SIZE_OFFSET = 28
    CENTRAL_DIRECTORY_HEADER_NAME_OFFSET = 46
    UTF8_FLAG = 0x08

    contents = bytes(contents)
    res = []

    for signature, flags_offset, name_size_offset, name_offset in [
        (
            LOCAL_FILE_HEADER_SIGNATURE,
            LOCAL_FILE_HEADER_FLAGS_OFFSET,
            LOCAL_FILE_HEADER_NAME_SIZE_OFFSET,
            LOCAL_FILE_HEADER_NAME_OFFSET,
        ),
        (
            CENTRAL_DIRECTORY_HEADER_SIGNATURE,
            CENTRAL_DIRECTORY_HEADER_FLAGS_OFFSET,
            CENTRAL_DIRECTORY_HEADER_NAME_SIZE_OFFSET,
            CENTRAL_DIRECTORY_HEADER_NAME_OFFSET,
        ),
    ]:
        i = contents.find(signature)

        while i != -1:
            if (contents[i + flags_offset + 1] & UTF8_FLAG) != 0:
                name_start = i + name_offset

                res.append(
                    contents[name_start : name_start + contents[i + name_size_offset]]
                )

            i = contents.find(signature, i + 1)

    return res


def test_omex_contents_with_non_ascii_file_names():
    # The non-ASCII file names of a rebuilt OMEX file are flagged as being encoded in UTF-8, so that other tools don't
    # garble them, unless they are not valid UTF-8.

    EXPECTED_NAMES = [b"mod\xc3\xa8le.txt", b"mod\xc3\xa8le.txt"]

    file = loc.File(utils.resource_path("cellml_2.omex"))
    some_contents = utils.text_to_list("Some contents.")

    assert utf8_zip_entry_names(file.omex_contents()) == []

    file.set_child_file_contents("mod%C3%A8le.txt", some_contents)
    file.set_child_file_contents("mod%E8le.txt", some_contents)

    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    omex_file.contents = file.omex_contents()

    assert not omex_file.has_issues
    assert utf8_zip_entry_names(omex_file.contents) == EXPECTED_NAMES
    assert omex_file.child_file("mod%C3%A8le.txt").contents == some_contents
    assert omex_file.child_file("mod%E8le.txt").contents == some_contents


def test_master_file_after_setting_child_file_contents():
    # Setting the contents of a child file, be it an existing one or a new one, may change the master file, unless it is
    # flagged as such in the manifest. If there are then several candidates, the master file is the one that the OMEX
    # file had when it was loaded, if it is one of them.

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_one_cellml_file.omex")
    )
    cellml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )
    sedml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.sedml"))
    )
    some_contents = utils.text_to_list("Some contents.")

    file.set_child_file_contents("other.cellml", cellml_contents)

    assert file.master_file == file.child_file("cellml_2.cellml")

    file.set_child_file_contents("simulation.sedml", sedml_contents)

    assert file.master_file == file.child_file("simulation.sedml")

    file.set_child_file_contents("other.sedml", some_contents)

    assert file.master_file is None

    file.set_child_file_contents("other.sedml", cellml_contents)

    assert file.master_file == file.child_file("simulation.sedml")

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_one_sedml_file.omex")
    )

    file.set_child_file_contents("other.sedml", sedml_contents)

    assert file.master_file == file.child_file("cellml_2.sedml")

    file.set_child_file_contents("cellml_2.sedml", cellml_contents)

    assert file.master_file == file.child_file("other.sedml")

    file = loc.File(utils.resource_path("api/sed/cellml_file_as_master_file.omex"))

    file.set_child_file_contents("simulation.sedml", sedml_contents)

    assert file.master_file == file.child_file("cellml_2.cellml")

    # Check that the master file that an OMEX file had when it was loaded is kept even if it comes after another
    # candidate.

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_one_cellml_file.omex")
    )
    omex_contents = loc.File(utils.resource_path("cellml_2.omex")).contents
    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    file.set_child_file_contents("cellml_2.cellml", omex_contents)
    file.set_child_file_contents("other.cellml", cellml_contents)

    omex_file.contents = file.omex_contents()

    assert omex_file.master_file == omex_file.child_file("other.cellml")

    omex_file.set_child_file_contents("cellml_2.cellml", cellml_contents)

    assert omex_file.master_file == omex_file.child_file("other.cellml")

    file.set_child_file_contents("simulation.sedml", sedml_contents)

    omex_file.contents = file.omex_contents()

    assert omex_file.master_file == omex_file.child_file("simulation.sedml")

    omex_file.set_child_file_contents("cellml_2.cellml", sedml_contents)

    assert omex_file.master_file == omex_file.child_file("simulation.sedml")


def test_master_file_after_directly_setting_child_file_contents():
    # Setting the contents of a child file directly, rather than through its OMEX file, may also change the master file
    # or result in several candidates, in which case the master file is flagged as such in the rebuilt OMEX file.

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_one_sedml_file.omex")
    )
    cellml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )
    sedml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.sedml"))
    )
    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    file.child_file("cellml_2.cellml").contents = sedml_contents

    omex_file.contents = file.omex_contents()

    assert file.master_file == file.child_file("cellml_2.sedml")
    assert omex_file.master_file == omex_file.child_file("cellml_2.sedml")

    file.child_file("cellml_2.sedml").contents = cellml_contents

    omex_file.contents = file.omex_contents()

    assert file.master_file == file.child_file("cellml_2.cellml")
    assert omex_file.master_file == omex_file.child_file("cellml_2.cellml")


def test_concurrent_master_file_retrievals():
    # The master file of an OMEX file is determined every time it is needed, which must be possible from several threads
    # at the same time.
    # Note: this has no JavaScript equivalent since JavaScript code cannot share a file between threads.

    THREAD_COUNT = 8
    RETRIEVAL_COUNT = 100

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_one_sedml_file.omex")
    )
    master_file = file.child_file("cellml_2.sedml")
    omex_contents = file.omex_contents()
    valid_retrieval_counts = [0] * THREAD_COUNT

    def retrieve_master_file(index):
        for _ in range(RETRIEVAL_COUNT):
            if file.master_file == master_file:
                valid_retrieval_counts[index] += 1

        if len(file.omex_contents()) != len(omex_contents):
            valid_retrieval_counts[index] = 0

    threads = [
        threading.Thread(target=retrieve_master_file, args=(i,))
        for i in range(THREAD_COUNT)
    ]

    for thread in threads:
        thread.start()

    for thread in threads:
        thread.join()

    assert valid_retrieval_counts == [RETRIEVAL_COUNT] * THREAD_COUNT


def test_omex_contents_with_several_master_file_candidates():
    # If several child files could be the master file, then the master file is flagged as such in the rebuilt OMEX file,
    # so that it remains the master file when the rebuilt OMEX file is loaded.

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_one_sedml_file.omex")
    )
    cellml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )
    sedml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.sedml"))
    )
    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    file.set_child_file_contents("other.sedml", sedml_contents)

    omex_file.contents = file.omex_contents()

    assert omex_file.child_file_names == [
        "cellml_2.sedml",
        "cellml_2.cellml",
        "other.sedml",
    ]
    assert omex_file.master_file == omex_file.child_file("cellml_2.sedml")

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_one_cellml_file.omex")
    )

    file.set_child_file_contents("other.cellml", cellml_contents)

    omex_file.contents = file.omex_contents()

    assert omex_file.child_file_names == ["cellml_2.cellml", "other.cellml"]
    assert omex_file.master_file == omex_file.child_file("cellml_2.cellml")


def test_omex_contents_with_former_master_file():
    # A simulation experiment description is written to the file from which it was created or, if that file is a CellML
    # file, to a new SED-ML file, even if that file is not the master file anymore. The file to which the simulation
    # experiment description is written then becomes the master file.

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_one_cellml_file.omex")
    )
    sedml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.sedml"))
    )
    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)
    document = loc.SedDocument(file)

    file.set_child_file_contents("simulation.sedml", sedml_contents)

    omex_file.contents = file.omex_contents(document)

    assert omex_file.child_file_names == [
        "cellml_2.cellml",
        "simulation.sedml",
        "cellml_2.sedml",
    ]
    assert omex_file.master_file == omex_file.child_file("cellml_2.sedml")
    assert omex_file.child_file("simulation.sedml").contents == sedml_contents
    assert utils.to_string(omex_file.master_file.contents) == document.serialise()

    document = loc.SedDocument(file)

    file.set_child_file_contents("other.sedml", sedml_contents)

    assert file.master_file is None

    omex_file.contents = file.omex_contents(document)

    assert omex_file.child_file_names == [
        "cellml_2.cellml",
        "simulation.sedml",
        "other.sedml",
    ]
    assert omex_file.master_file == omex_file.child_file("simulation.sedml")
    assert omex_file.child_file("other.sedml").contents == sedml_contents
    assert utils.to_string(omex_file.master_file.contents) == document.serialise()


def test_omex_contents_after_setting_contents():
    # A simulation experiment description can still be written to the OMEX file from which it was created after the
    # contents of that OMEX file have been set (e.g. after having been saved), in which case it is always written to the
    # same file, which becomes the master file (again).

    OUTPUT_END_TIME = 5.0
    OTHER_OUTPUT_END_TIME = 7.0

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_one_sedml_file.omex")
    )
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    for output_end_time in [OUTPUT_END_TIME, OTHER_OUTPUT_END_TIME]:
        simulation.output_end_time = output_end_time
        file.contents = file.omex_contents(document)

        assert file.child_file_names == ["cellml_2.sedml", "cellml_2.cellml"]
        assert file.master_file == file.child_file("cellml_2.sedml")
        assert utils.to_string(file.master_file.contents) == document.serialise()

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_one_cellml_file.omex")
    )
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    other_document = loc.SedDocument(file)

    for output_end_time in [OUTPUT_END_TIME, OTHER_OUTPUT_END_TIME]:
        simulation.output_end_time = output_end_time
        file.contents = file.omex_contents(document)

        assert file.child_file_names == ["cellml_2.cellml", "cellml_2.sedml"]
        assert file.master_file == file.child_file("cellml_2.sedml")
        assert utils.to_string(file.master_file.contents) == document.serialise()

    # Another simulation experiment description that was created from the same CellML file is written to its own SED-ML
    # file.

    file.contents = file.omex_contents(other_document)

    assert file.child_file_names == [
        "cellml_2.cellml",
        "cellml_2.sedml",
        "cellml_2_1.sedml",
    ]
    assert file.master_file == file.child_file("cellml_2_1.sedml")
    assert utils.to_string(file.master_file.contents) == other_document.serialise()

    file.contents = file.omex_contents(document)

    assert file.child_file_names == [
        "cellml_2.cellml",
        "cellml_2.sedml",
        "cellml_2_1.sedml",
    ]
    assert file.master_file == file.child_file("cellml_2.sedml")
    assert utils.to_string(file.master_file.contents) == document.serialise()
    assert (
        utils.to_string(file.child_file("cellml_2_1.sedml").contents)
        == other_document.serialise()
    )

    # A simulation experiment description cannot be written to an OMEX file that doesn't have its original master file
    # anymore.

    file.contents = loc.File(
        utils.resource_path("api/sed/unknown_direct_cellml_file.omex")
    ).contents

    assert file.omex_contents(document) == []


def test_omex_contents_after_releasing_file():
    # A simulation experiment description can still be written to the OMEX file from which it was created after that OMEX
    # file has been released and then retrieved again.

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_one_cellml_file.omex")
    )
    document = loc.SedDocument(file)

    file = None
    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_one_cellml_file.omex")
    )

    file.contents = file.omex_contents(document)

    assert file.child_file_names == ["cellml_2.cellml", "cellml_2.sedml"]
    assert file.master_file == file.child_file("cellml_2.sedml")
    assert utils.to_string(file.master_file.contents) == document.serialise()


def test_omex_contents_with_added_sedml_file():
    # A simulation experiment description that was created from a CellML file must not replace a SED-ML file that was
    # added since then, even if it has the name of the SED-ML file to which that description would have been written.

    file = loc.File(
        utils.resource_path("api/sed/no_master_file_with_one_cellml_file.omex")
    )
    sedml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.sedml"))
    )
    document = loc.SedDocument(file)

    assert file.omex_contents(document) != []

    file.set_child_file_contents("cellml_2.sedml", sedml_contents)
    file.contents = file.omex_contents(document)

    assert file.child_file_names == [
        "cellml_2.cellml",
        "cellml_2.sedml",
        "cellml_2_1.sedml",
    ]
    assert file.master_file == file.child_file("cellml_2_1.sedml")
    assert file.child_file("cellml_2.sedml").contents == sedml_contents
    assert utils.to_string(file.master_file.contents) == document.serialise()


def test_updated_omex_file():
    # Saving an OMEX file (e.g. after some of its simulation settings and the contents of its simulation.json file have
    # been changed in OpenCOR's Interactive view) must only change those simulation settings and child files, i.e.
    # everything else (e.g. data generators, outputs, and annotations) must be kept as is.

    OUTPUT_END_TIME = 5.0
    MAXIMUM_STEP = 0.01
    ORIGINAL_OUTPUT_END_TIME = 3.0
    ORIGINAL_MAXIMUM_STEP = 0.0

    file = loc.File(utils.resource_path("api/file/dataset_157.omex"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    cvode = simulation.ode_solver
    some_contents = utils.text_to_list("Some contents.")

    simulation.output_end_time = OUTPUT_END_TIME
    cvode.maximum_step = MAXIMUM_STEP
    file.set_child_file_contents("simulation.json", some_contents)

    omex_file = loc.File(utils.resource_path("api/file/rebuilt.omex"), False)

    omex_file.contents = file.omex_contents(document)

    assert omex_file.child_file_names == [
        "fabbri_et_al_based_composite_SAN_model.sedml",
        "fabbri_et_al_based_composite_SAN_model.cellml",
        "simulation.json",
    ]
    assert omex_file.master_file == omex_file.child_file(
        "fabbri_et_al_based_composite_SAN_model.sedml"
    )
    assert (
        omex_file.child_file("fabbri_et_al_based_composite_SAN_model.cellml").contents
        == file.child_file("fabbri_et_al_based_composite_SAN_model.cellml").contents
    )
    assert omex_file.child_file("simulation.json").contents == some_contents
    assert utils.to_string(omex_file.master_file.contents) == document.serialise()

    rebuilt_document = loc.SedDocument(omex_file)
    rebuilt_simulation = rebuilt_document.simulations[0]
    rebuilt_cvode = rebuilt_simulation.ode_solver

    assert rebuilt_simulation.output_end_time == OUTPUT_END_TIME
    assert rebuilt_cvode.maximum_step == MAXIMUM_STEP

    rebuilt_simulation.output_end_time = ORIGINAL_OUTPUT_END_TIME
    rebuilt_cvode.maximum_step = ORIGINAL_MAXIMUM_STEP

    assert rebuilt_document.serialise() == loc.SedDocument(file).serialise()


def test_dataset_135():
    do_test_dataset(135, ["HumanSAN_Fabbri_Fantini_Wilders_Severi_2017.cellml"])


def test_dataset_157():
    do_test_dataset(
        157,
        [
            "fabbri_et_al_based_composite_SAN_model.cellml",
            "fabbri_et_al_based_composite_SAN_model.sedml",
        ],
    )


def test_remote_virtual_omex_files():
    # Two remote OMEX files that are not downloaded must not share their child files.

    file_135 = loc.File(utils.REMOTE_BASE_PATH + "/api/file/dataset_135.omex", False)
    file_157 = loc.File(utils.REMOTE_BASE_PATH + "/api/file/dataset_157.omex", False)

    file_135.contents = utils.binary_to_list(
        utils.binary_file_contents(utils.resource_path("api/file/dataset_135.omex"))
    )
    file_157.contents = utils.binary_to_list(
        utils.binary_file_contents(utils.resource_path("api/file/dataset_157.omex"))
    )

    assert file_135.type == loc.File.Type.OmexFile
    assert file_157.type == loc.File.Type.OmexFile

    simulation_file_135 = file_135.child_file("simulation.json")
    simulation_file_157 = file_157.child_file("simulation.json")

    assert simulation_file_135 is not None
    assert simulation_file_157 is not None
    assert simulation_file_135 != simulation_file_157
    assert utils.to_string(simulation_file_135.contents) == utils.text_file_contents(
        utils.resource_path("api/file/dataset_135.json")
    )
    assert utils.to_string(simulation_file_157.contents) == utils.text_file_contents(
        utils.resource_path("api/file/dataset_157.json")
    )


def test_remote_omex_file():
    # The child files of a remote OMEX file must be retrievable using their file name, even if the local copy of the
    # OMEX file is in a directory that is accessed through a symbolic link (e.g. on macOS, the temporary directory is
    # "/var/...", which is a symbolic link to "/private/var/...").
    # Note: this has no JavaScript equivalent since our JavaScript bindings never retrieve the contents of a file, so a
    #       remote file is never downloaded.

    file = loc.File(utils.REMOTE_BASE_PATH + "/api/file/dataset_135.omex")
    simulation_file = file.child_file("simulation.json")

    assert file.type == loc.File.Type.OmexFile
    assert simulation_file is not None
    assert utils.to_string(simulation_file.contents) == utils.text_file_contents(
        utils.resource_path("api/file/dataset_135.json")
    )


def test_omex_file_replaced_with_other_contents():
    # Replacing the contents of an OMEX file with some other contents must release its child files.

    file = loc.File(utils.resource_path("cellml_2.omex"))
    file_manager = loc.FileManager.instance()

    assert file_manager.file_count == 3

    file.contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )

    assert file.type == loc.File.Type.CellmlFile
    assert not file.has_child_files
    assert file_manager.file_count == 1


def test_omex_file_with_files_outside_of_it():
    # An OMEX file may reference files that are located outside of it (e.g. "../sibling.cellml" or even the OMEX file
    # itself), in which case they must be ignored rather than replace the contents of another managed file (or result in
    # an infinite recursion).

    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Warning,
            "OMEX file: the file '../sibling.cellml' is not located within the OMEX file. It has been ignored.",
        ],
        [
            loc.Issue.Type.Warning,
            "OMEX file: the file '%2E%2E/encoded_sibling.cellml' is not located within the OMEX file. It has been ignored.",
        ],
        [
            loc.Issue.Type.Warning,
            "OMEX file: the file '../entries_outside_of_archive.omex' is not located within the OMEX file. It has been ignored.",
        ],
    ]

    sibling = loc.File(utils.resource_path("api/file/sibling.cellml"), False)
    some_contents = utils.text_to_list("Some contents.")

    sibling.contents = some_contents

    file = loc.File(utils.resource_path("api/file/entries_outside_of_archive.omex"))

    assert file.type == loc.File.Type.OmexFile
    assert file.child_file_count == 1
    assert file.child_file("model.cellml") is not None
    utils.assert_issues(file, EXPECTED_ISSUES)
    assert sibling.contents == some_contents
    assert loc.FileManager.instance().file_count == 3


@pytest.mark.skipif(
    platform.system() == "Windows",
    reason="A symbolic link usually requires some special privileges on Windows.",
)
def test_omex_file_with_files_outside_of_it_through_symbolic_link():
    # The files of an OMEX file are located in a directory which name is that of the OMEX file followed by ".contents".
    # If such a directory happens to exist and to be a symbolic link then the ".." components that follow it are kept
    # (see canonicalFileName()), but the files they refer to are still located outside of the OMEX file, so they must
    # still be ignored.
    # Note: a symbolic link usually requires some special privileges on Windows.

    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Warning,
            "OMEX file: the file '../sibling.cellml' is not located within the OMEX file. It has been ignored.",
        ],
        [
            loc.Issue.Type.Warning,
            "OMEX file: the file '%2E%2E/encoded_sibling.cellml' is not located within the OMEX file. It has been ignored.",
        ],
        [
            loc.Issue.Type.Warning,
            "OMEX file: the file '../entries_outside_of_archive.omex' is not located within the OMEX file. It has been ignored.",
        ],
    ]

    dir_path = os.path.join(
        tempfile.gettempdir(),
        "libopencor_omex_file_with_files_outside_of_it_through_symbolic_link",
    )

    shutil.rmtree(dir_path, ignore_errors=True)
    os.makedirs(os.path.join(dir_path, "real"))
    os.makedirs(os.path.join(dir_path, "cwd"))
    shutil.copyfile(
        utils.resource_path("api/file/entries_outside_of_archive.omex"),
        os.path.join(dir_path, "cwd", "entries_outside_of_archive.omex"),
    )
    os.symlink(
        "../real",
        os.path.join(dir_path, "cwd", "entries_outside_of_archive.omex.contents"),
    )

    orig_dir = os.getcwd()

    os.chdir(os.path.join(dir_path, "cwd"))

    file = loc.File("entries_outside_of_archive.omex")

    os.chdir(orig_dir)

    assert file.type == loc.File.Type.OmexFile
    assert file.child_file_count == 1
    assert file.child_file("model.cellml") is not None
    utils.assert_issues(file, EXPECTED_ISSUES)
    assert loc.FileManager.instance().file_count == 2

    shutil.rmtree(dir_path)


def test_omex_file_with_percent_encoded_locations():
    # A location is a URI reference, so it may be percent-encoded (e.g. "./my%20file.txt"), in which case the name of
    # its ZIP entry should be its decoded location (e.g. "my file.txt"), although some tools use the location itself
    # (e.g. "other%20file.txt"). Either way, a child file must have the contents of its ZIP entry and be retrievable
    # using either its location or its file name.
    # Note: the ZIP entry for "./my%2520file.txt" is "my%20file.txt", so it must not be used for "./my%20file.txt".

    LOCATIONS_AND_FILE_NAMES = [
        ("./file.txt", "file.txt"),
        ("./my%20file.txt", "my file.txt"),
        ("./my%2520file.txt", "my%20file.txt"),
        ("./other%20file.txt", "other file.txt"),
    ]

    file = loc.File(utils.resource_path("api/file/percent_encoded_locations.omex"))

    assert file.type == loc.File.Type.OmexFile
    assert not file.has_issues
    assert file.child_file_count == len(LOCATIONS_AND_FILE_NAMES)

    for i, (location, file_name) in enumerate(LOCATIONS_AND_FILE_NAMES):
        child_file = file.child_file(location)

        assert child_file is not None
        assert file.child_file_names[i] == location
        assert file.child_file(i) == child_file
        assert file.child_file(file_name) == child_file
        assert utils.to_string(child_file.contents) == file_name


def test_omex_file_with_non_utf8_locations():
    # A location may get percent-decoded to a file name that is not valid UTF-8 (e.g. "./%FF.txt" gets decoded to
    # "\xFF.txt") or that has a character outside of the Basic Multilingual Plane (e.g. "./%F0%9F%98%80.txt" gets
    # decoded to an emoji), which must not result in an exception being thrown. Either way, a child file must have the
    # contents of its ZIP entry and be retrievable using either its location or its file name.
    # Note: the contents of a ZIP entry is the location of its child file.

    LOCATIONS_AND_FILE_NAMES = [
        ("./%FF.txt", "\udcff.txt"),
        ("./%F0%9F%98%80.txt", "\U0001f600.txt"),
    ]

    file = loc.File(utils.resource_path("api/file/non_utf8_locations.omex"))

    assert file.type == loc.File.Type.OmexFile
    assert not file.has_issues
    assert file.child_file_count == len(LOCATIONS_AND_FILE_NAMES)

    for i, (location, file_name) in enumerate(LOCATIONS_AND_FILE_NAMES):
        child_file = file.child_file(location)

        assert child_file is not None
        assert file.child_file_names[i] == location
        assert file.child_file(i) == child_file
        assert file.child_file(file_name) == child_file
        assert child_file.file_name.endswith(file_name)
        assert utils.to_string(child_file.contents) == location


def test_omex_file_with_duplicate_locations():
    # Different locations may refer to the same file (e.g. "./my%20file.txt" and "./my file.txt", or "./file.txt" and
    # "file.txt"), in which case only the first one is kept and the other ones are ignored. The ignored locations can,
    # however, still be used to retrieve the child file since they refer to the same file.

    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Warning,
            "OMEX file: the file 'file.txt' is the same as the file './file.txt'. It has been ignored.",
        ],
        [
            loc.Issue.Type.Warning,
            "OMEX file: the file './my file.txt' is the same as the file './my%20file.txt'. It has been ignored.",
        ],
        [
            loc.Issue.Type.Warning,
            "OMEX file: the file './other%20file.txt' is the same as the file './other file.txt'. It has been ignored.",
        ],
    ]
    LOCATIONS_FILE_NAMES_AND_DUPLICATE_LOCATIONS = [
        ("./file.txt", "file.txt", "file.txt"),
        ("./my%20file.txt", "my file.txt", "./my file.txt"),
        ("./other file.txt", "other file.txt", "./other%20file.txt"),
    ]

    file = loc.File(utils.resource_path("api/file/duplicate_locations.omex"))

    assert file.type == loc.File.Type.OmexFile
    utils.assert_issues(file, EXPECTED_ISSUES)
    assert file.child_file_count == len(LOCATIONS_FILE_NAMES_AND_DUPLICATE_LOCATIONS)

    for i, (location, file_name, duplicate_location) in enumerate(
        LOCATIONS_FILE_NAMES_AND_DUPLICATE_LOCATIONS
    ):
        child_file = file.child_file(location)

        assert child_file is not None
        assert file.child_file_names[i] == location
        assert file.child_file(i) == child_file
        assert file.child_file(file_name) == child_file
        assert file.child_file(duplicate_location) == child_file
        assert utils.to_string(child_file.contents) == file_name

    assert loc.FileManager.instance().file_count == 4


def test_omex_file_with_self_referencing_locations():
    # Locations that refer to the OMEX file itself (e.g. ".", "./", or "/") are not child files of the OMEX file.

    file = loc.File(utils.resource_path("api/file/self_referencing_locations.omex"))

    assert file.type == loc.File.Type.OmexFile
    assert not file.has_issues
    assert file.child_file_count == 1
    assert file.child_file_names[0] == "./file.txt"
    assert utils.to_string(file.child_file(0).contents) == "file.txt"
    assert file.child_file("./") is None
    assert file.child_file("/") is None
    assert loc.FileManager.instance().file_count == 2
