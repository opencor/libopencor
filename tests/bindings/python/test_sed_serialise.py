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
    return round_trip_sedml(4).replace(
        '      <algorithm kisaoID="KISAO:0000019"/>\n', algorithm
    )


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
    return (
        round_trip_sedml(4)
        .replace('source="cellml_2.cellml"', f'source="{source}"')
        .replace(
            "      </notes>\n    </model>",
            "      </notes>\n" + list_of_changes + "    </model>",
        )
    )


def test_local_cellml_file_with_base_path():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)

    assert document.serialise(utils.ResourceLocation) == cvode_expected_serialisation(
        "cellml_2.cellml"
    )


def test_local_cellml_file_without_base_path():
    file_path = utils.resource_path("cellml_2.cellml")
    file = loc.File(file_path)

    file.contents = utils.text_to_list(utils.text_file_contents(file_path))

    document = loc.SedDocument(file)

    if platform.system() == "Windows":
        expected_url = "file:///" + utils.forward_slash_path(file_path)
    else:
        expected_url = f"file://{file_path}"

    assert document.serialise() == cvode_expected_serialisation(expected_url)


def test_relative_local_cellml_file_with_base_path():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)

    assert document.serialise(
        utils.ResourceLocation + "/../.."
    ) == cvode_expected_serialisation("tests/res/cellml_2.cellml")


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

    assert document.serialise(utils.ResourceLocation) == cvode_expected_serialisation(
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

    assert document.serialise(utils.ResourceLocation) == cvode_expected_serialisation(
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

    assert document.serialise(utils.ResourceLocation) == cvode_expected_serialisation(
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

    assert document.serialise(utils.ResourceLocation) == cvode_expected_serialisation(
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
    # XML document (e.g., U+0001 and U+FFFF) must be percent-encoded for the SED-ML file to be valid and for the model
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

    assert document.serialise(utils.ResourceLocation) == cvode_expected_serialisation(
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
    # file).

    null_file = loc.File(utils.resource_path("model") + "\0.cellml", False)

    null_file.contents = cellml_contents

    assert loc.SedDocument(null_file).serialise(
        utils.ResourceLocation
    ) == cvode_expected_serialisation("model%00.cellml")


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
    file = loc.File(utils.RemoteFile)
    document = loc.SedDocument(file)

    assert document.serialise(utils.RemoteBasePath) == cvode_expected_serialisation(
        "cellml_2.cellml"
    )


def test_remote_cellml_file_without_base_path():
    file = loc.File(utils.RemoteFile)
    document = loc.SedDocument(file)

    assert document.serialise() == cvode_expected_serialisation(
        "https://raw.githubusercontent.com/opencor/libopencor/master/tests/res/cellml_2.cellml"
    )


def test_relative_remote_cellml_file_with_base_path():
    file = loc.File(utils.RemoteFile)
    document = loc.SedDocument(file)

    assert document.serialise(
        utils.RemoteBasePath + "/../.."
    ) == cvode_expected_serialisation("tests/res/cellml_2.cellml")


def test_dae_model():
    expected_serialisation = """<?xml version="1.0" encoding="UTF-8"?>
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

    assert document.serialise(utils.ResourceLocation) == expected_serialisation


def test_nla_model():
    expected_serialisation = """<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="model1" language="urn:sedml:language:cellml" source="api/sed/nla.cellml"/>
  </listOfModels>
  <listOfSimulations>
    <steadyState id="simulation1">
      <algorithm kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000477" value="Dense"/>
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

    file = loc.File(utils.resource_path("api/sed/nla.cellml"))
    document = loc.SedDocument(file)

    assert document.serialise(utils.ResourceLocation) == expected_serialisation


def test_algebraic_model():
    expected_serialisation = """<?xml version="1.0" encoding="UTF-8"?>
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

    assert document.serialise(utils.ResourceLocation) == expected_serialisation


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
    expected_serialisation = """<?xml version="1.0" encoding="UTF-8"?>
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

    assert document.serialise(utils.ResourceLocation) == expected_serialisation


def test_cvode_solver_with_adams_moulton_integration_method():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.integration_method = loc.SolverCvode.IntegrationMethod.AdamsMoulton

    assert document.serialise(utils.ResourceLocation) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000475": "Adams-Moulton"}
    )


def test_cvode_solver_with_functional_iteration_type():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.iteration_type = loc.SolverCvode.IterationType.Functional

    assert document.serialise(utils.ResourceLocation) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000476": "Functional"}
    )


def test_cvode_solver_with_banded_linear_solver():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Banded

    assert document.serialise(utils.ResourceLocation) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000477": "Banded"}
    )


def test_cvode_solver_with_diagonal_linear_solver():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Diagonal

    assert document.serialise(utils.ResourceLocation) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000477": "Diagonal"}
    )


def test_cvode_solver_with_gmres_linear_solver():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Gmres

    assert document.serialise(utils.ResourceLocation) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000477": "GMRES"}
    )


def test_cvode_solver_with_bicgstab_linear_solver():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Bicgstab

    assert document.serialise(utils.ResourceLocation) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000477": "BiCGStab"}
    )


def test_cvode_solver_with_tfqmr_linear_solver():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Tfqmr

    assert document.serialise(utils.ResourceLocation) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000477": "TFQMR"}
    )


def test_cvode_solver_with_no_preconditioner():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.preconditioner = loc.SolverCvode.Preconditioner.No

    assert document.serialise(utils.ResourceLocation) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000478": "No"}
    )


def test_cvode_solver_with_no_interpolate_solution():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.interpolate_solution = False

    assert document.serialise(utils.ResourceLocation) == cvode_expected_serialisation(
        "cellml_2.cellml", {"KISAO:0000481": "false"}
    )


def test_kinsol_solver_with_banded_linear_solver():
    file = loc.File(utils.resource_path("api/sed/nla.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.nla_solver

    solver.linear_solver = loc.SolverKinsol.LinearSolver.Banded

    assert document.serialise(utils.ResourceLocation) == kinsol_expected_serialisation(
        {"KISAO:0000477": "Banded"}
    )


def test_kinsol_solver_with_gmres_linear_solver():
    file = loc.File(utils.resource_path("api/sed/nla.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.nla_solver

    solver.linear_solver = loc.SolverKinsol.LinearSolver.Gmres

    assert document.serialise(utils.ResourceLocation) == kinsol_expected_serialisation(
        {"KISAO:0000477": "GMRES"}
    )


def test_kinsol_solver_with_bicgstab_linear_solver():
    file = loc.File(utils.resource_path("api/sed/nla.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.nla_solver

    solver.linear_solver = loc.SolverKinsol.LinearSolver.Bicgstab

    assert document.serialise(utils.ResourceLocation) == kinsol_expected_serialisation(
        {"KISAO:0000477": "BiCGStab"}
    )


def test_kinsol_solver_with_tfqmr_linear_solver():
    file = loc.File(utils.resource_path("api/sed/nla.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.nla_solver

    solver.linear_solver = loc.SolverKinsol.LinearSolver.Tfqmr

    assert document.serialise(utils.ResourceLocation) == kinsol_expected_serialisation(
        {"KISAO:0000477": "TFQMR"}
    )


def test_one_step_simulation():
    expected_serialisation = """<?xml version="1.0" encoding="UTF-8"?>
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

    assert document.serialise(utils.ResourceLocation) == expected_serialisation


def test_sedml_file():
    expected_issues = [
        [
            loc.Issue.Type.Warning,
            "SED-ML file: the model 'cellml_2.cellml' could not be found in the file manager. It has been automatically added to it.",
        ],
    ]
    file = loc.File(utils.resource_path("cellml_2.sedml"))
    document = loc.SedDocument(file)

    assert_issues(document, expected_issues)
    assert document.serialise(utils.ResourceLocation) == utils.text_file_contents(
        utils.resource_path("api/sed/serialise/cellml_2.sedml")
    )


def test_sed_simulation():
    expected_issues = [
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

    assert_issues(document, expected_issues)
    assert document.serialise(utils.ResourceLocation) == utils.text_file_contents(
        utils.resource_path("api/sed/serialise/simulations.sedml")
    )


def test_round_trip():
    for version in range(1, 5):
        sedml = round_trip_sedml(version)
        file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

        file.contents = utils.text_to_list(sedml)

        document = loc.SedDocument(file)

        assert document.serialise(utils.ResourceLocation) == sedml

        loc.FileManager.instance().unmanage(file)


def test_round_trip_with_modified_uniform_time_course():
    for version in range(1, 5):
        sedml = round_trip_sedml(version)
        file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

        file.contents = utils.text_to_list(sedml)

        document = loc.SedDocument(file)
        uniform_time_course = document.simulations[0]

        uniform_time_course.initial_time = 1.0
        uniform_time_course.output_start_time = 2.0
        uniform_time_course.output_end_time = 3.45
        uniform_time_course.number_of_steps = 123

        number_of_steps = "numberOfPoints" if version < 4 else "numberOfSteps"
        sedml = sedml.replace(
            f'initialTime="0" outputStartTime="0" outputEndTime="50" {number_of_steps}="50000"',
            f'initialTime="1" outputStartTime="2" outputEndTime="3.45" {number_of_steps}="123"',
        )

        assert document.serialise(utils.ResourceLocation) == sedml

        loc.FileManager.instance().unmanage(file)


def test_round_trip_with_unset_uniform_time_course_attribute():
    sedml = round_trip_sedml(4).replace('initialTime="0" ', "")
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.ResourceLocation) == sedml

    document.simulations[0].output_start_time = math.nan

    sedml = sedml.replace('outputStartTime="0"', 'outputStartTime="NaN"')

    assert document.serialise(utils.ResourceLocation) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_modified_one_step():
    # Note: a one-step simulation is only available from SED-ML L1V2.

    for version in range(2, 5):
        number_of_steps = "numberOfPoints" if version < 4 else "numberOfSteps"
        sedml = (
            round_trip_sedml(version)
            .replace(
                f'<uniformTimeCourse id="simulation" initialTime="0" outputStartTime="0" outputEndTime="50" {number_of_steps}="50000">',
                '<oneStep id="simulation" step="1">',
            )
            .replace("</uniformTimeCourse>", "</oneStep>")
        )
        file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

        file.contents = utils.text_to_list(sedml)

        document = loc.SedDocument(file)

        assert document.serialise(utils.ResourceLocation) == sedml

        document.simulations[0].step = 3.45

        sedml = sedml.replace('step="1"', 'step="3.45"')

        assert document.serialise(utils.ResourceLocation) == sedml

        loc.FileManager.instance().unmanage(file)


def test_round_trip_with_modified_algorithm_parameters():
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

    assert document.serialise(utils.ResourceLocation) == sedml

    cvode = document.simulations[0].ode_solver

    cvode.maximum_number_of_steps = 123
    cvode.maximum_step = 0.1

    assert document.serialise(
        utils.ResourceLocation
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


def test_round_trip_with_replaced_algorithm():
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(round_trip_sedml(4))

    document = loc.SedDocument(file)
    forward_euler = loc.SolverForwardEuler()

    forward_euler.step = 0.01

    document.simulations[0].ode_solver = forward_euler

    assert document.serialise(
        utils.ResourceLocation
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

    sedml = round_trip_sedml_with_algorithm("").replace(
        '">\n    </uniformTimeCourse>', '"/>'
    )
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.ResourceLocation) == sedml

    loc.FileManager.instance().unmanage(file)

    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(round_trip_sedml(4))

    document = loc.SedDocument(file)

    document.simulations[0].ode_solver = None

    assert document.serialise(utils.ResourceLocation) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_nla_algorithm():
    algorithm = '      <algorithm kisaoID="KISAO:0000019"/>\n'
    sedml = round_trip_sedml_with_algorithm(algorithm + nla_algorithm(123))
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.ResourceLocation) == sedml

    simulation = document.simulations[0]

    simulation.nla_solver.maximum_number_of_iterations = 369

    assert document.serialise(
        utils.ResourceLocation
    ) == round_trip_sedml_with_algorithm(algorithm + nla_algorithm(369))

    simulation.nla_solver = None

    assert document.serialise(utils.ResourceLocation) == round_trip_sedml(4)

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_legacy_nla_solver():
    # Check that an unchanged legacy NLA solver is serialised as is and that a changed one gets serialised as an
    # nlaAlgorithm element, with the legacy NLA solver being removed from the annotation, which itself gets removed if
    # it becomes empty.

    algorithm = '      <algorithm kisaoID="KISAO:0000019"/>\n'
    legacy_nla_solver = """        <nlaSolver xmlns="http://www.opencor.ws/" name="KINSOL">
          <solverProperty id="MaximumNumberOfIterations" value="123"/>
        </nlaSolver>
"""

    for other_annotation in [
        "",
        '        <test xmlns="https://opencor.ws/test">Some annotation.</test>\n',
    ]:
        sedml = round_trip_sedml_with_algorithm(
            "      <annotation>\n"
            + legacy_nla_solver
            + other_annotation
            + "      </annotation>\n"
            + algorithm
        )
        file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

        file.contents = utils.text_to_list(sedml)

        document = loc.SedDocument(file)

        assert document.serialise(utils.ResourceLocation) == sedml

        document.simulations[0].nla_solver.maximum_number_of_iterations = 369

        annotation = (
            ""
            if other_annotation == ""
            else "      <annotation>\n" + other_annotation + "      </annotation>\n"
        )

        assert document.serialise(
            utils.ResourceLocation
        ) == round_trip_sedml_with_algorithm(
            annotation + algorithm + nla_algorithm(369)
        )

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

    assert document.serialise(utils.ResourceLocation) == sedml

    model = document.models[0]
    change = model.changes[0]

    change.variable_name = "w"
    change.new_value = "3"

    model.remove_change(model.changes[1])
    model.add_change(loc.SedChangeAttribute("main", "z", "4"))

    assert document.serialise(utils.ResourceLocation) == round_trip_sedml_with_model(
        "cellml_2.cellml",
        """      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;w&apos;]" newValue="3"/>
        <removeXML target="/cellml:model/cellml:component[@name=&apos;other&apos;]"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;z&apos;]" newValue="4"/>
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

    assert document.serialise(utils.ResourceLocation) == sedml
    assert document.serialise(
        utils.resource_path("api")
    ) == round_trip_sedml_with_model("../cellml_2.cellml", "")

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_modified_ids():
    # Check that modified ids, including swapped ones, are serialised along with the references to them.

    sedml = round_trip_sedml(4)
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    model = document.models[0]
    simulation = document.simulations[0]

    model.id = "temporary"
    simulation.id = "model"
    model.id = "simulation"
    document.tasks[0].id = "myTask"

    sedml = (
        sedml.replace('model id="model"', 'model id="simulation"')
        .replace('uniformTimeCourse id="simulation"', 'uniformTimeCourse id="model"')
        .replace(
            'task id="task" modelReference="model" simulationReference="simulation"',
            'task id="myTask" modelReference="simulation" simulationReference="model"',
        )
        .replace('taskReference="task"', 'taskReference="myTask"')
    )

    assert document.serialise(utils.ResourceLocation) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_invalid_id():
    # Check that an invalid id, which we couldn't use, is serialised as is unless it gets modified.

    sedml = round_trip_sedml(4).replace('"model"', '"my model"')
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.serialise(utils.ResourceLocation) == sedml

    document.models[0].id = "myModel"

    assert document.serialise(utils.ResourceLocation) == sedml.replace(
        '"my model"', '"myModel"'
    )

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_added_objects():
    # Check that added models, simulations, and tasks are serialised.

    sedml = round_trip_sedml(4)
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    model = loc.SedModel(document, document.models[0].file)
    uniform_time_course = loc.SedUniformTimeCourse(document)

    model.add_change(loc.SedChangeAttribute("main", "x", "1"))

    uniform_time_course.ode_solver = loc.SolverForwardEuler()

    document.add_model(model)
    document.add_simulation(uniform_time_course)
    document.add_simulation(loc.SedOneStep(document))
    document.add_simulation(loc.SedSteadyState(document))
    document.add_simulation(loc.SedAnalysis(document))
    document.add_task(loc.SedTask(document, model, uniform_time_course))

    sedml = (
        sedml.replace(
            "    </model>\n  </listOfModels>",
            """    </model>
    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml">
      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="1"/>
      </listOfChanges>
    </model>
  </listOfModels>""",
        )
        .replace(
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
        .replace(
            'simulationReference="simulation"/>\n  </listOfTasks>',
            """simulationReference="simulation"/>
    <task id="task2" modelReference="model1" simulationReference="simulation1"/>
  </listOfTasks>""",
        )
    )

    assert document.serialise(utils.ResourceLocation) == sedml

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_removed_objects():
    # Check that removed models, simulations, and tasks are not serialised anymore, but that the libSEDML objects that
    # reference them are kept as is.

    sedml = round_trip_sedml(4)
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)

    assert document.remove_task(document.tasks[0])
    assert document.remove_simulation(document.simulations[0])
    assert document.remove_model(document.models[0])

    assert document.serialise(utils.ResourceLocation) == sedml.replace(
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

    loc.FileManager.instance().unmanage(file)


def test_round_trip_with_modified_task():
    # Check that the model and simulation references of a modified task are serialised.

    sedml = round_trip_sedml(4)
    file = loc.File(utils.resource_path("my_round_trip.sedml"), False)

    file.contents = utils.text_to_list(sedml)

    document = loc.SedDocument(file)
    task = document.tasks[0]
    model = loc.SedModel(document, document.models[0].file)

    document.add_model(model)

    task.model = model
    task.simulation = None

    assert document.serialise(utils.ResourceLocation) == sedml.replace(
        "    </model>\n  </listOfModels>",
        '    </model>\n    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n  </listOfModels>',
    ).replace(
        '<task id="task" modelReference="model" simulationReference="simulation"/>',
        '<task id="task" modelReference="model1"/>',
    )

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

    assert document.serialise(utils.ResourceLocation) == sedml

    task = document.tasks[0]

    task.id = "myTask"

    assert document.serialise(utils.ResourceLocation) == sedml.replace(
        "  <listOfDataGenerators>",
        """  <listOfTasks>
    <task id="myTask" modelReference="model" simulationReference="simulation"/>
  </listOfTasks>
  <listOfDataGenerators>""",
    )

    assert document.remove_task(task)

    assert document.serialise(utils.ResourceLocation) == sedml

    loc.FileManager.instance().unmanage(file)


def test_omex_file_with_sedml_master_file():
    # Check that the source of a model in an OMEX file is, by default, serialised relative to the master file of that
    # OMEX file, which is here in a folder of its own.

    expected_sedml = """<?xml version="1.0" encoding="UTF-8"?>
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
    assert document.serialise() == expected_sedml

    assert document.add_model(loc.SedModel(document, file.child_file(1)))

    sedml = expected_sedml.replace(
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
