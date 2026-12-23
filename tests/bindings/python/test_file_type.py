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
import utils
from utils import assert_issues

EXPECTED_UNKNOWN_FILE_ISSUES = [
    [
        loc.Issue.Type.Error,
        "The file is not a CellML file, a SED-ML file, or an OMEX file.",
    ],
]
EXPECTED_IRRETRIEVABLE_FILE_ISSUES = [
    [loc.Issue.Type.Error, "The file does not exist."],
]


def test_irretrievable_file():
    file = loc.File(utils.resource_path("irretrievable_file.txt"))

    assert file.type == loc.File.Type.IrretrievableFile
    assert_issues(file, EXPECTED_IRRETRIEVABLE_FILE_ISSUES)


def test_unknown_file():
    file = loc.File(utils.resource_path("unknown_file.txt"))

    assert file.type == loc.File.Type.UnknownFile
    assert_issues(file, EXPECTED_UNKNOWN_FILE_ISSUES)


def test_sbml_file():
    file = loc.File(utils.resource_path("sbml.sbml"))

    assert file.type == loc.File.Type.UnknownFile
    assert_issues(file, EXPECTED_UNKNOWN_FILE_ISSUES)


def test_error_sedml_file():
    file = loc.File(utils.resource_path("error.sedml"))

    assert file.type == loc.File.Type.SedmlFile


def test_cellml_1_x_file():
    file = loc.File(utils.resource_path("cellml_1_x.cellml"))

    assert file.type == loc.File.Type.CellmlFile


def test_sedml_1_x_file():
    file = loc.File(utils.resource_path("cellml_1_x.sedml"))

    assert file.type == loc.File.Type.SedmlFile


def test_omex_1_x_file():
    file = loc.File(utils.resource_path("cellml_1_x.omex"))

    assert file.type == loc.File.Type.OmexFile


def test_cellml_2_file():
    file = loc.File(utils.resource_path("cellml_2.cellml"))

    assert file.type == loc.File.Type.CellmlFile


def test_sedml_2_file():
    file = loc.File(utils.resource_path("cellml_2.sedml"))

    assert file.type == loc.File.Type.SedmlFile


def test_omex_2_file():
    file = loc.File(utils.resource_path("cellml_2.omex"))

    assert file.type == loc.File.Type.OmexFile


def test_cellml_file_with_xml_entities():
    # The XML entities of a CellML file are expanded, be it a file that we open or one that is imported.

    file = loc.File(utils.resource_path("api/file/xml_entities.cellml"))
    import_file = loc.File(utils.resource_path("api/file/xml_entities_import.cellml"))

    assert file.type == loc.File.Type.CellmlFile
    assert not file.has_issues
    assert import_file.type == loc.File.Type.CellmlFile
    assert not import_file.has_issues


def test_sedml_file_with_xml_entities():
    # The XML entities of a SED-ML file are expanded, including when looking for the NLA solver of a simulation.

    cellml_file = loc.File(utils.resource_path("api/file/xml_entities.cellml"))
    file = loc.File(utils.resource_path("api/file/xml_entities.sedml"))

    assert file.type == loc.File.Type.SedmlFile
    assert not file.has_issues

    document = loc.SedDocument(file)

    assert not document.has_issues
    assert document.simulation_count == 2
    assert document.simulations[0].nla_solver.maximum_number_of_iterations == 123
    assert document.simulations[1].nla_solver.maximum_number_of_iterations == 456


def test_unknown_file_with_xml_entities():
    # A file with XML entities that is neither a CellML file nor a SED-ML file is an unknown file, as is a CellML file
    # which XML entities cannot be expanded because one of them references itself or because they would require too
    # much memory.

    ENTITY_COUNT = 10

    file = loc.File(utils.resource_path("xml_entities.xml"), False)

    file.contents = utils.text_to_list(
        "<!DOCTYPE root [<!ENTITY entity '<element/>'>]><root>&entity;</root>"
    )

    assert file.type == loc.File.Type.UnknownFile
    assert_issues(file, EXPECTED_UNKNOWN_FILE_ISSUES)

    file.contents = utils.text_to_list(
        "<!DOCTYPE model [<!ENTITY a '&b;'><!ENTITY b '&a;'>]><model xmlns=\"http://www.cellml.org/cellml/2.0#\" name=\"model\">&a;</model>"
    )

    assert file.type == loc.File.Type.UnknownFile
    assert_issues(file, EXPECTED_UNKNOWN_FILE_ISSUES)

    entities = "<!ENTITY e0 'Some contents.'>"

    for i in range(1, ENTITY_COUNT):
        entity = f"&e{i - 1};"

        entities += f"<!ENTITY e{i} '"

        for _ in range(ENTITY_COUNT):
            entities += entity

        entities += "'>"

    file.contents = utils.text_to_list(
        "<!DOCTYPE model ["
        + entities
        + ']><model xmlns="http://www.cellml.org/cellml/2.0#" name="model">&e9;</model>'
    )

    assert file.type == loc.File.Type.UnknownFile
    assert_issues(file, EXPECTED_UNKNOWN_FILE_ISSUES)


def test_cellml_file_with_external_xml_entity():
    # An external XML entity is never loaded, so a reference to it is ignored.

    file = loc.File(utils.resource_path("xml_entities.xml"), False)

    file.contents = utils.text_to_list(
        '<!DOCTYPE model [<!ENTITY entity SYSTEM \'unknown_file.txt\'>]><model xmlns="http://www.cellml.org/cellml/2.0#" name="model">&entity;</model>'
    )

    assert file.type == loc.File.Type.CellmlFile


def test_unknown_virtual_file():
    file_path = utils.resource_path("unknown_file.txt")
    file = loc.File(file_path, False)

    assert file.type == loc.File.Type.UnknownFile
    assert file.contents == []

    file.contents = utils.text_to_list(utils.text_file_contents(file_path))

    assert file.type == loc.File.Type.UnknownFile
    assert_issues(file, EXPECTED_UNKNOWN_FILE_ISSUES)


def test_cellml_virtual_file():
    file_path = utils.resource_path("cellml_2.cellml")
    file = loc.File(file_path, False)

    assert file.type == loc.File.Type.UnknownFile
    assert file.contents == []

    file.contents = utils.text_to_list(utils.text_file_contents(file_path))

    assert file.type == loc.File.Type.CellmlFile


def test_sedml_virtual_file():
    file_path = utils.resource_path("cellml_2.sedml")
    file = loc.File(file_path, False)

    assert file.type == loc.File.Type.UnknownFile
    assert file.contents == []

    file.contents = utils.text_to_list(utils.text_file_contents(file_path))

    assert file.type == loc.File.Type.SedmlFile


def test_omex_virtual_file():
    file_path = utils.resource_path("cellml_2.omex")
    file = loc.File(file_path, False)

    assert file.type == loc.File.Type.UnknownFile
    assert file.contents == []

    file.contents = utils.binary_to_list(utils.binary_file_contents(file_path))

    assert file.type == loc.File.Type.OmexFile
