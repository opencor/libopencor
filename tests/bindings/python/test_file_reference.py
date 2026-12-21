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
import utils


def sedml_contents(model_sources):
    models = ""

    for i, model_source in enumerate(model_sources):
        models += (
            '        <model id="model'
            + str(i + 1)
            + '" language="urn:sedml:language:cellml" source="'
            + model_source
            + '"/>\n'
        )

    return utils.text_to_list(
        """<?xml version='1.0' encoding='UTF-8'?>
<sedML level="1" version="3" xmlns="http://sed-ml.org/sed-ml/level1/version3">
    <listOfModels>
"""
        + models
        + """    </listOfModels>
</sedML>
"""
    )


def sedml_file(model_sources):
    res = loc.File(utils.resource_path("my_file.sedml"), False)

    res.contents = sedml_contents(model_sources)

    return res


def test_non_cellml_file():
    file = loc.File(utils.resource_path("unknown_file.txt"))

    assert file.unresolved_references == []


def test_cellml_file_with_no_imports():
    file = loc.File(utils.resource_path("cellml_2.cellml"))

    assert file.unresolved_references == []


def test_cellml_file_with_resolved_imports():
    file = loc.File(
        utils.resource_path("support/cellml/model_with_nested_imports/model.cellml")
    )

    assert file.unresolved_references == []


def test_cellml_file_with_missing_local_import():
    file = loc.File(
        utils.resource_path("support/cellml/model_with_invalid_imports.cellml")
    )

    assert file.unresolved_references == [
        utils.resource_path("support/cellml/parameters.cellml")
    ]


def test_cellml_file_with_empty_local_import():
    # An empty import cannot be a model, so it is an unresolved reference, as is a managed file with no contents.
    # Note: this has no JavaScript equivalent since there is no file system in WebAssembly, so an import can only be
    #       retrieved if it is managed and has some contents.

    dir = os.path.join(
        tempfile.gettempdir(), "libopencor_cellml_file_with_empty_local_import"
    )

    shutil.rmtree(dir, ignore_errors=True)
    os.makedirs(dir)
    shutil.copyfile(
        utils.resource_path("support/cellml/model_with_invalid_imports.cellml"),
        os.path.join(dir, "model.cellml"),
    )
    open(os.path.join(dir, "parameters.cellml"), "w").close()

    file = loc.File(os.path.join(dir, "model.cellml"))

    assert file.unresolved_references == [
        os.path.realpath(os.path.join(dir, "parameters.cellml"))
    ]

    shutil.rmtree(dir)


@pytest.mark.skipif(
    platform.system() == "Windows",
    reason="permissions cannot prevent the owner of a file from reading it",
)
def test_cellml_file_with_unreadable_local_import():
    # An import that exists but that cannot be read is an unresolved reference.
    # Note #1: on Windows, permissions cannot prevent the owner of a file from reading it.
    # Note #2: a privileged user (e.g. root) can read a file whatever its permissions, in which case we skip the test.
    # Note #3: this has no JavaScript equivalent since there is no file system in WebAssembly, so an import can only be
    #          retrieved if it is managed and has some contents.

    dir = os.path.join(
        tempfile.gettempdir(), "libopencor_cellml_file_with_unreadable_local_import"
    )
    import_file_path = os.path.join(dir, "parameters.cellml")

    shutil.rmtree(dir, ignore_errors=True)
    os.makedirs(dir)
    shutil.copyfile(
        utils.resource_path("support/cellml/model_with_invalid_imports.cellml"),
        os.path.join(dir, "model.cellml"),
    )
    shutil.copyfile(utils.resource_path("cellml_2.cellml"), import_file_path)
    os.chmod(import_file_path, 0)

    if os.access(import_file_path, os.R_OK):
        shutil.rmtree(dir)

        pytest.skip("The import can be read whatever its permissions.")

    file = loc.File(os.path.join(dir, "model.cellml"))

    assert file.unresolved_references == [os.path.realpath(import_file_path)]

    os.chmod(import_file_path, 0o700)
    shutil.rmtree(dir)


def test_cellml_file_with_unsupported_scheme_import():
    # An import with an unsupported scheme cannot be retrieved, so there is no point in reporting it.

    file = loc.File(
        utils.resource_path(
            "support/cellml/model_with_unsupported_scheme_import.cellml"
        )
    )

    assert file.has_issues
    assert file.unresolved_references == []


def test_cellml_file_with_invalid_xml_import():
    # An import that is not valid XML can be retrieved, so it is not an unresolved reference.

    file = loc.File(
        utils.resource_path("support/cellml/model_with_invalid_xml_import.cellml")
    )

    assert file.has_issues
    assert file.unresolved_references == []


def test_cellml_file_with_in_memory_imports():
    # Supply the unresolved references of a CellML file with nested imports, one level at a time, as would be done from
    # JavaScript.
    # Note: the base URL doesn't exist, so the imported files can only be retrieved from memory.

    BASE_URL = utils.REMOTE_BASE_PATH + "/support/cellml/missing_imports/"

    def contents(file_name):
        return utils.text_to_list(
            utils.text_file_contents(
                utils.resource_path(
                    "support/cellml/model_with_nested_imports/" + file_name
                )
            )
        )

    file = loc.File(BASE_URL + "model.cellml", False)
    model_contents = contents("model.cellml")

    file.contents = model_contents

    assert file.has_errors
    assert file.unresolved_references == [BASE_URL + "components/component.cellml"]

    component_file = loc.File(BASE_URL + "components/component.cellml", False)

    component_file.contents = contents("components/component.cellml")
    file.contents = model_contents

    assert file.has_errors
    assert file.unresolved_references == [BASE_URL + "units.cellml"]

    units_file = loc.File(BASE_URL + "units.cellml", False)

    units_file.contents = contents("units.cellml")
    file.contents = model_contents

    assert not file.has_issues
    assert file.unresolved_references == []


def test_sedml_file_with_resolved_model():
    file = loc.File(utils.resource_path("cellml_2.sedml"))

    assert file.unresolved_references == []


def test_sedml_file_with_unsupported_scheme_model():
    # A model source with an unsupported scheme cannot be retrieved, so there is no point in reporting it.

    file = sedml_file(["urn:miriam:biomodels.db:BIOMD0000000012"])

    assert file.unresolved_references == []


def test_sedml_file_with_missing_models():
    # A model source that is used several times is only reported once.

    file = sedml_file(
        ["missing_file.cellml", "other_missing_file.cellml", "missing_file.cellml"]
    )

    assert file.unresolved_references == [
        utils.resource_path("missing_file.cellml"),
        utils.resource_path("other_missing_file.cellml"),
    ]


def test_sedml_file_with_model_with_missing_import():
    # The unresolved references of a model source that is a CellML file are reported, and this only once even if that
    # model source is used several times.

    MODEL_SOURCE = "support/cellml/model_with_invalid_imports.cellml"

    file = sedml_file([MODEL_SOURCE, MODEL_SOURCE])

    assert file.unresolved_references == [
        utils.resource_path("support/cellml/parameters.cellml")
    ]


def test_sedml_file_with_missing_model_that_is_also_a_missing_import():
    # A missing model source that is also a missing import of another model source is only reported once.

    file = sedml_file(
        [
            "support/cellml/model_with_invalid_imports.cellml",
            "support/cellml/parameters.cellml",
        ]
    )

    assert file.unresolved_references == [
        utils.resource_path("support/cellml/parameters.cellml")
    ]


def test_sedml_file_with_itself_as_model():
    # A model source that is not a CellML file (here, the SED-ML file itself) has no unresolved references of its own.

    file = sedml_file(["my_file.sedml"])

    assert file.unresolved_references == []


def test_sedml_file_with_in_memory_model():
    # Supply the unresolved references of a SED-ML file which model has nested imports, one level at a time, as would be
    # done from JavaScript.
    # Note #1: the base URL doesn't exist, so the referenced files can only be retrieved from memory.
    # Note #2: setting the contents of the SED-ML file again has its model resolve its imports again, so there is no
    #          need for us to set the contents of the model again.

    BASE_URL = utils.REMOTE_BASE_PATH + "/support/cellml/missing_imports/"

    def contents(file_name):
        return utils.text_to_list(
            utils.text_file_contents(
                utils.resource_path(
                    "support/cellml/model_with_nested_imports/" + file_name
                )
            )
        )

    file = loc.File(BASE_URL + "simulation.sedml", False)
    file_contents = sedml_contents(["model.cellml"])

    file.contents = file_contents

    assert file.unresolved_references == [BASE_URL + "model.cellml"]

    model_file = loc.File(BASE_URL + "model.cellml", False)

    model_file.contents = contents("model.cellml")
    file.contents = file_contents

    assert file.unresolved_references == [BASE_URL + "components/component.cellml"]

    component_file = loc.File(BASE_URL + "components/component.cellml", False)

    component_file.contents = contents("components/component.cellml")
    file.contents = file_contents

    assert file.unresolved_references == [BASE_URL + "units.cellml"]

    units_file = loc.File(BASE_URL + "units.cellml", False)

    units_file.contents = contents("units.cellml")
    file.contents = file_contents

    assert file.unresolved_references == []
    assert not model_file.has_issues


def test_omex_file_with_resolved_references():
    file = loc.File(utils.resource_path("support/omex/model_with_nested_imports.omex"))

    assert file.unresolved_references == []


def test_omex_file_with_missing_references():
    # An OMEX file with a SED-ML file which models are a CellML file in the OMEX file, which import is missing, and a
    # CellML file outside of the OMEX file, which is missing. The missing import is reported by both the SED-ML file and
    # the CellML file, but it is only reported once.

    file = loc.File(
        utils.resource_path("support/omex/model_with_missing_references.omex")
    )

    assert file.unresolved_references == [
        utils.resource_path(
            "support/omex/model_with_missing_references.omex.contents/components/component.cellml"
        ),
        utils.resource_path("support/omex/missing_model.cellml"),
    ]


def test_remote_omex_file_with_in_memory_references():
    # Supply the unresolved references of a remote OMEX file that is not downloaded, one level at a time, as would be
    # done from JavaScript.
    # Note: a remote OMEX file that is not downloaded has a virtual location, which must not change when its contents
    #       are set again, since its unresolved references would otherwise never get resolved.

    file = loc.File(
        utils.REMOTE_BASE_PATH + "/support/omex/model_with_missing_references.omex",
        False,
    )
    file_contents = utils.binary_to_list(
        utils.binary_file_contents(
            utils.resource_path("support/omex/model_with_missing_references.omex")
        )
    )

    file.contents = file_contents

    unresolved_references = file.unresolved_references

    assert len(unresolved_references) == 2
    assert unresolved_references[0].endswith(
        os.path.join(".virtual.contents", "components", "component.cellml")
    )

    component_file_name = unresolved_references[0]
    units_file_name = (
        component_file_name[: -len("components/component.cellml")] + "units.cellml"
    )
    missing_model_file_name = unresolved_references[1]

    def contents(file_name):
        return utils.text_to_list(
            utils.text_file_contents(
                utils.resource_path(
                    "support/cellml/model_with_nested_imports/" + file_name
                )
            )
        )

    component_file = loc.File(component_file_name, False)

    component_file.contents = contents("components/component.cellml")
    file.contents = file_contents

    assert file.unresolved_references == [units_file_name, missing_model_file_name]

    units_file = loc.File(units_file_name, False)

    units_file.contents = contents("units.cellml")
    file.contents = file_contents

    assert file.unresolved_references == [missing_model_file_name]

    missing_model_file = loc.File(missing_model_file_name, False)

    missing_model_file.contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )
    file.contents = file_contents

    assert file.unresolved_references == []
