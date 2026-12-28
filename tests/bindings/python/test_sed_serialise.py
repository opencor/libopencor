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
import math
import os
import platform
import pytest
import utils
from utils import assert_issues


def cvode_expected_serialisation(source, parameters=None):
    integration_method = (
        parameters["KISAO:0000475"]
        if parameters and "KISAO:0000475" in parameters
        else "BDF"
    )
    iteration_type = (
        parameters["KISAO:0000476"]
        if parameters and "KISAO:0000476" in parameters
        else "Newton"
    )
    linear_solver = (
        parameters["KISAO:0000477"]
        if parameters and "KISAO:0000477" in parameters
        else "Dense"
    )
    preconditioner = (
        parameters["KISAO:0000478"]
        if parameters and "KISAO:0000478" in parameters
        else "Banded"
    )
    interpolate_solution = (
        parameters["KISAO:0000481"]
        if parameters and "KISAO:0000481" in parameters
        else "true"
    )

    return f"""<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="model1" language="urn:sedml:language:cellml" source="{source}"/>
  </listOfModels>
  <listOfSimulations>
    <uniformTimeCourse id="simulation1" initialTime="0" outputStartTime="0" outputEndTime="1000" numberOfSteps="1000">
      <algorithm kisaoID="KISAO:0000019">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000209" value="1e-07"/>
          <algorithmParameter kisaoID="KISAO:0000211" value="1e-07"/>
          <algorithmParameter kisaoID="KISAO:0000415" value="500"/>
          <algorithmParameter kisaoID="KISAO:0000467" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000475" value="{integration_method}"/>
          <algorithmParameter kisaoID="KISAO:0000476" value="{iteration_type}"/>
          <algorithmParameter kisaoID="KISAO:0000477" value="{linear_solver}"/>
          <algorithmParameter kisaoID="KISAO:0000478" value="{preconditioner}"/>
          <algorithmParameter kisaoID="KISAO:0000479" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000480" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000481" value="{interpolate_solution}"/>
        </listOfAlgorithmParameters>
      </algorithm>
    </uniformTimeCourse>
  </listOfSimulations>
  <listOfTasks>
    <task id="task1" modelReference="model1" simulationReference="simulation1"/>
  </listOfTasks>
</sedML>
"""


def kinsol_expected_serialisation(parameters=None):
    linear_solver = (
        parameters["KISAO:0000477"]
        if parameters and "KISAO:0000477" in parameters
        else "Dense"
    )

    return f"""<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="model1" language="urn:sedml:language:cellml" source="api/sed/nla.cellml"/>
  </listOfModels>
  <listOfSimulations>
    <steadyState id="simulation1">
      <algorithm kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000477" value="{linear_solver}"/>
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
"""


def round_trip_sedml(version):
    # Return a SED-ML document, for the given version of SED-ML Level 1, which is formatted as libSEDML would serialise
    # it.
    # Note #1: SED-ML L1V1 has its own namespace.
    # Note #2: SED-ML L1V1 to L1V3 use numberOfPoints while SED-ML L1V4 uses numberOfSteps.

    namespace = (
        "http://sed-ml.org/"
        if version == 1
        else f"http://sed-ml.org/sed-ml/level1/version{version}"
    )
    number_of_points_or_steps = "numberOfPoints" if version < 4 else "numberOfSteps"

    return f"""<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="{namespace}" xmlns:cellml="http://www.cellml.org/cellml/2.0#" level="1" version="{version}">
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
    <uniformTimeCourse id="simulation" initialTime="0" outputStartTime="0" outputEndTime="50" {number_of_points_or_steps}="50000">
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
"""


def round_trip_sedml_with_algorithm(algorithm):
    ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n'

    return round_trip_sedml(4).replace(ALGORITHM, algorithm)


def nla_algorithm(maximum_number_of_iterations):
    return f"""      <nlaAlgorithm xmlns="https://opencor.ws/libopencor" kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000477" value="Dense"/>
          <algorithmParameter kisaoID="KISAO:0000479" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000480" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000486" value="{maximum_number_of_iterations}"/>
        </listOfAlgorithmParameters>
      </nlaAlgorithm>
"""


def round_trip_sedml_with_model(source, list_of_changes):
    SOURCE = 'source="cellml_2.cellml"'
    MODEL_END = "      </notes>\n    </model>"

    return (
        round_trip_sedml(4)
        .replace(SOURCE, f'source="{source}"')
        .replace(MODEL_END, "      </notes>\n" + list_of_changes + "    </model>")
    )


def test_local_cellml_file_with_base_path():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == cvode_expected_serialisation(
        "cellml_2.cellml"
    )


def test_local_cellml_file_without_base_path():
    file_path = utils.resource_path("cellml_2.cellml")
    file = loc.File(file_path)

    file.contents = utils.text_to_list(utils.text_file_contents(file_path))

    document = loc.SedDocument(file)

    if platform.system() == "Windows":
        assert document.serialise() == cvode_expected_serialisation(
            "file:///" + utils.forward_slash_path(file_path)
        )
    else:
        assert document.serialise() == cvode_expected_serialisation(
            "file://" + file_path
        )


def test_relative_local_cellml_file_with_base_path():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)

    assert document.serialise(
        utils.RESOURCE_LOCATION + "/../.."
    ) == cvode_expected_serialisation("tests/res/cellml_2.cellml")


def test_absolute_local_cellml_file_with_relative_base_path():
    # A relative base path is relative to the current working directory, so the model source must still be relative.

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    base_path = os.path.relpath(utils.RESOURCE_LOCATION)

    assert document.serialise(base_path) == cvode_expected_serialisation(
        "cellml_2.cellml"
    )
    assert document.serialise(base_path + "/api") == cvode_expected_serialisation(
        "../cellml_2.cellml"
    )


def test_relative_local_cellml_file_with_absolute_base_path():
    # A relative file name is relative to the current working directory, not to the base path, so the model source must
    # account for it.

    base_path = os.path.relpath(utils.RESOURCE_LOCATION)
    file = loc.File(base_path + "/cellml_2.cellml")
    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == cvode_expected_serialisation(
        "cellml_2.cellml"
    )
    assert document.serialise(
        utils.RESOURCE_LOCATION + "/api"
    ) == cvode_expected_serialisation("../cellml_2.cellml")


def test_relative_local_cellml_file_without_base_path():
    file = loc.File("cellml_2.cellml")

    file.contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )

    document = loc.SedDocument(file)

    assert document.serialise() == cvode_expected_serialisation("cellml_2.cellml")


def test_relative_local_cellml_file_in_directory_without_base_path():
    # A relative file name is serialised as a relative model source, so its directory separators must be forward slashes
    # (i.e. not backslashes on Windows).

    file = loc.File("some/path/cellml_2.cellml", False)

    file.contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )

    document = loc.SedDocument(file)

    assert document.serialise() == cvode_expected_serialisation(
        "some/path/cellml_2.cellml"
    )

    # Load the SED-ML file back.

    sedml_file = loc.File("my_model.sedml", False)

    sedml_file.contents = utils.text_to_list(document.serialise())

    sedml_document = loc.SedDocument(sedml_file)

    assert not sedml_document.has_issues
    assert len(sedml_document.models) == 1
    assert sedml_document.models[0].file == file

    loc.FileManager.instance().unmanage(sedml_file)


def test_local_cellml_file_with_remote_base_path():
    # A model source relative to a remote base path cannot refer to a local model, so the "file" URL of the model is
    # used instead.

    file_path = utils.resource_path("cellml_2.cellml")
    file = loc.File(file_path)
    document = loc.SedDocument(file)

    if platform.system() == "Windows":
        assert document.serialise(
            "https://example.com/"
        ) == cvode_expected_serialisation(
            "file:///" + utils.forward_slash_path(file_path)
        )
    else:
        assert document.serialise(
            "https://example.com/"
        ) == cvode_expected_serialisation("file://" + file_path)


def test_local_cellml_file_with_percent_signs():
    # A model source is a URI reference, so the percent signs in the file name of a local model must be percent-encoded
    # for the model source to refer to that model when the SED-ML file is loaded back.

    cellml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )
    file = loc.File(utils.resource_path("my%20model.cellml"), False)

    file.contents = cellml_contents

    other_file = loc.File(utils.resource_path("my model.cellml"), False)

    other_file.contents = cellml_contents

    document = loc.SedDocument(file)

    if platform.system() == "Windows":
        encoded_file_url = "file:///" + utils.forward_slash_path(
            utils.resource_path("my%2520model.cellml")
        )
    else:
        encoded_file_url = "file://" + utils.resource_path("my%2520model.cellml")

    assert document.serialise(utils.RESOURCE_LOCATION) == cvode_expected_serialisation(
        "my%2520model.cellml"
    )
    assert document.serialise() == cvode_expected_serialisation(encoded_file_url)

    # Load the SED-ML file back using a relative model source, a "file" URL model source, and an absolute model source
    # (which we never generate, but which a third-party tool might).

    for source in [
        "my%2520model.cellml",
        encoded_file_url,
        utils.resource_path("my%2520model.cellml"),
    ]:
        sedml_file = loc.File(utils.resource_path("my_model.sedml"), False)

        sedml_file.contents = utils.text_to_list(cvode_expected_serialisation(source))

        sedml_document = loc.SedDocument(sedml_file)

        assert len(sedml_document.models) == 1
        assert sedml_document.models[0].file == file

        loc.FileManager.instance().unmanage(sedml_file)


def test_local_cellml_file_with_question_marks_and_number_signs():
    # A model source is a URI reference, so the question marks and number signs in the file name of a local model must
    # be percent-encoded for the model source to refer to that model when the SED-ML file is loaded back (rather than to
    # the file which name is the part of that file name that precedes the first question mark or number sign).

    cellml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )
    file = loc.File(utils.resource_path("my?model#1.cellml"), False)

    file.contents = cellml_contents

    other_file = loc.File(utils.resource_path("my"), False)

    other_file.contents = cellml_contents

    document = loc.SedDocument(file)

    if platform.system() == "Windows":
        encoded_file_url = "file:///" + utils.forward_slash_path(
            utils.resource_path("my%3Fmodel%231.cellml")
        )
    else:
        encoded_file_url = "file://" + utils.resource_path("my%3Fmodel%231.cellml")

    assert document.serialise(utils.RESOURCE_LOCATION) == cvode_expected_serialisation(
        "my%3Fmodel%231.cellml"
    )
    assert document.serialise() == cvode_expected_serialisation(encoded_file_url)

    # Load the SED-ML file back using a relative model source, a "file" URL model source, and an absolute model source
    # (which we never generate, but which a third-party tool might).

    for source in [
        "my%3Fmodel%231.cellml",
        encoded_file_url,
        utils.resource_path("my%3Fmodel%231.cellml"),
    ]:
        sedml_file = loc.File(utils.resource_path("my_model.sedml"), False)

        sedml_file.contents = utils.text_to_list(cvode_expected_serialisation(source))

        sedml_document = loc.SedDocument(sedml_file)

        assert len(sedml_document.models) == 1
        assert sedml_document.models[0].file == file

        loc.FileManager.instance().unmanage(sedml_file)


@pytest.mark.skipif(
    platform.system() == "Windows",
    reason="A file name cannot contain a colon on Windows.",
)
def test_local_cellml_file_with_colon():
    # A relative model source which first segment contains a colon must be prefixed with "./" for it not to be mistaken
    # for a URI with a scheme when the SED-ML file is loaded back (in which case the model would be ignored).
    # Note: a file name cannot contain a colon on Windows.

    cellml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )
    file = loc.File(utils.resource_path("my:model.cellml"), False)

    file.contents = cellml_contents

    document = loc.SedDocument(file)
    file_url = "file://" + utils.resource_path("my:model.cellml")

    assert document.serialise(utils.RESOURCE_LOCATION) == cvode_expected_serialisation(
        "./my:model.cellml"
    )
    assert document.serialise() == cvode_expected_serialisation(file_url)

    # Load the SED-ML file back using a relative model source and a "file" URL model source.

    for source in ["./my:model.cellml", file_url]:
        sedml_file = loc.File(utils.resource_path("my_model.sedml"), False)

        sedml_file.contents = utils.text_to_list(cvode_expected_serialisation(source))

        sedml_document = loc.SedDocument(sedml_file)

        assert not sedml_document.has_issues
        assert len(sedml_document.models) == 1
        assert sedml_document.models[0].file == file

        loc.FileManager.instance().unmanage(sedml_file)


@pytest.mark.skipif(
    platform.system() == "Windows",
    reason="A file name cannot contain a colon on Windows.",
)
def test_relative_local_cellml_file_with_colon():
    # A relative file name is serialised as a relative model source (even without a base path), so it must also be
    # prefixed with "./" if its first segment contains a colon.
    # Note: a file name cannot contain a colon on Windows.

    cellml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )
    file = loc.File("my:model.cellml", False)

    file.contents = cellml_contents

    document = loc.SedDocument(file)

    assert document.serialise() == cvode_expected_serialisation("./my:model.cellml")

    # Load the SED-ML file back.

    sedml_file = loc.File("my_model.sedml", False)

    sedml_file.contents = utils.text_to_list(document.serialise())

    sedml_document = loc.SedDocument(sedml_file)

    assert not sedml_document.has_issues
    assert len(sedml_document.models) == 1
    assert sedml_document.models[0].file == file

    loc.FileManager.instance().unmanage(sedml_file)


def test_local_cellml_file_with_non_utf8_character():
    # A model source is an XML attribute, so the bytes in the file name of a local model that are not valid UTF-8 must
    # be percent-encoded for the SED-ML file to be valid and for the model source to refer to that model when the SED-ML
    # file is loaded back.

    cellml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )
    file = loc.File(utils.resource_path("\udcff.cellml"), False)

    file.contents = cellml_contents

    document = loc.SedDocument(file)

    if platform.system() == "Windows":
        encoded_file_url = "file:///" + utils.forward_slash_path(
            utils.resource_path("%FF.cellml")
        )
    else:
        encoded_file_url = "file://" + utils.resource_path("%FF.cellml")

    assert document.serialise(utils.RESOURCE_LOCATION) == cvode_expected_serialisation(
        "%FF.cellml"
    )
    assert document.serialise() == cvode_expected_serialisation(encoded_file_url)

    # Load the SED-ML file back using a relative model source, a "file" URL model source, and an absolute model source
    # (which we never generate, but which a third-party tool might).

    for source in [
        "%FF.cellml",
        encoded_file_url,
        utils.resource_path("%FF.cellml"),
    ]:
        sedml_file = loc.File(utils.resource_path("my_model.sedml"), False)

        sedml_file.contents = utils.text_to_list(cvode_expected_serialisation(source))

        sedml_document = loc.SedDocument(sedml_file)

        assert len(sedml_document.models) == 1
        assert sedml_document.models[0].file == file

        loc.FileManager.instance().unmanage(sedml_file)

    # A base path that is not valid UTF-8 is also used as is.

    other_file = loc.File(utils.resource_path("\udcff/model.cellml"), False)

    other_file.contents = cellml_contents

    assert loc.SedDocument(other_file).serialise(
        utils.resource_path("\udcff")
    ) == cvode_expected_serialisation("model.cellml")


def test_local_cellml_file_with_non_xml_character():
    # A model source is an XML attribute, so the characters in the file name of a local model that are not allowed in an
    # XML document (e.g. U+0001 and U+FFFF) must be percent-encoded for the SED-ML file to be valid and for the model
    # source to refer to that model when the SED-ML file is loaded back.

    cellml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )
    file = loc.File(utils.resource_path("\x01￿.cellml"), False)

    file.contents = cellml_contents

    document = loc.SedDocument(file)

    if platform.system() == "Windows":
        encoded_file_url = "file:///" + utils.forward_slash_path(
            utils.resource_path("%01%EF%BF%BF.cellml")
        )
    else:
        encoded_file_url = "file://" + utils.resource_path("%01%EF%BF%BF.cellml")

    assert document.serialise(utils.RESOURCE_LOCATION) == cvode_expected_serialisation(
        "%01%EF%BF%BF.cellml"
    )
    assert document.serialise() == cvode_expected_serialisation(encoded_file_url)

    # Load the SED-ML file back using a relative model source, a "file" URL model source, and an absolute model source
    # (which we never generate, but which a third-party tool might).

    for source in [
        "%01%EF%BF%BF.cellml",
        encoded_file_url,
        utils.resource_path("%01%EF%BF%BF.cellml"),
    ]:
        sedml_file = loc.File(utils.resource_path("my_model.sedml"), False)

        sedml_file.contents = utils.text_to_list(cvode_expected_serialisation(source))

        sedml_document = loc.SedDocument(sedml_file)

        assert len(sedml_document.models) == 1
        assert sedml_document.models[0].file == file

        loc.FileManager.instance().unmanage(sedml_file)

    # A null character is also percent-encoded, so that the model source doesn't get truncated (and refer to another
    # file). It doesn't get decoded back, though, so a relative model source cannot refer to the model, hence the model
    # source is a "file" URL.

    null_file = loc.File(utils.resource_path("model") + "\0.cellml", False)

    null_file.contents = cellml_contents

    if platform.system() == "Windows":
        encoded_null_file_url = "file:///" + utils.forward_slash_path(
            utils.resource_path("model%00.cellml")
        )
    else:
        encoded_null_file_url = "file://" + utils.resource_path("model%00.cellml")

    assert loc.SedDocument(null_file).serialise(
        utils.RESOURCE_LOCATION
    ) == cvode_expected_serialisation(encoded_null_file_url)


def test_remote_cellml_file_with_non_utf8_character():
    # A model source is an XML attribute, so the bytes in the URL of a remote model that are not valid UTF-8 must be
    # percent-encoded for the SED-ML file to be valid and for the model source to refer to that model when the SED-ML
    # file is loaded back.

    cellml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )
    file = loc.File("https://example.com/%FF.cellml", False)

    file.contents = cellml_contents

    document = loc.SedDocument(file)

    assert document.serialise("https://example.com/") == cvode_expected_serialisation(
        "%FF.cellml"
    )
    assert document.serialise() == cvode_expected_serialisation(
        "https://example.com/%FF.cellml"
    )

    # Load the SED-ML file back using a relative model source and an absolute model source.

    for source in ["%FF.cellml", "https://example.com/%FF.cellml"]:
        sedml_file = loc.File("https://example.com/my_model.sedml", False)

        sedml_file.contents = utils.text_to_list(cvode_expected_serialisation(source))

        sedml_document = loc.SedDocument(sedml_file)

        assert len(sedml_document.models) == 1
        assert sedml_document.models[0].file == file

        loc.FileManager.instance().unmanage(sedml_file)


def test_remote_cellml_file_with_colon():
    # A relative model source which first segment contains a colon must be prefixed with "./" for it not to be mistaken
    # for a URI with a scheme when the SED-ML file is loaded back (in which case the model would be ignored).

    cellml_contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )
    file = loc.File("https://example.com/my:model.cellml", False)

    file.contents = cellml_contents

    document = loc.SedDocument(file)

    assert document.serialise("https://example.com/") == cvode_expected_serialisation(
        "./my:model.cellml"
    )
    assert document.serialise() == cvode_expected_serialisation(
        "https://example.com/my:model.cellml"
    )

    # Load the SED-ML file back using a relative model source and an absolute model source.

    for source in ["./my:model.cellml", "https://example.com/my:model.cellml"]:
        sedml_file = loc.File("https://example.com/my_model.sedml", False)

        sedml_file.contents = utils.text_to_list(cvode_expected_serialisation(source))

        sedml_document = loc.SedDocument(sedml_file)

        assert not sedml_document.has_issues
        assert len(sedml_document.models) == 1
        assert sedml_document.models[0].file == file

        loc.FileManager.instance().unmanage(sedml_file)


def test_remote_cellml_file_with_base_path():
    file = loc.File(utils.REMOTE_FILE)
    document = loc.SedDocument(file)

    assert document.serialise(utils.REMOTE_BASE_PATH) == cvode_expected_serialisation(
        "cellml_2.cellml"
    )


def test_remote_cellml_file_without_base_path():
    file = loc.File(utils.REMOTE_FILE)
    document = loc.SedDocument(file)

    assert document.serialise() == cvode_expected_serialisation(
        "https://raw.githubusercontent.com/opencor/libopencor/master/tests/res/cellml_2.cellml"
    )


def test_relative_remote_cellml_file_with_base_path():
    file = loc.File(utils.REMOTE_FILE)
    document = loc.SedDocument(file)

    assert document.serialise(
        utils.REMOTE_BASE_PATH + "/../.."
    ) == cvode_expected_serialisation("tests/res/cellml_2.cellml")


def test_remote_cellml_file_with_other_base_path():
    # A model source relative to a base path with another scheme or host, or to a local base path, cannot refer to a
    # remote model, so the URL of the model is used instead.

    file = loc.File("https://example.com/cellml_2.cellml", False)

    file.contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )

    document = loc.SedDocument(file)

    for base_path in [
        "http://example.com/",
        "https://other.example.com/",
        utils.RESOURCE_LOCATION,
    ]:
        assert document.serialise(base_path) == cvode_expected_serialisation(
            "https://example.com/cellml_2.cellml"
        )


def test_dae_model():
    EXPECTED_SERIALISATION = """<?xml version="1.0" encoding="UTF-8"?>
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
"""

    file = loc.File(utils.resource_path("api/sed/dae.cellml"))
    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == EXPECTED_SERIALISATION


def test_nla_model():
    file = loc.File(utils.resource_path("api/sed/nla.cellml"))
    document = loc.SedDocument(file)

    assert (
        document.serialise(utils.RESOURCE_LOCATION) == kinsol_expected_serialisation()
    )


def test_algebraic_model():
    EXPECTED_SERIALISATION = """<?xml version="1.0" encoding="UTF-8"?>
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
"""

    file = loc.File(utils.resource_path("api/sed/algebraic.cellml"))
    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == EXPECTED_SERIALISATION


def sed_change_expected_serialisation(component, variable, new_value):
    if platform.system() == "Windows":
        source = "file:///" + utils.forward_slash_path(utils.resource_path("file.txt"))
    else:
        source = "file://" + utils.resource_path("file.txt")

    return f"""<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="model1" language="urn:sedml:language:cellml" source="{source}">
      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name='{component}']/cellml:variable[@name='{variable}']" newValue="{new_value}"/>
      </listOfChanges>
    </model>
  </listOfModels>
</sedML>
"""


def test_model_with_changes():
    change_attribute = loc.SedChangeAttribute("component", "variable", "123.456789")

    assert (
        change_attribute.target
        == "/cellml:model/cellml:component[@name='component']/cellml:variable[@name='variable']"
    )
    assert change_attribute.component_name == "component"
    assert change_attribute.variable_name == "variable"
    assert change_attribute.new_value == "123.456789"

    document = loc.SedDocument()
    file = loc.File(utils.resource_path("file.txt"))
    model = loc.SedModel(document, file)

    assert model.add_change(change_attribute)
    assert document.add_model(model)

    assert document.serialise() == sed_change_expected_serialisation(
        "component", "variable", "123.456789"
    )

    change_attribute.component_name = "new_component"
    change_attribute.variable_name = "new_variable"
    change_attribute.new_value = "987.654321"

    assert (
        change_attribute.target
        == "/cellml:model/cellml:component[@name='new_component']/cellml:variable[@name='new_variable']"
    )
    assert change_attribute.component_name == "new_component"
    assert change_attribute.variable_name == "new_variable"
    assert change_attribute.new_value == "987.654321"

    assert document.serialise() == sed_change_expected_serialisation(
        "new_component", "new_variable", "987.654321"
    )


def test_fixed_step_ode_solver():
    EXPECTED_SERIALISATION = """<?xml version="1.0" encoding="UTF-8"?>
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
"""

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.ode_solver = loc.SolverForwardEuler()

    assert document.serialise(utils.RESOURCE_LOCATION) == EXPECTED_SERIALISATION


def test_cvode_solver_with_adams_moulton_integration_method():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.integration_method = loc.SolverCvode.IntegrationMethod.AdamsMoulton

    assert document.serialise(utils.RESOURCE_LOCATION) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000475": "Adams-Moulton"}
    )


def test_cvode_solver_with_functional_iteration_type():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.iteration_type = loc.SolverCvode.IterationType.Functional

    assert document.serialise(utils.RESOURCE_LOCATION) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000476": "Functional"}
    )


def test_cvode_solver_with_banded_linear_solver():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Banded

    assert document.serialise(utils.RESOURCE_LOCATION) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000477": "Banded"}
    )


def test_cvode_solver_with_diagonal_linear_solver():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Diagonal

    assert document.serialise(utils.RESOURCE_LOCATION) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000477": "Diagonal"}
    )


def test_cvode_solver_with_gmres_linear_solver():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Gmres

    assert document.serialise(utils.RESOURCE_LOCATION) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000477": "GMRES"}
    )


def test_cvode_solver_with_bicgstab_linear_solver():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Bicgstab

    assert document.serialise(utils.RESOURCE_LOCATION) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000477": "BiCGStab"}
    )


def test_cvode_solver_with_tfqmr_linear_solver():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Tfqmr

    assert document.serialise(utils.RESOURCE_LOCATION) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000477": "TFQMR"}
    )


def test_cvode_solver_with_no_preconditioner():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.preconditioner = loc.SolverCvode.Preconditioner.No

    assert document.serialise(utils.RESOURCE_LOCATION) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000478": "No"}
    )


def test_cvode_solver_with_no_interpolate_solution():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.interpolate_solution = False

    assert document.serialise(utils.RESOURCE_LOCATION) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000481": "false"}
    )


def test_kinsol_solver_with_banded_linear_solver():
    file = loc.File(utils.resource_path("api/sed/nla.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.nla_solver

    solver.linear_solver = loc.SolverKinsol.LinearSolver.Banded

    assert document.serialise(utils.RESOURCE_LOCATION) == kinsol_expected_serialisation(
        {"KISAO:0000477": "Banded"}
    )


def test_kinsol_solver_with_gmres_linear_solver():
    file = loc.File(utils.resource_path("api/sed/nla.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.nla_solver

    solver.linear_solver = loc.SolverKinsol.LinearSolver.Gmres

    assert document.serialise(utils.RESOURCE_LOCATION) == kinsol_expected_serialisation(
        {"KISAO:0000477": "GMRES"}
    )


def test_kinsol_solver_with_bicgstab_linear_solver():
    file = loc.File(utils.resource_path("api/sed/nla.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.nla_solver

    solver.linear_solver = loc.SolverKinsol.LinearSolver.Bicgstab

    assert document.serialise(utils.RESOURCE_LOCATION) == kinsol_expected_serialisation(
        {"KISAO:0000477": "BiCGStab"}
    )


def test_kinsol_solver_with_tfqmr_linear_solver():
    file = loc.File(utils.resource_path("api/sed/nla.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.nla_solver

    solver.linear_solver = loc.SolverKinsol.LinearSolver.Tfqmr

    assert document.serialise(utils.RESOURCE_LOCATION) == kinsol_expected_serialisation(
        {"KISAO:0000477": "TFQMR"}
    )


def test_one_step_simulation():
    EXPECTED_SERIALISATION = """<?xml version="1.0" encoding="UTF-8"?>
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
"""

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)

    document.remove_simulation(document.simulations[0])

    simulation = loc.SedOneStep(document)

    document.add_simulation(simulation)

    assert document.serialise(utils.RESOURCE_LOCATION) == EXPECTED_SERIALISATION


def test_analysis_simulation():
    EXPECTED_SERIALISATION = """<?xml version="1.0" encoding="UTF-8"?>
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
"""

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)

    document.remove_simulation(document.simulations[0])

    simulation = loc.SedAnalysis(document)

    document.add_simulation(simulation)

    assert document.serialise(utils.RESOURCE_LOCATION) == EXPECTED_SERIALISATION


def test_sedml_file():
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Warning,
            "SED-ML file: the model 'cellml_2.cellml' could not be found in the file manager. It has been automatically added to it.",
        ],
    ]

    file = loc.File(utils.resource_path("cellml_2.sedml"))
    document = loc.SedDocument(file)

    assert_issues(document, EXPECTED_ISSUES)
    assert document.serialise(utils.RESOURCE_LOCATION) == utils.text_file_contents(
        utils.resource_path("api/sed/serialise/cellml_2.sedml")
    )


def test_sed_simulation():
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Warning,
            "SED-ML file: the solver 'KISAO:1234567' is not recognised. The CVODE solver will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | Forward Euler: the parameter 'KISAO:1234567' is not recognised. It will be ignored.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | Fourth-order Runge-Kutta: the step ('KISAO:0000483') cannot be equal to '-1.23'. It must be greater or equal to 0. A step of 1 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | Heun: the step ('KISAO:0000483') cannot be equal to 'nan'. It must be greater or equal to 0. A step of 1 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | Second-order Runge-Kutta: the step ('KISAO:0000483') cannot be equal to '1.23e456789'. It must be greater or equal to 0. A step of 1 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the parameter 'KISAO:1234567' is not recognised. It will be ignored.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the relative tolerance ('KISAO:0000209') cannot be equal to '-1e-03'. It must be greater or equal to 0. A relative tolerance of 1e-07 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the absolute tolerance ('KISAO:0000211') cannot be equal to '-1e-05'. It must be greater or equal to 0. An absolute tolerance of 1e-07 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the maximum number of steps ('KISAO:0000415') cannot be equal to '-369'. It must be greater than 0. A maximum number of steps of 500 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the maximum step ('KISAO:0000467') cannot be equal to '-0.01'. It must be greater or equal to 0. A maximum step of 0 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the upper half-bandwidth ('KISAO:0000479') cannot be equal to '-1'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the lower half-bandwidth ('KISAO:0000480') cannot be equal to '-2'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the relative tolerance ('KISAO:0000209') cannot be equal to 'NotANumber'. It must be greater or equal to 0. A relative tolerance of 1e-07 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the absolute tolerance ('KISAO:0000211') cannot be equal to 'NotANumber'. It must be greater or equal to 0. An absolute tolerance of 1e-07 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the maximum number of steps ('KISAO:0000415') cannot be equal to 'NotANumber'. It must be greater than 0. A maximum number of steps of 500 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the maximum step ('KISAO:0000467') cannot be equal to 'NotANumber'. It must be greater or equal to 0. A maximum step of 0 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the integration method ('KISAO:0000475') cannot be equal to 'Unknown'. It must be equal to 'BDF' or 'Adams-Moulton'. A BDF integration method will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the iteration type ('KISAO:0000476') cannot be equal to 'Unknown'. It must be equal to 'Functional' or 'Newton'. A Newton iteration type will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the preconditioner ('KISAO:0000478') cannot be equal to 'Unknown'. It must be equal to 'No' or 'Banded'. A Banded preconditioner will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the upper half-bandwidth ('KISAO:0000479') cannot be equal to 'NotANumber'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the lower half-bandwidth ('KISAO:0000480') cannot be equal to 'NotANumber'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the interpolate solution parameter ('KISAO:0000481') cannot be equal to 'True'. It must be equal to 'true' or 'false'. A value of true will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the relative tolerance ('KISAO:0000209') cannot be equal to '1.23e456789'. It must be greater or equal to 0. A relative tolerance of 1e-07 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the absolute tolerance ('KISAO:0000211') cannot be equal to '1.23e456789'. It must be greater or equal to 0. An absolute tolerance of 1e-07 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the maximum number of steps ('KISAO:0000415') cannot be equal to '1234567890123'. It must be greater than 0. A maximum number of steps of 500 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the maximum step ('KISAO:0000467') cannot be equal to '1.23e456789'. It must be greater or equal to 0. A maximum step of 0 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the upper half-bandwidth ('KISAO:0000479') cannot be equal to '1234567890123'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the lower half-bandwidth ('KISAO:0000480') cannot be equal to '1234567890123'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | CVODE: the linear solver ('KISAO:0000477') cannot be equal to 'Unknown'. It must be equal to 'Dense', 'Banded', 'Diagonal', 'GMRES', 'BiCGStab', or 'TFQMR'. A Dense linear solver will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | KINSOL: the parameter 'KISAO:1234567' is not recognised. It will be ignored.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | KINSOL: the maximum number of iterations ('KISAO:0000486') cannot be equal to '-123'. It must be greater than 0. A maximum number of iterations of 200 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | KINSOL: the upper half-bandwidth ('KISAO:0000479') cannot be equal to '-1'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | KINSOL: the lower half-bandwidth ('KISAO:0000480') cannot be equal to '-2'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | KINSOL: the maximum number of iterations ('KISAO:0000486') cannot be equal to 'NotANumber'. It must be greater than 0. A maximum number of iterations of 200 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | KINSOL: the upper half-bandwidth ('KISAO:0000479') cannot be equal to 'NotANumber'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | KINSOL: the lower half-bandwidth ('KISAO:0000480') cannot be equal to 'NotANumber'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | KINSOL: the maximum number of iterations ('KISAO:0000486') cannot be equal to '1234567890123'. It must be greater than 0. A maximum number of iterations of 200 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | KINSOL: the upper half-bandwidth ('KISAO:0000479') cannot be equal to '1234567890123'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | KINSOL: the lower half-bandwidth ('KISAO:0000480') cannot be equal to '1234567890123'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead.",
        ],
        [
            loc.Issue.Type.Warning,
            "SED-ML file | KINSOL: the linear solver ('KISAO:0000477') cannot be equal to 'Unknown'. It must be equal to 'Dense', 'Banded', 'GMRES', 'BiCGStab', or 'TFQMR'. A Dense linear solver will be used instead.",
        ],
    ]

    file = loc.File(utils.resource_path("api/sed/simulations.sedml"))
    document = loc.SedDocument(file)

    assert_issues(document, EXPECTED_ISSUES)
    assert document.serialise(utils.RESOURCE_LOCATION) == utils.text_file_contents(
        utils.resource_path("api/sed/serialise/simulations.sedml")
    )


def test_round_trip():
    for version in range(1, 5):
        sedml = round_trip_sedml(version)
        file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

        file.contents = utils.text_to_list(sedml)

        document = loc.SedDocument(file)

        assert document.serialise(utils.RESOURCE_LOCATION) == sedml

        loc.FileManager.instance().unmanage(file)


def test_round_trip_with_modified_uniform_time_course():
    for version in range(1, 5):
        NEW_INITIAL_TIME = 1.0
        NEW_OUTPUT_START_TIME = 2.0
        NEW_OUTPUT_END_TIME = 3.45
        NEW_NUMBER_OF_STEPS = 123

        sedml = round_trip_sedml(version)
        file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

        file.contents = utils.text_to_list(sedml)

        document = loc.SedDocument(file)
        uniform_time_course = document.simulation(0)

        uniform_time_course.initial_time = NEW_INITIAL_TIME
        uniform_time_course.output_start_time = NEW_OUTPUT_START_TIME
        uniform_time_course.output_end_time = NEW_OUTPUT_END_TIME
        uniform_time_course.number_of_steps = NEW_NUMBER_OF_STEPS

        number_of_steps = "numberOfPoints" if version < 4 else "numberOfSteps"

        sedml = sedml.replace(
            f'initialTime="0" outputStartTime="0" outputEndTime="50" {number_of_steps}="50000"',
            f'initialTime="1" outputStartTime="2" outputEndTime="3.45" {number_of_steps}="123"',
        )

        assert document.serialise(utils.RESOURCE_LOCATION) == sedml

        loc.FileManager.instance().unmanage(file)


def test_round_trip_with_unset_uniform_time_course_attribute():
    INITIAL_TIME = 'initialTime="0" '

    sedml = round_trip_sedml(4)

    sedml = sedml.replace(INITIAL_TIME, "")

    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    uniform_time_course = document.simulation(0)

    uniform_time_course.output_start_time = math.nan

    OUTPUT_START_TIME = 'outputStartTime="0"'

    sedml = sedml.replace(OUTPUT_START_TIME, 'outputStartTime="NaN"')

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_modified_one_step():
    # Note: a one-step simulation is only available from SED-ML L1V2.

    for version in range(2, 5):
        UNIFORM_TIME_COURSE_END = "</uniformTimeCourse>"
        NEW_STEP = 3.45

        sedml = round_trip_sedml(version)
        number_of_steps = "numberOfPoints" if version < 4 else "numberOfSteps"

        sedml = sedml.replace(
            f'<uniformTimeCourse id="simulation" initialTime="0" outputStartTime="0" outputEndTime="50" {number_of_steps}="50000">',
            '<oneStep id="simulation" step="1">',
        )
        sedml = sedml.replace(UNIFORM_TIME_COURSE_END, "</oneStep>")

        file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

        file.contents = utils.text_to_list(sedml)

        document = loc.SedDocument(file)

        assert document.serialise(utils.RESOURCE_LOCATION) == sedml

        one_step = document.simulation(0)

        one_step.step = NEW_STEP

        STEP = 'step="1"'

        sedml = sedml.replace(STEP, 'step="3.45"')

        assert document.serialise(utils.RESOURCE_LOCATION) == sedml

        loc.FileManager.instance().unmanage(file)


def test_round_trip_with_modified_algorithm_parameters():
    NEW_MAXIMUM_NUMBER_OF_STEPS = 123
    NEW_MAXIMUM_STEP = 0.1

    sedml = round_trip_sedml_with_algorithm(
        """      <algorithm kisaoID="KISAO:0000019">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000209" value="-1e-03"/>
          <algorithmParameter kisaoID="KISAO:0000415" value="369"/>
          <algorithmParameter kisaoID="KISAO:1234567" value="Unknown"/>
        </listOfAlgorithmParameters>
      </algorithm>
"""
    )
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    cvode = document.simulation(0).ode_solver

    cvode.maximum_number_of_steps = NEW_MAXIMUM_NUMBER_OF_STEPS
    cvode.maximum_step = NEW_MAXIMUM_STEP

    assert document.serialise(
        utils.RESOURCE_LOCATION
    ) == round_trip_sedml_with_algorithm(
        """      <algorithm kisaoID="KISAO:0000019">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000209" value="-1e-03"/>
          <algorithmParameter kisaoID="KISAO:0000415" value="123"/>
          <algorithmParameter kisaoID="KISAO:1234567" value="Unknown"/>
          <algorithmParameter kisaoID="KISAO:0000467" value="0.1"/>
        </listOfAlgorithmParameters>
      </algorithm>
"""
    )

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_modified_unrecognised_algorithm():
    # Check that an algorithm that is not recognised, in which case CVODE is used instead, is serialised as is unless a
    # property of CVODE gets modified, in which case it is replaced with CVODE.

    NEW_MAXIMUM_NUMBER_OF_STEPS = 123

    sedml = round_trip_sedml_with_algorithm(
        """      <algorithm kisaoID="KISAO:0000088">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000209" value="1e-03"/>
          <algorithmParameter kisaoID="KISAO:1234567" value="Unknown"/>
        </listOfAlgorithmParameters>
      </algorithm>
"""
    )
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    cvode = document.simulation(0).ode_solver

    cvode.maximum_number_of_steps = NEW_MAXIMUM_NUMBER_OF_STEPS

    assert document.serialise(
        utils.RESOURCE_LOCATION
    ) == round_trip_sedml_with_algorithm(
        """      <algorithm kisaoID="KISAO:0000019">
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
"""
    )

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_replaced_algorithm():
    STEP = 0.01

    sedml = round_trip_sedml(4)
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    forward_euler = loc.SolverForwardEuler()

    forward_euler.step = STEP

    document.simulation(0).ode_solver = forward_euler

    assert document.serialise(
        utils.RESOURCE_LOCATION
    ) == round_trip_sedml_with_algorithm(
        """      <algorithm kisaoID="KISAO:0000030">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000483" value="0.01"/>
        </listOfAlgorithmParameters>
      </algorithm>
"""
    )

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_removed_algorithm():
    # Check that a simulation without an algorithm is serialised as is and that removing the solver of a simulation
    # removes its algorithm.

    UNIFORM_TIME_COURSE_END = '">\n    </uniformTimeCourse>'

    sedml = round_trip_sedml_with_algorithm("").replace(UNIFORM_TIME_COURSE_END, '"/>')

    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)

    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(round_trip_sedml(4))

    document = loc.SedDocument(file)

    document.simulation(0).ode_solver = None

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_nla_algorithm():
    ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n'
    MAXIMUM_NUMBER_OF_ITERATIONS = 123
    NEW_MAXIMUM_NUMBER_OF_ITERATIONS = 369

    sedml = round_trip_sedml_with_algorithm(
        ALGORITHM + nla_algorithm(MAXIMUM_NUMBER_OF_ITERATIONS)
    )
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    simulation = document.simulation(0)
    kinsol = simulation.nla_solver

    kinsol.maximum_number_of_iterations = NEW_MAXIMUM_NUMBER_OF_ITERATIONS

    assert document.serialise(
        utils.RESOURCE_LOCATION
    ) == round_trip_sedml_with_algorithm(
        ALGORITHM + nla_algorithm(NEW_MAXIMUM_NUMBER_OF_ITERATIONS)
    )

    simulation.nla_solver = None

    assert document.serialise(utils.RESOURCE_LOCATION) == round_trip_sedml(4)

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_nla_algorithm_and_no_algorithm():
    # Check that an nlaAlgorithm element is used even if there is no algorithm element, in which case it is serialised
    # as an algorithm element since there is no ODE solver, and that it is not serialised if it gets removed.

    MAXIMUM_NUMBER_OF_ITERATIONS = 123
    UNIFORM_TIME_COURSE_END = '">\n    </uniformTimeCourse>'

    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(
        round_trip_sedml_with_algorithm(nla_algorithm(MAXIMUM_NUMBER_OF_ITERATIONS))
    )

    document = loc.SedDocument(file)
    simulation = document.simulation(0)
    kinsol = simulation.nla_solver

    assert simulation.ode_solver is None
    assert kinsol is not None
    assert kinsol.maximum_number_of_iterations == MAXIMUM_NUMBER_OF_ITERATIONS
    assert document.serialise(
        utils.RESOURCE_LOCATION
    ) == round_trip_sedml_with_algorithm("""      <algorithm kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000477" value="Dense"/>
          <algorithmParameter kisaoID="KISAO:0000479" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000480" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000486" value="123"/>
        </listOfAlgorithmParameters>
      </algorithm>
""")

    simulation.nla_solver = None

    sedml = round_trip_sedml_with_algorithm("").replace(UNIFORM_TIME_COURSE_END, '"/>')

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_nla_algorithm_and_unusable_id():
    # Check that an NLA solver is serialised with, and loaded for, the correct simulation, even if the id of that
    # simulation is missing, not unique, or contains characters that need escaping.

    SIMULATION_START = '    <uniformTimeCourse id="simulation"'
    SIMULATION_END = """ initialTime="0" outputStartTime="0" outputEndTime="50" numberOfSteps="50000">
      <algorithm kisaoID="KISAO:0000019"/>
"""
    END_TAG = "    </uniformTimeCourse>\n"
    SIMULATION = SIMULATION_START + SIMULATION_END + END_TAG
    MAXIMUM_NUMBER_OF_ITERATIONS = 123

    for id in ["", ' id="simulation"', ' id="a&amp;b&lt;c"']:
        simulation_start = "    <uniformTimeCourse" + id + SIMULATION_END
        simulation = simulation_start + END_TAG
        simulation_with_nla_algorithm = (
            simulation_start + nla_algorithm(MAXIMUM_NUMBER_OF_ITERATIONS) + END_TAG
        )
        sedml = round_trip_sedml(4)
        expected_sedml = sedml

        sedml = sedml.replace(SIMULATION, simulation + simulation + simulation)
        expected_sedml = expected_sedml.replace(
            SIMULATION,
            simulation + simulation_with_nla_algorithm + simulation_with_nla_algorithm,
        )

        file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

        file.contents = utils.text_to_list(sedml)

        document = loc.SedDocument(file)
        kinsol = loc.SolverKinsol()

        kinsol.maximum_number_of_iterations = MAXIMUM_NUMBER_OF_ITERATIONS

        document.simulation(1).nla_solver = kinsol
        document.simulation(2).nla_solver = kinsol

        assert document.serialise(utils.RESOURCE_LOCATION) == expected_sedml

        file.contents = utils.text_to_list(expected_sedml)

        document = loc.SedDocument(file)

        assert document.simulation(0).nla_solver is None

        for i in range(1, 3):
            kinsol = document.simulation(i).nla_solver

            assert kinsol is not None
            assert kinsol.maximum_number_of_iterations == MAXIMUM_NUMBER_OF_ITERATIONS

        assert document.serialise(utils.RESOURCE_LOCATION) == expected_sedml

        loc.FileManager.instance().unmanage(file)


def test_round_trip_with_nla_algorithm_and_sedml_namespace_prefix():
    # Check that an NLA solver is serialised with its simulation, even if the SED-ML namespace is also declared with a
    # prefix, be it before or after the default namespace.

    ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n'
    NAMESPACE = 'xmlns="http://sed-ml.org/sed-ml/level1/version4"'
    PREFIXED_NAMESPACE = 'xmlns:sed="http://sed-ml.org/sed-ml/level1/version4"'
    MAXIMUM_NUMBER_OF_ITERATIONS = 123

    for namespaces in [
        PREFIXED_NAMESPACE + " " + NAMESPACE,
        NAMESPACE + " " + PREFIXED_NAMESPACE,
    ]:
        sedml = round_trip_sedml_with_algorithm(
            ALGORITHM + nla_algorithm(MAXIMUM_NUMBER_OF_ITERATIONS)
        )

        sedml = sedml.replace(NAMESPACE, namespaces)

        file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

        file.contents = utils.text_to_list(sedml)

        document = loc.SedDocument(file)

        assert document.serialise(utils.RESOURCE_LOCATION) == sedml

        loc.FileManager.instance().unmanage(file)


def test_nla_algorithm_and_ignored_element():
    # Check that an NLA solver is loaded for the correct simulation, even if that simulation comes after an element that
    # is not a simulation and which is therefore ignored.

    ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n'
    LIST_OF_SIMULATIONS = "  <listOfSimulations>\n"
    MAXIMUM_NUMBER_OF_ITERATIONS = 123

    sedml = round_trip_sedml_with_algorithm(
        ALGORITHM + nla_algorithm(MAXIMUM_NUMBER_OF_ITERATIONS)
    )

    sedml = sedml.replace(LIST_OF_SIMULATIONS, LIST_OF_SIMULATIONS + "    <unknown/>\n")

    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.simulation_count == 1

    kinsol = document.simulation(0).nla_solver

    assert kinsol is not None
    assert kinsol.maximum_number_of_iterations == MAXIMUM_NUMBER_OF_ITERATIONS

    loc.FileManager.instance().unmanage(file)


def test_nla_algorithm_and_no_namespace():
    # Check that an nlaAlgorithm element, or any of its descendants, that has no namespace is ignored.

    ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n'
    NLA_ALGORITHM = '      <nlaAlgorithm xmlns="" kisaoID="KISAO:0000282"/>\n'
    LIST_OF_ALGORITHM_PARAMETERS = """      <nlaAlgorithm xmlns="https://opencor.ws/libopencor" kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters xmlns="">
          <algorithmParameter kisaoID="KISAO:0000486" value="123"/>
        </listOfAlgorithmParameters>
      </nlaAlgorithm>
"""
    ALGORITHM_PARAMETER = """      <nlaAlgorithm xmlns="https://opencor.ws/libopencor" kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters>
          <algorithmParameter xmlns="" kisaoID="KISAO:0000486" value="123"/>
        </listOfAlgorithmParameters>
      </nlaAlgorithm>
"""
    DEFAULT_MAXIMUM_NUMBER_OF_ITERATIONS = 200

    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(
        round_trip_sedml_with_algorithm(ALGORITHM + NLA_ALGORITHM)
    )

    document = loc.SedDocument(file)

    assert document.simulation(0).ode_solver is not None
    assert document.simulation(0).nla_solver is None

    for nla_algorithm in [LIST_OF_ALGORITHM_PARAMETERS, ALGORITHM_PARAMETER]:
        file.contents = utils.text_to_list(
            round_trip_sedml_with_algorithm(ALGORITHM + nla_algorithm)
        )

        document = loc.SedDocument(file)

        kinsol = document.simulation(0).nla_solver

        assert kinsol is not None
        assert (
            kinsol.maximum_number_of_iterations == DEFAULT_MAXIMUM_NUMBER_OF_ITERATIONS
        )

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_legacy_nla_solver():
    # Check that an unchanged legacy NLA solver is serialised as is and that a changed one gets serialised as an
    # nlaAlgorithm element, with the legacy NLA solver being removed from the annotation, which itself gets removed if
    # it becomes empty, and that the legacy NLA solver also gets removed if we don't have an NLA solver anymore.

    ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n'
    LEGACY_NLA_SOLVER = """        <nlaSolver xmlns="http://www.opencor.ws/" name="KINSOL">
          <solverProperty id="MaximumNumberOfIterations" value="123"/>
        </nlaSolver>
"""
    OTHER_ANNOTATION = """        <test xmlns="https://opencor.ws/test">Some annotation.</test>
        <test xmlns="http://www.opencor.ws/">Some OpenCOR annotation.</test>
"""
    NEW_MAXIMUM_NUMBER_OF_ITERATIONS = 369

    for other_annotation in ["", OTHER_ANNOTATION]:
        sedml = round_trip_sedml_with_algorithm(
            "      <annotation>\n"
            + LEGACY_NLA_SOLVER
            + other_annotation
            + "      </annotation>\n"
            + ALGORITHM
        )
        file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

        file.contents = utils.text_to_list(sedml)

        document = loc.SedDocument(file)

        assert document.serialise(utils.RESOURCE_LOCATION) == sedml

        simulation = document.simulation(0)
        kinsol = simulation.nla_solver
        annotation = (
            ""
            if other_annotation == ""
            else "      <annotation>\n" + other_annotation + "      </annotation>\n"
        )

        kinsol.maximum_number_of_iterations = NEW_MAXIMUM_NUMBER_OF_ITERATIONS

        assert document.serialise(
            utils.RESOURCE_LOCATION
        ) == round_trip_sedml_with_algorithm(
            annotation + ALGORITHM + nla_algorithm(NEW_MAXIMUM_NUMBER_OF_ITERATIONS)
        )

        simulation.nla_solver = None

        assert document.serialise(
            utils.RESOURCE_LOCATION
        ) == round_trip_sedml_with_algorithm(annotation + ALGORITHM)

        loc.FileManager.instance().unmanage(file)


def test_round_trip_with_ignored_legacy_nla_solver():
    # Check that a legacy NLA solver that is ignored, because there is an nlaAlgorithm element, is serialised as is
    # unless we don't have an NLA solver anymore, in which case it gets removed.

    ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n'
    ANNOTATION = """      <annotation>
        <nlaSolver xmlns="http://www.opencor.ws/" name="KINSOL">
          <solverProperty id="MaximumNumberOfIterations" value="77"/>
        </nlaSolver>
      </annotation>
"""
    MAXIMUM_NUMBER_OF_ITERATIONS = 123
    NEW_MAXIMUM_NUMBER_OF_ITERATIONS = 369

    sedml = round_trip_sedml_with_algorithm(
        ANNOTATION + ALGORITHM + nla_algorithm(MAXIMUM_NUMBER_OF_ITERATIONS)
    )
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    simulation = document.simulation(0)
    kinsol = simulation.nla_solver

    kinsol.maximum_number_of_iterations = NEW_MAXIMUM_NUMBER_OF_ITERATIONS

    assert document.serialise(
        utils.RESOURCE_LOCATION
    ) == round_trip_sedml_with_algorithm(
        ANNOTATION + ALGORITHM + nla_algorithm(NEW_MAXIMUM_NUMBER_OF_ITERATIONS)
    )

    simulation.nla_solver = None

    assert document.serialise(
        utils.RESOURCE_LOCATION
    ) == round_trip_sedml_with_algorithm(ALGORITHM)

    loc.FileManager.instance().unmanage(file)


def test_ignored_legacy_nla_solver_and_ode_solver():
    # Check that a legacy NLA solver that is ignored, because the algorithm is an NLA solver or because there is no
    # algorithm, is not used when loading a serialised document that has an ODE solver, but no NLA solver.

    ANNOTATION = """      <annotation>
        <nlaSolver xmlns="http://www.opencor.ws/" name="KINSOL"/>
      </annotation>
"""
    NLA_ALGORITHM = '      <algorithm kisaoID="KISAO:0000282"/>\n'

    for algorithm in ["", NLA_ALGORITHM]:
        sedml = round_trip_sedml_with_algorithm(ANNOTATION + algorithm)
        file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

        file.contents = utils.text_to_list(sedml)

        document = loc.SedDocument(file)

        assert document.serialise(utils.RESOURCE_LOCATION) == sedml

        simulation = document.simulation(0)

        simulation.ode_solver = loc.SolverCvode()
        simulation.nla_solver = None

        file.contents = utils.text_to_list(document.serialise(utils.RESOURCE_LOCATION))

        document = loc.SedDocument(file)
        simulation = document.simulation(0)

        assert simulation.ode_solver is not None
        assert simulation.nla_solver is None

        loc.FileManager.instance().unmanage(file)


def test_round_trip_with_no_legacy_nla_solver():
    # Check that an annotation that has no legacy NLA solver, be it empty or not, is serialised as is.

    ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n'
    EMPTY_ANNOTATION = "      <annotation/>\n"
    OTHER_ANNOTATION = """      <annotation>
        <test xmlns="https://opencor.ws/test">Some annotation.</test>
      </annotation>
"""

    for annotation in [EMPTY_ANNOTATION, OTHER_ANNOTATION]:
        sedml = round_trip_sedml_with_algorithm(annotation + ALGORITHM)
        file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

        file.contents = utils.text_to_list(sedml)

        document = loc.SedDocument(file)

        assert document.serialise(utils.RESOURCE_LOCATION) == sedml

        loc.FileManager.instance().unmanage(file)


def test_round_trip_with_modified_model_changes():
    sedml = round_trip_sedml_with_model(
        "cellml_2.cellml",
        """      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="1"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;y&apos;]" newValue="2"/>
        <removeXML target="/cellml:model/cellml:component[@name=&apos;other&apos;]"/>
      </listOfChanges>
""",
    )
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    model = document.model(0)
    change = model.change(0)

    change.variable_name = "w"
    change.new_value = "3"

    model.remove_change(model.change(1))
    model.add_change(loc.SedChangeAttribute("main", "z", "4"))

    assert document.serialise(utils.RESOURCE_LOCATION) == round_trip_sedml_with_model(
        "cellml_2.cellml",
        """      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;w&apos;]" newValue="3"/>
        <removeXML target="/cellml:model/cellml:component[@name=&apos;other&apos;]"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;z&apos;]" newValue="4"/>
      </listOfChanges>
""",
    )

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_reordered_model_changes():
    # Check that the order of our changes is kept, with a change that we don't support being kept where it is.

    sedml = round_trip_sedml_with_model(
        "cellml_2.cellml",
        """      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="1"/>
        <removeXML target="/cellml:model/cellml:component[@name=&apos;other&apos;]"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="2"/>
      </listOfChanges>
""",
    )
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    model = document.model(0)
    change1 = model.change(0)
    change2 = model.change(1)

    assert model.remove_all_changes()
    assert model.add_change(change2)
    assert model.add_change(loc.SedChangeAttribute("main", "x", "3"))
    assert model.add_change(change1)

    assert document.serialise(utils.RESOURCE_LOCATION) == round_trip_sedml_with_model(
        "cellml_2.cellml",
        """      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="2"/>
        <removeXML target="/cellml:model/cellml:component[@name=&apos;other&apos;]"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="3"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="1"/>
      </listOfChanges>
""",
    )

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_model_source():
    # Check that a model source that still refers to the model, when resolved against the base path, is serialised as is
    # and that it is otherwise serialised relative to the base path.

    sedml = round_trip_sedml_with_model("./cellml_2.cellml", "")
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml
    assert document.serialise(
        utils.resource_path("api")
    ) == round_trip_sedml_with_model("../cellml_2.cellml", "")

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_model_source_and_empty_base_path():
    # Check that, without a base path, a relative model source is serialised as an absolute one, even if the model is in
    # the current working directory.

    directory = os.getcwd()
    model_file = loc.File(directory + "/cellml_2.cellml", False)

    model_file.contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )

    file = loc.File(directory + "/my_round_trip.sedml", False)

    file.contents = utils.text_to_list(
        round_trip_sedml_with_model("cellml_2.cellml", "")
    )

    document = loc.SedDocument(file)

    if platform.system() == "Windows":
        assert document.serialise("") == round_trip_sedml_with_model(
            "file:///" + utils.forward_slash_path(model_file.path), ""
        )
    else:
        assert document.serialise("") == round_trip_sedml_with_model(
            "file://" + model_file.path, ""
        )

    loc.FileManager.instance().unmanage(file)
    loc.FileManager.instance().unmanage(model_file)


def test_round_trip_with_remote_model_source():
    # Check that a model source that still refers to a remote model, when resolved against the base path, is serialised
    # as is and that it is otherwise serialised as the URL of the model (e.g. when it gets resolved to a local file).

    cellml_file = loc.File("https://example.com/cellml_2.cellml", False)

    cellml_file.contents = utils.text_to_list(
        utils.text_file_contents(utils.resource_path("cellml_2.cellml"))
    )

    sedml = round_trip_sedml(4)
    file = loc.File("https://example.com/my_round_trip.sedml", False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise("https://example.com/") == sedml
    assert document.serialise(utils.RESOURCE_LOCATION) == round_trip_sedml_with_model(
        "https://example.com/cellml_2.cellml", ""
    )

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_data_description_source():
    # Check that the source of a data description that still refers to the same file, when resolved against the base
    # path, is serialised as is and that it is otherwise serialised relative to the base path.

    LIST_OF_MODELS = "  <listOfModels>\n"
    LIST_OF_DATA_DESCRIPTIONS = """  <listOfDataDescriptions>
    <dataDescription id="dataDescription1" source="./data.csv"/>
    <dataDescription id="dataDescription2" source="https://example.com/data.csv"/>
    <dataDescription id="dataDescription3" source="urn:some:data"/>
    <dataDescription id="dataDescription4"/>
  </listOfDataDescriptions>
"""

    sedml = round_trip_sedml(4).replace(
        LIST_OF_MODELS, LIST_OF_DATA_DESCRIPTIONS + LIST_OF_MODELS
    )
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    sedml = sedml.replace("./data.csv", "../data.csv")
    sedml = sedml.replace('"cellml_2.cellml"', '"../cellml_2.cellml"')

    assert document.serialise(utils.resource_path("api")) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_element_namespaces():
    # Check that the namespaces that are declared on an element other than the root element are serialised, including
    # when a prefix is bound to different namespaces, and that this is still the case when a simulation is modified and
    # a model is removed.

    ROOT_NAMESPACE = ' xmlns:cellml="http://www.cellml.org/cellml/2.0#"'
    MODEL_END = "    </model>\n"
    CHANGES_AND_MODEL_END = """      <listOfChanges>
        <changeAttribute xmlns:cellml="http://www.cellml.org/cellml/2.0#" id="change" target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;sigma&apos;]/@initial_value" newValue="123"/>
      </listOfChanges>
    </model>
"""
    VARIABLE = """        <variable id="variable" target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;t&apos;]" taskReference="task"/>
"""
    VARIABLES = """        <variable xmlns:cellml="http://www.cellml.org/cellml/2.0#" xmlns:other="https://example.com/?a=1&amp;b=2" id="variable" target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;t&apos;]" taskReference="task"/>
        <variable xmlns:cellml="http://www.cellml.org/cellml/1.1#" id="variable2" metaid="metaVariable2" target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" taskReference="task"/>
"""

    sedml = round_trip_sedml(4).replace(ROOT_NAMESPACE, "")

    sedml = sedml.replace(MODEL_END, CHANGES_AND_MODEL_END)
    sedml = sedml.replace(VARIABLE, VARIABLES)

    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    document.simulation(0).output_end_time = 100.0

    assert document.remove_model(document.model(0))

    sedml = sedml.replace('outputEndTime="50"', 'outputEndTime="100"')

    list_of_models_pos = sedml.find("  <listOfModels>")

    sedml = sedml[:list_of_models_pos] + sedml[sedml.find("  <listOfSimulations>") :]

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_modified_ids():
    # Check that modified ids, including swapped ones, are serialised along with the references to them.

    sedml = round_trip_sedml(4)
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    model = document.model(0)
    simulation = document.simulation(0)

    model.id = "temporary"
    simulation.id = "model"
    model.id = "simulation"
    document.task(0).id = "myTask"

    sedml = sedml.replace('model id="model"', 'model id="simulation"')
    sedml = sedml.replace(
        'uniformTimeCourse id="simulation"', 'uniformTimeCourse id="model"'
    )
    sedml = sedml.replace(
        'task id="task" modelReference="model" simulationReference="simulation"',
        'task id="myTask" modelReference="simulation" simulationReference="model"',
    )
    sedml = sedml.replace('taskReference="task"', 'taskReference="myTask"')

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_derived_model():
    # Check that the source of a model that is derived from another model is serialised as is, whatever the base path,
    # and that it still refers to that other model if the id of that other model gets modified.

    MODEL_END = "    </model>\n"

    sedml = round_trip_sedml(4).replace(
        MODEL_END,
        MODEL_END
        + """    <model id="derivedModel" language="urn:sedml:language:cellml" source="#model"/>
    <model id="modelWithNoSource" language="urn:sedml:language:cellml"/>
""",
    )
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml
    assert document.serialise(utils.resource_path("api")) == sedml.replace(
        '"cellml_2.cellml"', '"../cellml_2.cellml"'
    )

    document.model(0).id = "myModel"

    sedml = sedml.replace('"model"', '"myModel"')
    sedml = sedml.replace('"#model"', '"#myModel"')

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_derived_model_using_bare_id():
    # Check that the source of a model that is derived from another model using the bare id of that other model (i.e.
    # "model" rather than "#model"), as is the case in SED-ML L1V1 to L1V3, is serialised as is, whatever the base path,
    # and that it still refers to that other model if the id of that other model gets modified. On the other hand, a
    # source that is the id of its own model or that is not the id of a model is a file name.

    MODEL_END = "    </model>\n"

    for version in range(1, 4):
        sedml = round_trip_sedml(version).replace(
            MODEL_END,
            MODEL_END
            + """    <model id="derivedModel" language="urn:sedml:language:cellml" source="model"/>
    <model id="otherModel" language="urn:sedml:language:cellml" source="otherModel"/>
    <model id="yetAnotherModel" language="urn:sedml:language:cellml" source="unknownModel"/>
""",
        )
        file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

        file.contents = utils.text_to_list(sedml)

        document = loc.SedDocument(file)
        api_sedml = sedml.replace('"cellml_2.cellml"', '"../cellml_2.cellml"')

        api_sedml = api_sedml.replace('source="otherModel"', 'source="../otherModel"')
        api_sedml = api_sedml.replace('"unknownModel"', '"../unknownModel"')

        assert document.serialise(utils.RESOURCE_LOCATION) == sedml
        assert document.serialise(utils.resource_path("api")) == api_sedml

        document.model(0).id = "myModel"
        document.model(2).id = "myOtherModel"

        sedml = sedml.replace('"model"', '"myModel"')
        sedml = sedml.replace('id="otherModel"', 'id="myOtherModel"')

        assert document.serialise(utils.RESOURCE_LOCATION) == sedml

        loc.FileManager.instance().unmanage(file)


def test_round_trip_with_invalid_id():
    # Check that an invalid id, which we couldn't use, is serialised as is unless it gets modified.

    sedml = round_trip_sedml(4).replace('"model"', '"my model"')
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    document.model(0).id = "myModel"

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml.replace(
        '"my model"', '"myModel"'
    )

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_added_objects():
    # Check that added models, simulations, and tasks are serialised.

    sedml = round_trip_sedml(4)
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    model = loc.SedModel(document, document.model(0).file)
    uniform_time_course = loc.SedUniformTimeCourse(document)

    model.add_change(loc.SedChangeAttribute("main", "x", "1"))

    uniform_time_course.ode_solver = loc.SolverForwardEuler()

    document.add_model(model)
    document.add_simulation(uniform_time_course)
    document.add_simulation(loc.SedOneStep(document))
    document.add_simulation(loc.SedSteadyState(document))
    document.add_simulation(loc.SedAnalysis(document))
    document.add_task(loc.SedTask(document, model, uniform_time_course))

    sedml = sedml.replace(
        "    </model>\n  </listOfModels>",
        """    </model>
    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml">
      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="1"/>
      </listOfChanges>
    </model>
  </listOfModels>""",
    )
    sedml = sedml.replace(
        "    </uniformTimeCourse>\n  </listOfSimulations>",
        """    </uniformTimeCourse>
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
  </listOfSimulations>""",
    )
    sedml = sedml.replace(
        'simulationReference="simulation"/>\n  </listOfTasks>',
        """simulationReference="simulation"/>
    <task id="task2" modelReference="model1" simulationReference="simulation1"/>
  </listOfTasks>""",
    )

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_reordered_objects():
    # Check that the order of our models, simulations, and tasks is kept, including when a simulation needs an
    # nlaAlgorithm element.

    LIST_OF_MODELS = "  <listOfModels>\n"
    LIST_OF_SIMULATIONS = "  <listOfSimulations>\n"
    LIST_OF_TASKS = "  <listOfTasks>\n"
    ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n'
    MAXIMUM_NUMBER_OF_ITERATIONS = 123

    sedml = round_trip_sedml(4)
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    model = document.model(0)
    simulation = document.simulation(0)
    task = document.task(0)
    new_model = loc.SedModel(document, model.file)
    new_simulation = loc.SedSteadyState(document)
    kinsol = loc.SolverKinsol()

    kinsol.maximum_number_of_iterations = MAXIMUM_NUMBER_OF_ITERATIONS

    simulation.nla_solver = kinsol

    assert document.add_model(new_model)
    assert document.remove_model(model)
    assert document.add_model(model)
    assert document.add_simulation(new_simulation)
    assert document.remove_simulation(simulation)
    assert document.add_simulation(simulation)
    assert document.add_task(loc.SedTask(document, new_model, new_simulation))
    assert document.remove_task(task)
    assert document.add_task(task)

    sedml = sedml.replace(
        LIST_OF_MODELS,
        LIST_OF_MODELS
        + '    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n',
    )
    sedml = sedml.replace(
        LIST_OF_SIMULATIONS,
        LIST_OF_SIMULATIONS + '    <steadyState id="simulation1"/>\n',
    )
    sedml = sedml.replace(
        ALGORITHM, ALGORITHM + nla_algorithm(MAXIMUM_NUMBER_OF_ITERATIONS)
    )
    sedml = sedml.replace(
        LIST_OF_TASKS,
        LIST_OF_TASKS
        + '    <task id="task2" modelReference="model1" simulationReference="simulation1"/>\n',
    )

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_removed_objects():
    # Check that removed models, simulations, and tasks are not serialised anymore, but that the libSEDML objects that
    # reference them are kept as is.

    sedml = round_trip_sedml(4)
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.remove_task(document.task(0))
    assert document.remove_simulation(document.simulation(0))
    assert document.remove_model(document.model(0))

    sedml = sedml.replace(
        """  <listOfModels>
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
""",
        "",
    )

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_modified_task():
    # Check that the model and simulation references of a modified task are serialised.

    sedml = round_trip_sedml(4)
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    task = document.task(0)
    model = loc.SedModel(document, document.model(0).file)

    document.add_model(model)

    task.model = model
    task.simulation = None

    sedml = sedml.replace(
        "    </model>\n  </listOfModels>",
        """    </model>
    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
  </listOfModels>""",
    )
    sedml = sedml.replace(
        '<task id="task" modelReference="model" simulationReference="simulation"/>',
        '<task id="task" modelReference="model1"/>',
    )

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_implicit_task():
    # Check that the task that we create when there is no task to populate it from is only serialised once it has been
    # modified and not anymore once it has been removed.

    sedml = round_trip_sedml(4).replace(
        """  <listOfTasks>
    <task id="task" modelReference="model" simulationReference="simulation"/>
  </listOfTasks>
""",
        "",
    )
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    task = document.task(0)

    task.id = "myTask"

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml.replace(
        "  <listOfDataGenerators>",
        """  <listOfTasks>
    <task id="myTask" modelReference="model" simulationReference="simulation"/>
  </listOfTasks>
  <listOfDataGenerators>""",
    )

    assert document.remove_task(task)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_modified_implicit_task():
    # Check that the task that we create when there is no task to populate it from is serialised once its model or its
    # simulation has been modified.

    sedml = round_trip_sedml(4).replace(
        """  <listOfTasks>
    <task id="task" modelReference="model" simulationReference="simulation"/>
  </listOfTasks>
""",
        "",
    )
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    task = document.task(0)

    task.simulation = None

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml.replace(
        "  <listOfDataGenerators>",
        """  <listOfTasks>
    <task id="task1" modelReference="model"/>
  </listOfTasks>
  <listOfDataGenerators>""",
    )

    task.model = None
    task.simulation = document.simulation(0)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml.replace(
        "  <listOfDataGenerators>",
        """  <listOfTasks>
    <task id="task1" simulationReference="simulation"/>
  </listOfTasks>
  <listOfDataGenerators>""",
    )

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_implicit_task_and_added_objects():
    # Check that the task that we create when there is no task to populate it from is also serialised once a model, a
    # simulation, or a task has been added to the document and not anymore once it has been removed.

    MODELS_END = "  </listOfModels>\n"
    NEW_MODEL = '    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n'
    SIMULATIONS_END = "  </listOfSimulations>\n"
    NEW_SIMULATION = '    <steadyState id="simulation1"/>\n'
    TASKS_START = "  <listOfTasks>\n"
    TASKS_END = "  </listOfTasks>\n"
    IMPLICIT_TASK = '    <task id="task1" modelReference="model" simulationReference="simulation"/>\n'
    NEW_TASK = '    <task id="task2" modelReference="model" simulationReference="simulation1"/>\n'

    sedml = round_trip_sedml(4).replace(
        """  <listOfTasks>
    <task id="task" modelReference="model" simulationReference="simulation"/>
  </listOfTasks>
""",
        "",
    )
    sedml_with_task = sedml.replace(
        SIMULATIONS_END, SIMULATIONS_END + TASKS_START + IMPLICIT_TASK + TASKS_END
    )
    sedml_with_simulation = sedml_with_task.replace(
        SIMULATIONS_END, NEW_SIMULATION + SIMULATIONS_END
    )
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    model = loc.SedModel(document, document.model(0).file)

    assert document.add_model(model)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml_with_task.replace(
        MODELS_END, NEW_MODEL + MODELS_END
    )

    assert document.remove_model(model)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    simulation = loc.SedSteadyState(document)

    assert document.add_simulation(simulation)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml_with_simulation

    task = loc.SedTask(document, document.model(0), simulation)

    assert document.add_task(task)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml_with_simulation.replace(
        TASKS_END, NEW_TASK + TASKS_END
    )

    assert document.remove_simulation(simulation)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml_with_task.replace(
        TASKS_END, NEW_TASK + TASKS_END
    )

    assert document.remove_task(task)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_task_referencing_removed_objects():
    # Check that a task references a model or a simulation that is not in the document anymore using the id of the
    # libSEDML object to which it was linked, if any, or using its own id, otherwise.

    sedml = round_trip_sedml(4)
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    task = document.task(0)
    model = loc.SedModel(document, document.model(0).file)

    document.add_model(model)

    task.model = model

    assert document.remove_model(model)
    assert document.remove_simulation(document.simulation(0))

    sedml = sedml.replace(
        """  <listOfSimulations>
    <uniformTimeCourse id="simulation" initialTime="0" outputStartTime="0" outputEndTime="50" numberOfSteps="50000">
      <algorithm kisaoID="KISAO:0000019"/>
    </uniformTimeCourse>
  </listOfSimulations>
""",
        "",
    )
    sedml = sedml.replace(
        '<task id="task" modelReference="model" simulationReference="simulation"/>',
        '<task id="task" modelReference="model1" simulationReference="simulation"/>',
    )

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_several_tasks():
    # Check that our task is linked to the task that references our model and simulation, even if it is not the first
    # task, and that only that task is not serialised anymore once our task has been removed.

    TASK = '    <task id="task" modelReference="model" simulationReference="simulation"/>\n'
    OTHER_TASK = '    <task id="otherTask" modelReference="otherModel" simulationReference="simulation"/>\n'

    sedml = round_trip_sedml(4).replace(TASK, OTHER_TASK + TASK)
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    assert document.remove_task(document.task(0))

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml.replace(TASK, "")

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_unmodelled_ids():
    # Check that the id of an element that we don't model (e.g. an ignored model, a task, a data generator, or an
    # output) is not given to an added object, be it by us or by the user.

    MODEL_END = "    </model>\n"
    IGNORED_MODEL = '    <model id="model1" language="urn:sedml:language:cellml" source="urn:miriam:biomodels.db:BIOMD0000000012"/>\n'
    NEW_MODEL = '    <model id="model2" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n'
    TASK = '    <task id="task" modelReference="model" simulationReference="simulation"/>\n'
    OTHER_TASK = '    <task id="task1" modelReference="otherModel" simulationReference="simulation"/>\n'
    NEW_TASK = '    <task id="task2" modelReference="model2" simulationReference="simulation"/>\n'

    sedml = round_trip_sedml(4).replace(MODEL_END, MODEL_END + IGNORED_MODEL)

    sedml = sedml.replace(TASK, TASK + OTHER_TASK)

    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    model = loc.SedModel(document, document.model(0).file)
    task = loc.SedTask(document, model, document.simulation(0))

    assert model.id == "model2"
    assert task.id == "task2"

    for id in [
        "model1",
        "task",
        "task1",
        "dataGenerator",
        "variable",
        "report",
        "dataSet",
    ]:
        assert model.is_duplicate_id(id)

        with pytest.raises(ValueError, match=r"^The id is already used\.$"):
            model.id = id

        assert model.id == "model2"

    assert document.add_model(model)
    assert document.add_task(task)

    sedml = sedml.replace(IGNORED_MODEL, IGNORED_MODEL + NEW_MODEL)
    sedml = sedml.replace(OTHER_TASK, OTHER_TASK + NEW_TASK)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_implicit_task_and_unmodelled_id():
    # Check that the task that we create when there is no task to populate it from is not given the id of a task that we
    # don't model.

    TASK = '    <task id="task" modelReference="model" simulationReference="simulation"/>\n'
    OTHER_TASK = '    <task id="task1" modelReference="otherModel" simulationReference="simulation"/>\n'
    NEW_TASK = '    <task id="task2" modelReference="model"/>\n'

    sedml = round_trip_sedml(4).replace(TASK, OTHER_TASK)
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    task = document.task(0)

    assert task.id == "task2"
    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    task.simulation = None

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml.replace(
        OTHER_TASK, OTHER_TASK + NEW_TASK
    )

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_linked_task_id():
    # Check that the id of the task to which our task is linked can only be given to our task, even though our task has
    # another id.

    sedml = round_trip_sedml(4)
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    task = document.task(0)
    other_task = loc.SedTask(document, document.model(0), document.simulation(0))

    assert task.id == "task1"
    assert other_task.is_duplicate_id("task")

    with pytest.raises(ValueError, match=r"^The id is already used\.$"):
        other_task.id = "task"

    assert not task.is_duplicate_id("task")

    task.id = "task"

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_duplicate_ids():
    # Check that a duplicate id, which we couldn't use, cannot be given to another object for as long as it is
    # serialised as is, i.e. until the object to which it belongs is given another id.

    MODEL_END = "    </model>\n"
    DUPLICATE_MODEL = '    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n'
    SIMULATION_END = "    </uniformTimeCourse>\n"
    DUPLICATE_SIMULATION = '    <steadyState id="simulation"/>\n'

    sedml = round_trip_sedml(4).replace(MODEL_END, MODEL_END + DUPLICATE_MODEL)

    sedml = sedml.replace(SIMULATION_END, SIMULATION_END + DUPLICATE_SIMULATION)

    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    model = loc.SedModel(document, document.model(0).file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    document.model(0).id = "myModel"
    document.simulation(0).id = "mySimulation"

    for id in ["model", "simulation"]:
        assert model.is_duplicate_id(id)

        with pytest.raises(ValueError, match=r"^The id is already used\.$"):
            model.id = id

    document.model(1).id = "otherModel"
    document.simulation(1).id = "otherSimulation"

    for id in ["model", "simulation"]:
        assert not model.is_duplicate_id(id)

        model.id = id

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_renamed_duplicate_ids():
    # Check that renaming an object that has a duplicate id only renames the references to that id if that object is the
    # first one, of its type, to have that id.

    MODEL_END = "    </model>\n"
    DUPLICATE_MODEL = """    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
    <model id="derivedModel" language="urn:sedml:language:cellml" source="#model"/>
"""
    SIMULATION_END = "    </uniformTimeCourse>\n"
    DUPLICATE_SIMULATION = '    <steadyState id="simulation"/>\n'

    sedml = round_trip_sedml(4).replace(MODEL_END, MODEL_END + DUPLICATE_MODEL)

    sedml = sedml.replace(SIMULATION_END, SIMULATION_END + DUPLICATE_SIMULATION)

    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    document.model(1).id = "otherModel"
    document.simulation(1).id = "otherSimulation"

    sedml = sedml.replace(
        'id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>',
        'id="otherModel" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>',
    )
    sedml = sedml.replace(
        'steadyState id="simulation"', 'steadyState id="otherSimulation"'
    )

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    document.model(0).id = "myModel"
    document.simulation(0).id = "mySimulation"

    sedml = sedml.replace('"model"', '"myModel"')
    sedml = sedml.replace('"#model"', '"#myModel"')
    sedml = sedml.replace('"simulation"', '"mySimulation"')

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_renamed_duplicate_ids_of_different_types():
    # Check that renaming an object that has the same id as an object of another type only renames the references to an
    # object of its type.

    MODEL_END = "    </model>\n"
    OTHER_MODEL = '    <model id="otherModel" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n'

    sedml = round_trip_sedml(4).replace(MODEL_END, MODEL_END + OTHER_MODEL)

    sedml = sedml.replace('"simulation"', '"model"')
    sedml = sedml.replace('variable id="variable"', 'variable id="model"')
    sedml = sedml.replace("<ci> variable </ci>", "<ci> model </ci>")

    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    document.simulation(0).id = "mySimulation"

    sedml = sedml.replace(
        'uniformTimeCourse id="model"', 'uniformTimeCourse id="mySimulation"'
    )
    sedml = sedml.replace(
        'simulationReference="model"', 'simulationReference="mySimulation"'
    )

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    document.model(0).id = "myModel"

    sedml = sedml.replace('<model id="model"', '<model id="myModel"')
    sedml = sedml.replace('modelReference="model"', 'modelReference="myModel"')

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_renamed_missing_id():
    # Check that giving an id to an object that has none doesn't rename any reference, be it a missing one or not.

    sedml = round_trip_sedml(4).replace('<model id="model"', "<model")
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    document.model(0).id = "myModel"

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml.replace(
        "<model", '<model id="myModel"'
    )

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_task_referencing_unusable_ids():
    # Check that a model or a simulation that has a missing or an invalid id is given one when a new task references it,
    # but that it is otherwise serialised as is.

    TASK = '    <task id="task" modelReference="model" simulationReference="simulation"/>\n'
    IMPLICIT_TASK = '    <task id="task1" modelReference="model1" simulationReference="simulation1"/>\n'
    NEW_TASK = '    <task id="myTask" modelReference="model1" simulationReference="simulation1"/>\n'

    for id in ["", ' id="my id"']:
        sedml = round_trip_sedml(4).replace('<model id="model"', "<model" + id)

        sedml = sedml.replace(
            '<uniformTimeCourse id="simulation"', "<uniformTimeCourse" + id
        )

        file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

        file.contents = utils.text_to_list(sedml)

        document = loc.SedDocument(file)
        task = loc.SedTask(document, document.model(0), document.simulation(0))

        assert document.serialise(utils.RESOURCE_LOCATION) == sedml

        assert document.add_task(task)
        task.id = "myTask"

        sedml = sedml.replace(
            "<model" + id + " language", '<model id="model1" language'
        )
        sedml = sedml.replace(
            "<uniformTimeCourse" + id + " initialTime",
            '<uniformTimeCourse id="simulation1" initialTime',
        )
        sedml = sedml.replace(TASK, TASK + IMPLICIT_TASK + NEW_TASK)

        assert document.serialise(utils.RESOURCE_LOCATION) == sedml

        loc.FileManager.instance().unmanage(file)


def test_round_trip_with_task_referencing_missing_ids_and_unmodelled_ids():
    # Check that a model or a simulation that has no id is not given the id of another element (e.g. a task, a data
    # generator, or an output), so that its id is unique once a new task references it.

    TASK = '    <task id="model1" modelReference="model" simulationReference="simulation"/>\n'
    IMPLICIT_TASK = '    <task id="task1" modelReference="model3" simulationReference="simulation2"/>\n'
    NEW_TASK = '    <task id="myTask" modelReference="model3" simulationReference="simulation2"/>\n'

    sedml = round_trip_sedml(4).replace('<model id="model"', "<model")

    sedml = sedml.replace('<uniformTimeCourse id="simulation"', "<uniformTimeCourse")
    sedml = sedml.replace('"task"', '"model1"')
    sedml = sedml.replace('"dataGenerator"', '"model2"')
    sedml = sedml.replace('"report"', '"simulation1"')

    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    task = loc.SedTask(document, document.model(0), document.simulation(0))

    assert document.model(0).id == "model3"
    assert document.simulation(0).id == "simulation2"
    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    assert document.add_task(task)
    task.id = "myTask"

    sedml = sedml.replace("<model language", '<model id="model3" language')
    sedml = sedml.replace(
        "<uniformTimeCourse initialTime",
        '<uniformTimeCourse id="simulation2" initialTime',
    )
    sedml = sedml.replace(TASK, TASK + IMPLICIT_TASK + NEW_TASK)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_linked_task_id_that_we_would_give():
    # Check that our task has the id of the task to which it is linked, if that id is the one that we would give it.

    sedml = round_trip_sedml(4).replace('"task"', '"task1"')
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.task(0).id == "task1"
    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_task_referencing_duplicate_ids():
    # Check that a model or a simulation that has a duplicate id is given a unique one when a new task references an
    # object that has that id, so that the task references the correct object, whatever the order of the objects.

    LIST_OF_MODELS = "  <listOfModels>\n"
    MODEL = """    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml">
      <notes>
        <p xmlns="http://www.w3.org/1999/xhtml">Some model notes.</p>
      </notes>
    </model>
"""
    DUPLICATE_MODEL = '    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n'
    RENAMED_DUPLICATE_MODEL = '    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n'
    SIMULATION_END = "    </uniformTimeCourse>\n"
    DUPLICATE_SIMULATION = '    <steadyState id="simulation"/>\n'
    RENAMED_DUPLICATE_SIMULATION = '    <steadyState id="simulation1"/>\n'
    OTHER_SIMULATION = '    <steadyState id="otherSimulation"/>\n'
    TASK = '    <task id="task" modelReference="model" simulationReference="simulation"/>\n'
    NEW_TASK = '    <task id="task1" modelReference="model" simulationReference="simulation"/>\n'
    OTHER_NEW_TASK = '    <task id="task2" modelReference="model1" simulationReference="simulation1"/>\n'

    original_sedml = round_trip_sedml(4).replace(MODEL, MODEL + DUPLICATE_MODEL)

    original_sedml = original_sedml.replace(
        SIMULATION_END, SIMULATION_END + DUPLICATE_SIMULATION + OTHER_SIMULATION
    )

    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(original_sedml)

    document = loc.SedDocument(file)
    model = document.model(0)
    task = loc.SedTask(document, model, document.simulation(0))
    other_task = loc.SedTask(document, document.model(1), document.simulation(1))

    assert document.serialise(utils.RESOURCE_LOCATION) == original_sedml

    assert document.add_task(task)

    sedml = original_sedml.replace(DUPLICATE_MODEL, RENAMED_DUPLICATE_MODEL)

    sedml = sedml.replace(DUPLICATE_SIMULATION, RENAMED_DUPLICATE_SIMULATION)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml.replace(
        TASK, TASK + NEW_TASK
    )

    assert document.remove_task(task)
    assert document.add_task(other_task)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml.replace(
        TASK, TASK + OTHER_NEW_TASK
    )

    assert document.remove_model(model)
    assert document.add_model(model)
    assert document.add_task(task)

    sedml = sedml.replace(RENAMED_DUPLICATE_MODEL, "")
    sedml = sedml.replace(LIST_OF_MODELS, LIST_OF_MODELS + RENAMED_DUPLICATE_MODEL)

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml.replace(
        TASK, TASK + OTHER_NEW_TASK + NEW_TASK
    )

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_reordered_duplicate_ids():
    # Check that the existing references to a duplicate id still refer to the same object, i.e. the first one that has
    # that id, once the objects have been reordered or that first object has been removed.

    MODEL = """    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml">
      <notes>
        <p xmlns="http://www.w3.org/1999/xhtml">Some model notes.</p>
      </notes>
    </model>
"""
    DUPLICATE_MODEL = '    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n'
    RENAMED_DUPLICATE_MODEL = '    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n'
    SIMULATION = """    <uniformTimeCourse id="simulation" initialTime="0" outputStartTime="0" outputEndTime="50" numberOfSteps="50000">
      <algorithm kisaoID="KISAO:0000019"/>
    </uniformTimeCourse>
"""
    DUPLICATE_SIMULATION = '    <steadyState id="simulation"/>\n'
    RENAMED_DUPLICATE_SIMULATION = '    <steadyState id="simulation1"/>\n'

    original_sedml = round_trip_sedml(4).replace(MODEL, MODEL + DUPLICATE_MODEL)

    original_sedml = original_sedml.replace(
        SIMULATION, SIMULATION + DUPLICATE_SIMULATION
    )

    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(original_sedml)

    document = loc.SedDocument(file)
    model = document.model(0)
    simulation = document.simulation(0)

    assert document.serialise(utils.RESOURCE_LOCATION) == original_sedml

    assert document.remove_model(model)
    assert document.add_model(model)
    assert document.remove_simulation(simulation)
    assert document.add_simulation(simulation)

    sedml = original_sedml.replace(
        MODEL + DUPLICATE_MODEL, RENAMED_DUPLICATE_MODEL + MODEL
    )

    sedml = sedml.replace(
        SIMULATION + DUPLICATE_SIMULATION, RENAMED_DUPLICATE_SIMULATION + SIMULATION
    )

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    assert document.remove_model(model)
    assert document.remove_simulation(simulation)

    sedml = sedml.replace(MODEL, "")
    sedml = sedml.replace(SIMULATION, "")

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)

    # Check that this is also the case when the duplicate id is not a valid SED-ML identifier, in which case it is the
    # first object that is given a unique id.

    original_sedml = original_sedml.replace('"model"', '"my model"')
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(original_sedml)

    document = loc.SedDocument(file)
    model = document.model(0)

    assert document.remove_model(model)
    assert document.add_model(model)

    sedml = original_sedml.replace(
        (MODEL + DUPLICATE_MODEL).replace('"model"', '"my model"'),
        DUPLICATE_MODEL.replace('"model"', '"my model"')
        + MODEL.replace('"model"', '"model1"'),
    )
    sedml = sedml.replace('modelReference="my model"', 'modelReference="model1"')

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    loc.FileManager.instance().unmanage(file)


def test_omex_file_with_sedml_master_file():
    # Check that the source of a model in an OMEX file is, by default, serialised relative to the master file of that
    # OMEX file, which is here in a folder of its own.

    SEDML = """<?xml version="1.0" encoding="UTF-8"?>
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
"""

    file = loc.File(utils.resource_path("api/sed/serialise/master_file_in_folder.omex"))
    document = loc.SedDocument(file)

    assert not document.has_issues
    assert document.serialise() == SEDML

    assert document.add_model(loc.SedModel(document, file.child_file(1)))

    sedml = SEDML.replace(
        'source="../models/model.cellml"/>',
        """source="../models/model.cellml"/>
    <model id="model1" language="urn:sedml:language:cellml" source="../models/model.cellml"/>""",
    )

    assert document.serialise() == sedml

    # Check that a given base path is still used.

    assert document.serialise(
        utils.resource_path("api/sed/serialise")
    ) == sedml.replace(
        "../models/model.cellml",
        "master_file_in_folder.omex.contents/models/model.cellml",
    )


def test_omex_file_with_cellml_master_file():
    # Check that the source of a model in an OMEX file is, by default, serialised relative to the master file of that
    # OMEX file, even when that master file is a CellML file.

    file = loc.File(utils.resource_path("api/sed/cellml_file_as_master_file.omex"))
    document = loc.SedDocument(file)

    assert document.serialise() == cvode_expected_serialisation("cellml_2.cellml")


def test_omex_file_with_external_model():
    # Check that the source of a model that is not located within the OMEX file from which a document was created is, by
    # default, absolute, so that it is still valid once the OMEX file has been saved somewhere else.

    external_file = loc.File(utils.resource_path("cellml_2.cellml"))

    if platform.system() == "Windows":
        external_source = "file:///" + utils.forward_slash_path(external_file.path)
    else:
        external_source = "file://" + external_file.path

    file = loc.File(utils.resource_path("api/sed/serialise/master_file_in_folder.omex"))
    document = loc.SedDocument(file)
    sedml = document.serialise()

    assert document.add_model(loc.SedModel(document, external_file))

    sedml = sedml.replace(
        'source="../models/model.cellml"/>',
        """source="../models/model.cellml"/>
    <model id="model1" language="urn:sedml:language:cellml" source=\""""
        + external_source
        + '"/>',
    )

    assert document.serialise() == sedml

    # Check that a given base path is still used.

    sedml = sedml.replace(
        "../models/model.cellml",
        "api/sed/serialise/master_file_in_folder.omex.contents/models/model.cellml",
    )
    sedml = sedml.replace(external_source, "cellml_2.cellml")

    assert document.serialise(utils.RESOURCE_LOCATION) == sedml

    # Check that the external model can still be found once the OMEX file has been saved somewhere else.

    saved_file = loc.File(utils.resource_path("some/other/folder/saved.omex"), False)

    saved_file.contents = file.omex_contents(document)

    saved_document = loc.SedDocument(saved_file)

    assert not saved_document.has_issues
    assert saved_document.model_count == 2
    assert saved_document.model(1).file == external_file

    # Check that this is also the case when the master file of the OMEX file is a CellML file.

    file = loc.File(utils.resource_path("api/sed/cellml_file_as_master_file.omex"))
    document = loc.SedDocument(file)

    assert document.remove_model(document.model(0))
    assert document.add_model(loc.SedModel(document, external_file))

    saved_file.contents = file.omex_contents(document)

    saved_document = loc.SedDocument(saved_file)

    assert not saved_document.has_issues
    assert saved_document.model_count == 1
    assert saved_document.model(0).file == external_file
