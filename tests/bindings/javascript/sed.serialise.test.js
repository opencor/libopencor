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

import assert from 'node:assert';
import path from 'node:path';
import test from 'node:test';

import libOpenCOR from './libopencor.js';
import * as utils from './utils.js';
import { assertIssues } from './utils.js';

const loc = await libOpenCOR();

test.describe('Sed serialise tests', () => {
  test.beforeEach(() => {
    loc.FileManager.instance().reset();
  });

  function cvodeExpectedSerialisation(source, parameters = {}) {
    const integrationMethod = parameters['KISAO:0000475'] || 'BDF';
    const iterationType = parameters['KISAO:0000476'] || 'Newton';
    const linearSolver = parameters['KISAO:0000477'] || 'Dense';
    const preconditioner = parameters['KISAO:0000478'] || 'Banded';
    const interpolateSolution = parameters['KISAO:0000481'] || 'true';

    return `<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="model1" language="urn:sedml:language:cellml" source="${source}"/>
  </listOfModels>
  <listOfSimulations>
    <uniformTimeCourse id="simulation1" initialTime="0" outputStartTime="0" outputEndTime="1000" numberOfSteps="1000">
      <algorithm kisaoID="KISAO:0000019">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000209" value="1e-07"/>
          <algorithmParameter kisaoID="KISAO:0000211" value="1e-07"/>
          <algorithmParameter kisaoID="KISAO:0000415" value="500"/>
          <algorithmParameter kisaoID="KISAO:0000467" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000475" value="${integrationMethod}"/>
          <algorithmParameter kisaoID="KISAO:0000476" value="${iterationType}"/>
          <algorithmParameter kisaoID="KISAO:0000477" value="${linearSolver}"/>
          <algorithmParameter kisaoID="KISAO:0000478" value="${preconditioner}"/>
          <algorithmParameter kisaoID="KISAO:0000479" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000480" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000481" value="${interpolateSolution}"/>
        </listOfAlgorithmParameters>
      </algorithm>
    </uniformTimeCourse>
  </listOfSimulations>
  <listOfTasks>
    <task id="task1" modelReference="model1" simulationReference="simulation1"/>
  </listOfTasks>
</sedML>
`;
  }

  function kinsolExpectedSerialisation(parameters = {}) {
    const linearSolver = parameters['KISAO:0000477'] || 'Dense';

    return `<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="model1" language="urn:sedml:language:cellml" source="api/sed/nla.cellml"/>
  </listOfModels>
  <listOfSimulations>
    <steadyState id="simulation1">
      <algorithm kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000477" value="${linearSolver}"/>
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
`;
  }

  function roundTripSedml(version) {
    // Return a SED-ML document, for the given version of SED-ML Level 1, which is formatted as libSEDML would serialise
    // it.
    // Note #1: SED-ML L1V1 has its own namespace.
    // Note #2: SED-ML L1V1 to L1V3 use numberOfPoints while SED-ML L1V4 uses numberOfSteps.

    const namespace = version === 1 ? 'http://sed-ml.org/' : `http://sed-ml.org/sed-ml/level1/version${version}`;
    const numberOfPointsOrSteps = version < 4 ? 'numberOfPoints' : 'numberOfSteps';

    return `<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="${namespace}" xmlns:cellml="http://www.cellml.org/cellml/2.0#" level="1" version="${version}">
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
    <uniformTimeCourse id="simulation" initialTime="0" outputStartTime="0" outputEndTime="50" ${numberOfPointsOrSteps}="50000">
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
`;
  }

  function roundTripSedmlWithAlgorithm(algorithm) {
    const ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n';

    return roundTripSedml(4).replace(ALGORITHM, algorithm);
  }

  function nlaAlgorithm(maximumNumberOfIterations) {
    return `      <nlaAlgorithm xmlns="https://opencor.ws/libopencor" kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000477" value="Dense"/>
          <algorithmParameter kisaoID="KISAO:0000479" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000480" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000486" value="${maximumNumberOfIterations}"/>
        </listOfAlgorithmParameters>
      </nlaAlgorithm>
`;
  }

  function roundTripSedmlWithModel(source, listOfChanges) {
    const SOURCE = 'source="cellml_2.cellml"';
    const MODEL_END = '      </notes>\n    </model>';

    return roundTripSedml(4)
      .replace(SOURCE, `source="${source}"`)
      .replace(MODEL_END, '      </notes>\n' + listOfChanges + '    </model>');
  }

  test('Local CellML file with base path', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), cvodeExpectedSerialisation('cellml_2.cellml'));
  });

  test('Local CellML file without base path', () => {
    const filePath = utils.resourcePath('cellml_2.cellml');
    const file = new loc.File(filePath);

    file.setContents(utils.fileContents(filePath));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(), cvodeExpectedSerialisation(`file://${filePath}`));
  });

  test('Relative local CellML file with base path', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    assert.strictEqual(
      document.serialise(`${utils.RESOURCE_LOCATION}/../..`),
      cvodeExpectedSerialisation('tests/res/cellml_2.cellml')
    );
  });

  test('Absolute local CellML file with relative base path', () => {
    // A relative base path is relative to the current working directory, so the model source must still be relative.
    // Note: our JavaScript bindings use a virtual file system, which current working directory is always "/".

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const basePath = path.posix.relative('/', utils.RESOURCE_LOCATION);

    assert.strictEqual(document.serialise(basePath), cvodeExpectedSerialisation('cellml_2.cellml'));
    assert.strictEqual(document.serialise(`${basePath}/api`), cvodeExpectedSerialisation('../cellml_2.cellml'));
  });

  test('Relative local CellML file with absolute base path', () => {
    // A relative file name is relative to the current working directory, not to the base path, so the model source must
    // account for it.
    // Note: our JavaScript bindings use a virtual file system, which current working directory is always "/".

    const basePath = path.posix.relative('/', utils.RESOURCE_LOCATION);
    const file = new loc.File(`${basePath}/cellml_2.cellml`);

    file.setContents(utils.fileContents(utils.resourcePath('cellml_2.cellml')));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), cvodeExpectedSerialisation('cellml_2.cellml'));
    assert.strictEqual(
      document.serialise(`${utils.RESOURCE_LOCATION}/api`),
      cvodeExpectedSerialisation('../cellml_2.cellml')
    );
  });

  test('Relative local CellML file without base path', () => {
    const file = new loc.File('cellml_2.cellml');

    file.setContents(utils.fileContents(utils.resourcePath('cellml_2.cellml')));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(), cvodeExpectedSerialisation('cellml_2.cellml'));
  });

  test('Relative local CellML file in directory without base path', () => {
    // A relative file name is serialised as a relative model source, so its directory separators must be forward
    // slashes (i.e. not backslashes on Windows).

    const file = new loc.File('some/path/cellml_2.cellml');

    file.setContents(utils.fileContents(utils.resourcePath('cellml_2.cellml')));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(), cvodeExpectedSerialisation('some/path/cellml_2.cellml'));

    // Load the SED-ML file back.

    const sedmlFile = new loc.File('my_model.sedml');

    sedmlFile.setContents(new TextEncoder().encode(document.serialise()));

    const sedmlDocument = new loc.SedDocument(sedmlFile);

    assert.strictEqual(sedmlDocument.hasIssues, false);
    assert.strictEqual(sedmlDocument.models.length, 1);
    assert.strictEqual(sedmlDocument.models[0].file.isAliasOf(file), true);

    loc.FileManager.instance().unmanage(sedmlFile);
  });

  test('Local CellML file with remote base path', () => {
    // A model source relative to a remote base path cannot refer to a local model, so the "file" URL of the model is
    // used instead.

    const filePath = utils.resourcePath('cellml_2.cellml');
    const file = new loc.File(filePath);

    file.setContents(utils.fileContents(filePath));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise('https://example.com/'), cvodeExpectedSerialisation(`file://${filePath}`));
  });

  test('Local CellML file with percent signs', () => {
    // A model source is a URI reference, so the percent signs in the file name of a local model must be percent-encoded
    // for the model source to refer to that model when the SED-ML file is loaded back.

    const cellmlContents = utils.fileContents(utils.resourcePath('cellml_2.cellml'));
    const file = new loc.File(utils.resourcePath('my%20model.cellml'));

    file.setContents(cellmlContents);

    const otherFile = new loc.File(utils.resourcePath('my model.cellml'));

    otherFile.setContents(cellmlContents);

    const document = new loc.SedDocument(file);
    const encodedFileUrl = `file://${utils.resourcePath('my%2520model.cellml')}`;

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), cvodeExpectedSerialisation('my%2520model.cellml'));
    assert.strictEqual(document.serialise(), cvodeExpectedSerialisation(encodedFileUrl));

    // Load the SED-ML file back using a relative model source, a "file" URL model source, and an absolute model source
    // (which we never generate, but which a third-party tool might).

    for (const source of ['my%2520model.cellml', encodedFileUrl, utils.resourcePath('my%2520model.cellml')]) {
      const sedmlFile = new loc.File(utils.resourcePath('my_model.sedml'));

      sedmlFile.setContents(new TextEncoder().encode(cvodeExpectedSerialisation(source)));

      const sedmlDocument = new loc.SedDocument(sedmlFile);

      assert.strictEqual(sedmlDocument.models.length, 1);
      assert.strictEqual(sedmlDocument.models[0].file.isAliasOf(file), true);

      loc.FileManager.instance().unmanage(sedmlFile);
    }
  });

  test('Local CellML file with question marks and number signs', () => {
    // A model source is a URI reference, so the question marks and number signs in the file name of a local model must
    // be percent-encoded for the model source to refer to that model when the SED-ML file is loaded back (rather than
    // to the file which name is the part of that file name that precedes the first question mark or number sign).

    const cellmlContents = utils.fileContents(utils.resourcePath('cellml_2.cellml'));
    const file = new loc.File(utils.resourcePath('my?model#1.cellml'));

    file.setContents(cellmlContents);

    const otherFile = new loc.File(utils.resourcePath('my'));

    otherFile.setContents(cellmlContents);

    const document = new loc.SedDocument(file);
    const encodedFileUrl = `file://${utils.resourcePath('my%3Fmodel%231.cellml')}`;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      cvodeExpectedSerialisation('my%3Fmodel%231.cellml')
    );
    assert.strictEqual(document.serialise(), cvodeExpectedSerialisation(encodedFileUrl));

    // Load the SED-ML file back using a relative model source, a "file" URL model source, and an absolute model source
    // (which we never generate, but which a third-party tool might).

    for (const source of ['my%3Fmodel%231.cellml', encodedFileUrl, utils.resourcePath('my%3Fmodel%231.cellml')]) {
      const sedmlFile = new loc.File(utils.resourcePath('my_model.sedml'));

      sedmlFile.setContents(new TextEncoder().encode(cvodeExpectedSerialisation(source)));

      const sedmlDocument = new loc.SedDocument(sedmlFile);

      assert.strictEqual(sedmlDocument.models.length, 1);
      assert.strictEqual(sedmlDocument.models[0].file.isAliasOf(file), true);

      loc.FileManager.instance().unmanage(sedmlFile);
    }
  });

  test('Local CellML file with colon', { skip: process.platform === 'win32' }, () => {
    // A relative model source which first segment contains a colon must be prefixed with "./" for it not to be mistaken
    // for a URI with a scheme when the SED-ML file is loaded back (in which case the model would be ignored).
    // Note: a file name cannot contain a colon on Windows.

    const cellmlContents = utils.fileContents(utils.resourcePath('cellml_2.cellml'));
    const file = new loc.File(utils.resourcePath('my:model.cellml'));

    file.setContents(cellmlContents);

    const document = new loc.SedDocument(file);
    const fileUrl = `file://${utils.resourcePath('my:model.cellml')}`;

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), cvodeExpectedSerialisation('./my:model.cellml'));
    assert.strictEqual(document.serialise(), cvodeExpectedSerialisation(fileUrl));

    // Load the SED-ML file back using a relative model source and a "file" URL model source.

    for (const source of ['./my:model.cellml', fileUrl]) {
      const sedmlFile = new loc.File(utils.resourcePath('my_model.sedml'));

      sedmlFile.setContents(new TextEncoder().encode(cvodeExpectedSerialisation(source)));

      const sedmlDocument = new loc.SedDocument(sedmlFile);

      assert.strictEqual(sedmlDocument.hasIssues, false);
      assert.strictEqual(sedmlDocument.models.length, 1);
      assert.strictEqual(sedmlDocument.models[0].file.isAliasOf(file), true);

      loc.FileManager.instance().unmanage(sedmlFile);
    }
  });

  test('Relative local CellML file with colon', { skip: process.platform === 'win32' }, () => {
    // A relative file name is serialised as a relative model source (even without a base path), so it must also be
    // prefixed with "./" if its first segment contains a colon.
    // Note: a file name cannot contain a colon on Windows.

    const cellmlContents = utils.fileContents(utils.resourcePath('cellml_2.cellml'));
    const file = new loc.File('my:model.cellml');

    file.setContents(cellmlContents);

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(), cvodeExpectedSerialisation('./my:model.cellml'));

    // Load the SED-ML file back.

    const sedmlFile = new loc.File('my_model.sedml');

    sedmlFile.setContents(new TextEncoder().encode(document.serialise()));

    const sedmlDocument = new loc.SedDocument(sedmlFile);

    assert.strictEqual(sedmlDocument.hasIssues, false);
    assert.strictEqual(sedmlDocument.models.length, 1);
    assert.strictEqual(sedmlDocument.models[0].file.isAliasOf(file), true);

    loc.FileManager.instance().unmanage(sedmlFile);
  });

  test('Local CellML file with non-UTF-8 character', () => {
    // A model source is an XML attribute, so the bytes in the file name of a local model that are not valid UTF-8 must
    // be percent-encoded for the SED-ML file to be valid and for the model source to refer to that model when the
    // SED-ML file is loaded back.

    const cellmlContents = utils.fileContents(utils.resourcePath('cellml_2.cellml'));
    const file = new loc.File(utils.resourcePath('\udcff.cellml'));

    file.setContents(cellmlContents);

    const document = new loc.SedDocument(file);
    const encodedFileUrl = `file://${utils.resourcePath('%FF.cellml')}`;

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), cvodeExpectedSerialisation('%FF.cellml'));
    assert.strictEqual(document.serialise(), cvodeExpectedSerialisation(encodedFileUrl));

    // Load the SED-ML file back using a relative model source, a "file" URL model source, and an absolute model source
    // (which we never generate, but which a third-party tool might).

    for (const source of ['%FF.cellml', encodedFileUrl, utils.resourcePath('%FF.cellml')]) {
      const sedmlFile = new loc.File(utils.resourcePath('my_model.sedml'));

      sedmlFile.setContents(new TextEncoder().encode(cvodeExpectedSerialisation(source)));

      const sedmlDocument = new loc.SedDocument(sedmlFile);

      assert.strictEqual(sedmlDocument.models.length, 1);
      assert.strictEqual(sedmlDocument.models[0].file.isAliasOf(file), true);

      loc.FileManager.instance().unmanage(sedmlFile);
    }

    // A base path that is not valid UTF-8 is also used as is.

    const otherFile = new loc.File(utils.resourcePath('\udcff/model.cellml'));

    otherFile.setContents(cellmlContents);

    assert.strictEqual(
      new loc.SedDocument(otherFile).serialise(utils.resourcePath('\udcff')),
      cvodeExpectedSerialisation('model.cellml')
    );
  });

  test('Local CellML file with non-XML character', () => {
    // A model source is an XML attribute, so the characters in the file name of a local model that are not allowed in
    // an XML document (e.g. U+0001 and U+FFFF) must be percent-encoded for the SED-ML file to be valid and for the
    // model source to refer to that model when the SED-ML file is loaded back.

    const cellmlContents = utils.fileContents(utils.resourcePath('cellml_2.cellml'));
    const file = new loc.File(utils.resourcePath('\x01￿.cellml'));

    file.setContents(cellmlContents);

    const document = new loc.SedDocument(file);
    const encodedFileUrl = `file://${utils.resourcePath('%01%EF%BF%BF.cellml')}`;

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), cvodeExpectedSerialisation('%01%EF%BF%BF.cellml'));
    assert.strictEqual(document.serialise(), cvodeExpectedSerialisation(encodedFileUrl));

    // Load the SED-ML file back using a relative model source, a "file" URL model source, and an absolute model source
    // (which we never generate, but which a third-party tool might).

    for (const source of ['%01%EF%BF%BF.cellml', encodedFileUrl, utils.resourcePath('%01%EF%BF%BF.cellml')]) {
      const sedmlFile = new loc.File(utils.resourcePath('my_model.sedml'));

      sedmlFile.setContents(new TextEncoder().encode(cvodeExpectedSerialisation(source)));

      const sedmlDocument = new loc.SedDocument(sedmlFile);

      assert.strictEqual(sedmlDocument.models.length, 1);
      assert.strictEqual(sedmlDocument.models[0].file.isAliasOf(file), true);

      loc.FileManager.instance().unmanage(sedmlFile);
    }

    // A null character is also percent-encoded, so that the model source doesn't get truncated (and refer to another
    // file). It doesn't get decoded back, though, so a relative model source cannot refer to the model, hence the model
    // source is a "file" URL.

    const nullFile = new loc.File(`${utils.resourcePath('model')}\0.cellml`);

    nullFile.setContents(cellmlContents);

    const encodedNullFileUrl = `file://${utils.resourcePath('model%00.cellml')}`;

    assert.strictEqual(
      new loc.SedDocument(nullFile).serialise(utils.RESOURCE_LOCATION),
      cvodeExpectedSerialisation(encodedNullFileUrl)
    );
  });

  test('Remote CellML file with non-UTF-8 character', () => {
    // A model source is an XML attribute, so the bytes in the URL of a remote model that are not valid UTF-8 must be
    // percent-encoded for the SED-ML file to be valid and for the model source to refer to that model when the SED-ML
    // file is loaded back.

    const cellmlContents = utils.fileContents(utils.resourcePath('cellml_2.cellml'));
    const file = new loc.File('https://example.com/%FF.cellml');

    file.setContents(cellmlContents);

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise('https://example.com/'), cvodeExpectedSerialisation('%FF.cellml'));
    assert.strictEqual(document.serialise(), cvodeExpectedSerialisation('https://example.com/%FF.cellml'));

    // Load the SED-ML file back using a relative model source and an absolute model source.

    for (const source of ['%FF.cellml', 'https://example.com/%FF.cellml']) {
      const sedmlFile = new loc.File('https://example.com/my_model.sedml');

      sedmlFile.setContents(new TextEncoder().encode(cvodeExpectedSerialisation(source)));

      const sedmlDocument = new loc.SedDocument(sedmlFile);

      assert.strictEqual(sedmlDocument.models.length, 1);
      assert.strictEqual(sedmlDocument.models[0].file.isAliasOf(file), true);

      loc.FileManager.instance().unmanage(sedmlFile);
    }
  });

  test('Remote CellML file with colon', () => {
    // A relative model source which first segment contains a colon must be prefixed with "./" for it not to be mistaken
    // for a URI with a scheme when the SED-ML file is loaded back (in which case the model would be ignored).

    const cellmlContents = utils.fileContents(utils.resourcePath('cellml_2.cellml'));
    const file = new loc.File('https://example.com/my:model.cellml');

    file.setContents(cellmlContents);

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise('https://example.com/'), cvodeExpectedSerialisation('./my:model.cellml'));
    assert.strictEqual(document.serialise(), cvodeExpectedSerialisation('https://example.com/my:model.cellml'));

    // Load the SED-ML file back using a relative model source and an absolute model source.

    for (const source of ['./my:model.cellml', 'https://example.com/my:model.cellml']) {
      const sedmlFile = new loc.File('https://example.com/my_model.sedml');

      sedmlFile.setContents(new TextEncoder().encode(cvodeExpectedSerialisation(source)));

      const sedmlDocument = new loc.SedDocument(sedmlFile);

      assert.strictEqual(sedmlDocument.hasIssues, false);
      assert.strictEqual(sedmlDocument.models.length, 1);
      assert.strictEqual(sedmlDocument.models[0].file.isAliasOf(file), true);

      loc.FileManager.instance().unmanage(sedmlFile);
    }
  });

  test('Remote CellML file with base path', () => {
    const file = new loc.File(utils.REMOTE_FILE);

    file.setContents(utils.fileContents(utils.resourcePath('cellml_2.cellml')));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.REMOTE_BASE_PATH), cvodeExpectedSerialisation('cellml_2.cellml'));
  });

  test('Remote CellML file without base path', () => {
    const file = new loc.File(utils.REMOTE_FILE);

    file.setContents(utils.fileContents(utils.resourcePath('cellml_2.cellml')));

    const document = new loc.SedDocument(file);

    assert.strictEqual(
      document.serialise(),
      cvodeExpectedSerialisation(
        'https://raw.githubusercontent.com/opencor/libopencor/master/tests/res/cellml_2.cellml'
      )
    );
  });

  test('Relative remote CellML file with base path', () => {
    const file = new loc.File(utils.REMOTE_FILE);

    file.setContents(utils.fileContents(utils.resourcePath('cellml_2.cellml')));

    const document = new loc.SedDocument(file);

    assert.strictEqual(
      document.serialise(`${utils.REMOTE_BASE_PATH}/../..`),
      cvodeExpectedSerialisation('tests/res/cellml_2.cellml')
    );
  });

  test('Remote CellML file with other base path', () => {
    // A model source relative to a base path with another scheme or host, or to a local base path, cannot refer to a
    // remote model, so the URL of the model is used instead.

    const file = new loc.File('https://example.com/cellml_2.cellml');

    file.setContents(utils.fileContents(utils.resourcePath('cellml_2.cellml')));

    const document = new loc.SedDocument(file);

    for (const basePath of ['http://example.com/', 'https://other.example.com/', utils.RESOURCE_LOCATION]) {
      assert.strictEqual(
        document.serialise(basePath),
        cvodeExpectedSerialisation('https://example.com/cellml_2.cellml')
      );
    }
  });

  test('DAE model', () => {
    const EXPECTED_SERIALISATION = `<?xml version="1.0" encoding="UTF-8"?>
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
`;

    const file = new loc.File(utils.resourcePath('api/sed/dae.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), EXPECTED_SERIALISATION);
  });

  test('NLA model', () => {
    const file = new loc.File(utils.resourcePath('api/sed/nla.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), kinsolExpectedSerialisation());
  });

  test('Algebraic model', () => {
    const EXPECTED_SERIALISATION = `<?xml version="1.0" encoding="UTF-8"?>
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
`;

    const file = new loc.File(utils.resourcePath('api/sed/algebraic.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), EXPECTED_SERIALISATION);
  });

  function sedChangeExpectedSerialisation(component, variable, newValue) {
    const source = `file://${utils.resourcePath('file.txt')}`;

    return `<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="model1" language="urn:sedml:language:cellml" source="${source}">
      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name='${component}']/cellml:variable[@name='${variable}']" newValue="${newValue}"/>
      </listOfChanges>
    </model>
  </listOfModels>
</sedML>
`;
  }

  test('Model with changes', () => {
    const changeAttribute = new loc.SedChangeAttribute('component', 'variable', '123.456789');

    assert.strictEqual(
      changeAttribute.target,
      "/cellml:model/cellml:component[@name='component']/cellml:variable[@name='variable']"
    );
    assert.strictEqual(changeAttribute.componentName, 'component');
    assert.strictEqual(changeAttribute.variableName, 'variable');
    assert.strictEqual(changeAttribute.newValue, '123.456789');

    const document = new loc.SedDocument();
    const file = new loc.File(utils.resourcePath('file.txt'));
    const model = new loc.SedModel(document, file);

    assert.strictEqual(model.addChange(changeAttribute), true);
    assert.strictEqual(document.addModel(model), true);

    assert.strictEqual(document.serialise(), sedChangeExpectedSerialisation('component', 'variable', '123.456789'));

    changeAttribute.componentName = 'new_component';
    changeAttribute.variableName = 'new_variable';
    changeAttribute.newValue = '987.654321';

    assert.strictEqual(
      changeAttribute.target,
      "/cellml:model/cellml:component[@name='new_component']/cellml:variable[@name='new_variable']"
    );
    assert.strictEqual(changeAttribute.componentName, 'new_component');
    assert.strictEqual(changeAttribute.variableName, 'new_variable');
    assert.strictEqual(changeAttribute.newValue, '987.654321');

    assert.strictEqual(
      document.serialise(),
      sedChangeExpectedSerialisation('new_component', 'new_variable', '987.654321')
    );
  });

  test('Fixed-step ODE solver', () => {
    const EXPECTED_SERIALISATION = `<?xml version="1.0" encoding="UTF-8"?>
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
`;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.odeSolver = new loc.SolverForwardEuler();

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), EXPECTED_SERIALISATION);
  });

  test('CVODE solver with Adams-Moulton integration method', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.integrationMethod = loc.SolverCvode.IntegrationMethod.ADAMS_MOULTON;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      cvodeExpectedSerialisation('cellml_2.cellml', {
        'KISAO:0000475': 'Adams-Moulton'
      })
    );
  });

  test('CVODE solver with functional iteration type', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.iterationType = loc.SolverCvode.IterationType.FUNCTIONAL;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      cvodeExpectedSerialisation('cellml_2.cellml', {
        'KISAO:0000476': 'Functional'
      })
    );
  });

  test('CVODE solver with banded linear solver', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.BANDED;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      cvodeExpectedSerialisation('cellml_2.cellml', {
        'KISAO:0000477': 'Banded'
      })
    );
  });

  test('CVODE solver with diagonal linear solver', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.DIAGONAL;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      cvodeExpectedSerialisation('cellml_2.cellml', {
        'KISAO:0000477': 'Diagonal'
      })
    );
  });

  test('CVODE solver with GMRES linear solver', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.GMRES;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      cvodeExpectedSerialisation('cellml_2.cellml', {
        'KISAO:0000477': 'GMRES'
      })
    );
  });

  test('CVODE solver with BiCGStab linear solver', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.BICGSTAB;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      cvodeExpectedSerialisation('cellml_2.cellml', {
        'KISAO:0000477': 'BiCGStab'
      })
    );
  });

  test('CVODE solver with TFQMR linear solver', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.TFQMR;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      cvodeExpectedSerialisation('cellml_2.cellml', {
        'KISAO:0000477': 'TFQMR'
      })
    );
  });

  test('CVODE solver with no preconditioner', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.preconditioner = loc.SolverCvode.Preconditioner.NO;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      cvodeExpectedSerialisation('cellml_2.cellml', { 'KISAO:0000478': 'No' })
    );
  });

  test('CVODE solver with no interpolate solution', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.interpolateSolution = false;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      cvodeExpectedSerialisation('cellml_2.cellml', {
        'KISAO:0000481': 'false'
      })
    );
  });

  test('KINSOL solver with banded linear solver', () => {
    const file = new loc.File(utils.resourcePath('api/sed/nla.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.nlaSolver;

    solver.linearSolver = loc.SolverKinsol.LinearSolver.BANDED;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      kinsolExpectedSerialisation({ 'KISAO:0000477': 'Banded' })
    );
  });

  test('KINSOL solver with GMRES linear solver', () => {
    const file = new loc.File(utils.resourcePath('api/sed/nla.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.nlaSolver;

    solver.linearSolver = loc.SolverKinsol.LinearSolver.GMRES;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      kinsolExpectedSerialisation({ 'KISAO:0000477': 'GMRES' })
    );
  });

  test('KINSOL solver with BiCGStab linear solver', () => {
    const file = new loc.File(utils.resourcePath('api/sed/nla.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.nlaSolver;

    solver.linearSolver = loc.SolverKinsol.LinearSolver.BICGSTAB;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      kinsolExpectedSerialisation({ 'KISAO:0000477': 'BiCGStab' })
    );
  });

  test('KINSOL solver with TFQMR linear solver', () => {
    const file = new loc.File(utils.resourcePath('api/sed/nla.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.nlaSolver;

    solver.linearSolver = loc.SolverKinsol.LinearSolver.TFQMR;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      kinsolExpectedSerialisation({ 'KISAO:0000477': 'TFQMR' })
    );
  });

  test('One-step simulation', () => {
    const EXPECTED_SERIALISATION = `<?xml version="1.0" encoding="UTF-8"?>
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
`;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    document.removeSimulation(document.simulations[0]);

    const simulation = new loc.SedOneStep(document);

    document.addSimulation(simulation);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), EXPECTED_SERIALISATION);
  });

  test('Analysis simulation', () => {
    const EXPECTED_SERIALISATION = `<?xml version="1.0" encoding="UTF-8"?>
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
`;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    document.removeSimulation(document.simulations[0]);

    const simulation = new loc.SedAnalysis(document);

    document.addSimulation(simulation);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), EXPECTED_SERIALISATION);
  });

  test('SED-ML file', () => {
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.WARNING,
        "SED-ML file: the model 'cellml_2.cellml' could not be found in the file manager. It has been automatically added to it."
      ]
    ];

    const file = new loc.File(utils.resourcePath('cellml_2.sedml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    assertIssues(loc, document, EXPECTED_ISSUES);
    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      utils.textFileContents(utils.resourcePath('api/sed/serialise/cellml_2.sedml'))
    );
  });

  test('SED simulation', () => {
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.WARNING,
        "SED-ML file: the solver 'KISAO:1234567' is not recognised. The CVODE solver will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | Forward Euler: the parameter 'KISAO:1234567' is not recognised. It will be ignored."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | Fourth-order Runge-Kutta: the step ('KISAO:0000483') cannot be equal to '-1.23'. It must be greater or equal to 0. A step of 1 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | Heun: the step ('KISAO:0000483') cannot be equal to 'nan'. It must be greater or equal to 0. A step of 1 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | Second-order Runge-Kutta: the step ('KISAO:0000483') cannot be equal to '1.23e456789'. It must be greater or equal to 0. A step of 1 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the parameter 'KISAO:1234567' is not recognised. It will be ignored."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the relative tolerance ('KISAO:0000209') cannot be equal to '-1e-03'. It must be greater or equal to 0. A relative tolerance of 1e-07 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the absolute tolerance ('KISAO:0000211') cannot be equal to '-1e-05'. It must be greater or equal to 0. An absolute tolerance of 1e-07 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the maximum number of steps ('KISAO:0000415') cannot be equal to '-369'. It must be greater than 0. A maximum number of steps of 500 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the maximum step ('KISAO:0000467') cannot be equal to '-0.01'. It must be greater or equal to 0. A maximum step of 0 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the upper half-bandwidth ('KISAO:0000479') cannot be equal to '-1'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the lower half-bandwidth ('KISAO:0000480') cannot be equal to '-2'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the relative tolerance ('KISAO:0000209') cannot be equal to 'NotANumber'. It must be greater or equal to 0. A relative tolerance of 1e-07 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the absolute tolerance ('KISAO:0000211') cannot be equal to 'NotANumber'. It must be greater or equal to 0. An absolute tolerance of 1e-07 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the maximum number of steps ('KISAO:0000415') cannot be equal to 'NotANumber'. It must be greater than 0. A maximum number of steps of 500 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the maximum step ('KISAO:0000467') cannot be equal to 'NotANumber'. It must be greater or equal to 0. A maximum step of 0 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the integration method ('KISAO:0000475') cannot be equal to 'Unknown'. It must be equal to 'BDF' or 'Adams-Moulton'. A BDF integration method will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the iteration type ('KISAO:0000476') cannot be equal to 'Unknown'. It must be equal to 'Functional' or 'Newton'. A Newton iteration type will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the preconditioner ('KISAO:0000478') cannot be equal to 'Unknown'. It must be equal to 'No' or 'Banded'. A Banded preconditioner will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the upper half-bandwidth ('KISAO:0000479') cannot be equal to 'NotANumber'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the lower half-bandwidth ('KISAO:0000480') cannot be equal to 'NotANumber'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the interpolate solution parameter ('KISAO:0000481') cannot be equal to 'True'. It must be equal to 'true' or 'false'. A value of true will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the relative tolerance ('KISAO:0000209') cannot be equal to '1.23e456789'. It must be greater or equal to 0. A relative tolerance of 1e-07 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the absolute tolerance ('KISAO:0000211') cannot be equal to '1.23e456789'. It must be greater or equal to 0. An absolute tolerance of 1e-07 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the maximum number of steps ('KISAO:0000415') cannot be equal to '1234567890123'. It must be greater than 0. A maximum number of steps of 500 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the maximum step ('KISAO:0000467') cannot be equal to '1.23e456789'. It must be greater or equal to 0. A maximum step of 0 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the upper half-bandwidth ('KISAO:0000479') cannot be equal to '1234567890123'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the lower half-bandwidth ('KISAO:0000480') cannot be equal to '1234567890123'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | CVODE: the linear solver ('KISAO:0000477') cannot be equal to 'Unknown'. It must be equal to 'Dense', 'Banded', 'Diagonal', 'GMRES', 'BiCGStab', or 'TFQMR'. A Dense linear solver will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | KINSOL: the parameter 'KISAO:1234567' is not recognised. It will be ignored."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | KINSOL: the maximum number of iterations ('KISAO:0000486') cannot be equal to '-123'. It must be greater than 0. A maximum number of iterations of 200 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | KINSOL: the upper half-bandwidth ('KISAO:0000479') cannot be equal to '-1'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | KINSOL: the lower half-bandwidth ('KISAO:0000480') cannot be equal to '-2'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | KINSOL: the maximum number of iterations ('KISAO:0000486') cannot be equal to 'NotANumber'. It must be greater than 0. A maximum number of iterations of 200 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | KINSOL: the upper half-bandwidth ('KISAO:0000479') cannot be equal to 'NotANumber'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | KINSOL: the lower half-bandwidth ('KISAO:0000480') cannot be equal to 'NotANumber'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | KINSOL: the maximum number of iterations ('KISAO:0000486') cannot be equal to '1234567890123'. It must be greater than 0. A maximum number of iterations of 200 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | KINSOL: the upper half-bandwidth ('KISAO:0000479') cannot be equal to '1234567890123'. It must be greater or equal to 0. An upper half-bandwidth of 0 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | KINSOL: the lower half-bandwidth ('KISAO:0000480') cannot be equal to '1234567890123'. It must be greater or equal to 0. A lower half-bandwidth of 0 will be used instead."
      ],
      [
        loc.Issue.Type.WARNING,
        "SED-ML file | KINSOL: the linear solver ('KISAO:0000477') cannot be equal to 'Unknown'. It must be equal to 'Dense', 'Banded', 'GMRES', 'BiCGStab', or 'TFQMR'. A Dense linear solver will be used instead."
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/sed/simulations.sedml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    assertIssues(loc, document, EXPECTED_ISSUES);
    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      utils.textFileContents(utils.resourcePath('api/sed/serialise/simulations.sedml'))
    );
  });

  test('Round trip', () => {
    for (let version = 1; version <= 4; ++version) {
      const sedml = roundTripSedml(version);
      const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

      file.setContents(new TextEncoder().encode(sedml));

      const document = new loc.SedDocument(file);

      assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

      loc.FileManager.instance().unmanage(file);
    }
  });

  test('Round trip with modified uniform time course', () => {
    for (let version = 1; version <= 4; ++version) {
      const NEW_INITIAL_TIME = 1.0;
      const NEW_OUTPUT_START_TIME = 2.0;
      const NEW_OUTPUT_END_TIME = 3.45;
      const NEW_NUMBER_OF_STEPS = 123;

      let sedml = roundTripSedml(version);
      const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

      file.setContents(new TextEncoder().encode(sedml));

      const document = new loc.SedDocument(file);
      const uniformTimeCourse = document.simulation(0);

      uniformTimeCourse.initialTime = NEW_INITIAL_TIME;
      uniformTimeCourse.outputStartTime = NEW_OUTPUT_START_TIME;
      uniformTimeCourse.outputEndTime = NEW_OUTPUT_END_TIME;
      uniformTimeCourse.numberOfSteps = NEW_NUMBER_OF_STEPS;

      const numberOfSteps = version < 4 ? 'numberOfPoints' : 'numberOfSteps';

      sedml = sedml.replace(
        `initialTime="0" outputStartTime="0" outputEndTime="50" ${numberOfSteps}="50000"`,
        `initialTime="1" outputStartTime="2" outputEndTime="3.45" ${numberOfSteps}="123"`
      );

      assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

      loc.FileManager.instance().unmanage(file);
    }
  });

  test('Round trip with unset uniform time course attribute', () => {
    const INITIAL_TIME = 'initialTime="0" ';

    let sedml = roundTripSedml(4);

    sedml = sedml.replace(INITIAL_TIME, '');

    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    const uniformTimeCourse = document.simulation(0);

    uniformTimeCourse.outputStartTime = Number.NaN;

    const OUTPUT_START_TIME = 'outputStartTime="0"';

    sedml = sedml.replace(OUTPUT_START_TIME, 'outputStartTime="NaN"');

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with modified one step', () => {
    // Note: a one-step simulation is only available from SED-ML L1V2.

    for (let version = 2; version <= 4; ++version) {
      const UNIFORM_TIME_COURSE_END = '</uniformTimeCourse>';
      const NEW_STEP = 3.45;

      let sedml = roundTripSedml(version);
      const numberOfSteps = version < 4 ? 'numberOfPoints' : 'numberOfSteps';

      sedml = sedml.replace(
        `<uniformTimeCourse id="simulation" initialTime="0" outputStartTime="0" outputEndTime="50" ${numberOfSteps}="50000">`,
        '<oneStep id="simulation" step="1">'
      );
      sedml = sedml.replace(UNIFORM_TIME_COURSE_END, '</oneStep>');

      const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

      file.setContents(new TextEncoder().encode(sedml));

      const document = new loc.SedDocument(file);

      assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

      const oneStep = document.simulation(0);

      oneStep.step = NEW_STEP;

      const STEP = 'step="1"';

      sedml = sedml.replace(STEP, 'step="3.45"');

      assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

      loc.FileManager.instance().unmanage(file);
    }
  });

  test('Round trip with modified algorithm parameters', () => {
    const NEW_MAXIMUM_NUMBER_OF_STEPS = 123;
    const NEW_MAXIMUM_STEP = 0.1;

    const sedml = roundTripSedmlWithAlgorithm(`      <algorithm kisaoID="KISAO:0000019">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000209" value="-1e-03"/>
          <algorithmParameter kisaoID="KISAO:0000415" value="369"/>
          <algorithmParameter kisaoID="KISAO:1234567" value="Unknown"/>
        </listOfAlgorithmParameters>
      </algorithm>
`);
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    const cvode = document.simulation(0).odeSolver;

    cvode.maximumNumberOfSteps = NEW_MAXIMUM_NUMBER_OF_STEPS;
    cvode.maximumStep = NEW_MAXIMUM_STEP;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      roundTripSedmlWithAlgorithm(`      <algorithm kisaoID="KISAO:0000019">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000209" value="-1e-03"/>
          <algorithmParameter kisaoID="KISAO:0000415" value="123"/>
          <algorithmParameter kisaoID="KISAO:1234567" value="Unknown"/>
          <algorithmParameter kisaoID="KISAO:0000467" value="0.1"/>
        </listOfAlgorithmParameters>
      </algorithm>
`)
    );

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with modified unrecognised algorithm', () => {
    // Check that an algorithm that is not recognised, in which case CVODE is used instead, is serialised as is unless a
    // property of CVODE gets modified, in which case it is replaced with CVODE.

    const NEW_MAXIMUM_NUMBER_OF_STEPS = 123;

    const sedml = roundTripSedmlWithAlgorithm(`      <algorithm kisaoID="KISAO:0000088">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000209" value="1e-03"/>
          <algorithmParameter kisaoID="KISAO:1234567" value="Unknown"/>
        </listOfAlgorithmParameters>
      </algorithm>
`);
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    const cvode = document.simulation(0).odeSolver;

    cvode.maximumNumberOfSteps = NEW_MAXIMUM_NUMBER_OF_STEPS;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      roundTripSedmlWithAlgorithm(`      <algorithm kisaoID="KISAO:0000019">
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
`)
    );

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with replaced algorithm', () => {
    const STEP = 0.01;

    const sedml = roundTripSedml(4);
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);
    const forwardEuler = new loc.SolverForwardEuler();

    forwardEuler.step = STEP;

    document.simulation(0).odeSolver = forwardEuler;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      roundTripSedmlWithAlgorithm(`      <algorithm kisaoID="KISAO:0000030">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000483" value="0.01"/>
        </listOfAlgorithmParameters>
      </algorithm>
`)
    );

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with removed algorithm', () => {
    // Check that a simulation without an algorithm is serialised as is and that removing the solver of a simulation
    // removes its algorithm.

    const UNIFORM_TIME_COURSE_END = '">\n    </uniformTimeCourse>';

    const sedml = roundTripSedmlWithAlgorithm('').replace(UNIFORM_TIME_COURSE_END, '"/>');

    let file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    let document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);

    file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(roundTripSedml(4)));

    document = new loc.SedDocument(file);

    document.simulation(0).odeSolver = null;

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with NLA algorithm', () => {
    const ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n';
    const MAXIMUM_NUMBER_OF_ITERATIONS = 123;
    const NEW_MAXIMUM_NUMBER_OF_ITERATIONS = 369;

    const sedml = roundTripSedmlWithAlgorithm(ALGORITHM + nlaAlgorithm(MAXIMUM_NUMBER_OF_ITERATIONS));
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    const simulation = document.simulation(0);
    const kinsol = simulation.nlaSolver;

    kinsol.maximumNumberOfIterations = NEW_MAXIMUM_NUMBER_OF_ITERATIONS;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      roundTripSedmlWithAlgorithm(ALGORITHM + nlaAlgorithm(NEW_MAXIMUM_NUMBER_OF_ITERATIONS))
    );

    simulation.nlaSolver = null;

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), roundTripSedml(4));

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with NLA algorithm and no algorithm', () => {
    // Check that an nlaAlgorithm element is used even if there is no algorithm element, in which case it is serialised
    // as an algorithm element since there is no ODE solver, and that it is not serialised if it gets removed.

    const MAXIMUM_NUMBER_OF_ITERATIONS = 123;
    const UNIFORM_TIME_COURSE_END = '">\n    </uniformTimeCourse>';

    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(roundTripSedmlWithAlgorithm(nlaAlgorithm(MAXIMUM_NUMBER_OF_ITERATIONS))));

    const document = new loc.SedDocument(file);
    const simulation = document.simulation(0);
    const kinsol = simulation.nlaSolver;

    assert.strictEqual(simulation.odeSolver, null);
    assert.notStrictEqual(kinsol, null);
    assert.strictEqual(kinsol.maximumNumberOfIterations, MAXIMUM_NUMBER_OF_ITERATIONS);
    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      roundTripSedmlWithAlgorithm(`      <algorithm kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000477" value="Dense"/>
          <algorithmParameter kisaoID="KISAO:0000479" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000480" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000486" value="123"/>
        </listOfAlgorithmParameters>
      </algorithm>
`)
    );

    simulation.nlaSolver = null;

    const sedml = roundTripSedmlWithAlgorithm('').replace(UNIFORM_TIME_COURSE_END, '"/>');

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with NLA algorithm and unusable id', () => {
    // Check that an NLA solver is serialised with, and loaded for, the correct simulation, even if the id of that
    // simulation is missing, not unique, or contains characters that need escaping.

    const SIMULATION_START = '    <uniformTimeCourse id="simulation"';
    const SIMULATION_END = ` initialTime="0" outputStartTime="0" outputEndTime="50" numberOfSteps="50000">
      <algorithm kisaoID="KISAO:0000019"/>
`;
    const END_TAG = '    </uniformTimeCourse>\n';
    const SIMULATION = SIMULATION_START + SIMULATION_END + END_TAG;
    const MAXIMUM_NUMBER_OF_ITERATIONS = 123;

    for (const id of ['', ' id="simulation"', ' id="a&amp;b&lt;c"']) {
      const simulationStart = '    <uniformTimeCourse' + id + SIMULATION_END;
      const simulation = simulationStart + END_TAG;
      const simulationWithNlaAlgorithm = simulationStart + nlaAlgorithm(MAXIMUM_NUMBER_OF_ITERATIONS) + END_TAG;
      let sedml = roundTripSedml(4);
      let expectedSedml = sedml;

      sedml = sedml.replace(SIMULATION, () => simulation + simulation + simulation);
      expectedSedml = expectedSedml.replace(
        SIMULATION,
        () => simulation + simulationWithNlaAlgorithm + simulationWithNlaAlgorithm
      );

      const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

      file.setContents(new TextEncoder().encode(sedml));

      let document = new loc.SedDocument(file);
      let kinsol = new loc.SolverKinsol();

      kinsol.maximumNumberOfIterations = MAXIMUM_NUMBER_OF_ITERATIONS;

      document.simulation(1).nlaSolver = kinsol;
      document.simulation(2).nlaSolver = kinsol;

      assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), expectedSedml);

      file.setContents(new TextEncoder().encode(expectedSedml));

      document = new loc.SedDocument(file);

      assert.strictEqual(document.simulation(0).nlaSolver, null);

      for (let i = 1; i <= 2; ++i) {
        kinsol = document.simulation(i).nlaSolver;

        assert.notStrictEqual(kinsol, null);
        assert.strictEqual(kinsol.maximumNumberOfIterations, MAXIMUM_NUMBER_OF_ITERATIONS);
      }

      assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), expectedSedml);

      loc.FileManager.instance().unmanage(file);
    }
  });

  test('Round trip with NLA algorithm and SED-ML namespace prefix', () => {
    // Check that an NLA solver is serialised with its simulation, even if the SED-ML namespace is also declared with a
    // prefix, be it before or after the default namespace.

    const ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n';
    const NAMESPACE = 'xmlns="http://sed-ml.org/sed-ml/level1/version4"';
    const PREFIXED_NAMESPACE = 'xmlns:sed="http://sed-ml.org/sed-ml/level1/version4"';
    const MAXIMUM_NUMBER_OF_ITERATIONS = 123;

    for (const namespaces of [PREFIXED_NAMESPACE + ' ' + NAMESPACE, NAMESPACE + ' ' + PREFIXED_NAMESPACE]) {
      let sedml = roundTripSedmlWithAlgorithm(ALGORITHM + nlaAlgorithm(MAXIMUM_NUMBER_OF_ITERATIONS));

      sedml = sedml.replace(NAMESPACE, namespaces);

      const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

      file.setContents(new TextEncoder().encode(sedml));

      const document = new loc.SedDocument(file);

      assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

      loc.FileManager.instance().unmanage(file);
    }
  });

  test('NLA algorithm and ignored element', () => {
    // Check that an NLA solver is loaded for the correct simulation, even if that simulation comes after an element
    // that is not a simulation and which is therefore ignored.

    const ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n';
    const LIST_OF_SIMULATIONS = '  <listOfSimulations>\n';
    const MAXIMUM_NUMBER_OF_ITERATIONS = 123;

    let sedml = roundTripSedmlWithAlgorithm(ALGORITHM + nlaAlgorithm(MAXIMUM_NUMBER_OF_ITERATIONS));

    sedml = sedml.replace(LIST_OF_SIMULATIONS, LIST_OF_SIMULATIONS + '    <unknown/>\n');

    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.simulationCount, 1);

    const kinsol = document.simulation(0).nlaSolver;

    assert.notStrictEqual(kinsol, null);
    assert.strictEqual(kinsol.maximumNumberOfIterations, MAXIMUM_NUMBER_OF_ITERATIONS);

    loc.FileManager.instance().unmanage(file);
  });

  test('NLA algorithm and no namespace', () => {
    // Check that an nlaAlgorithm element, or any of its descendants, that has no namespace is ignored.

    const ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n';
    const NLA_ALGORITHM = '      <nlaAlgorithm xmlns="" kisaoID="KISAO:0000282"/>\n';
    const LIST_OF_ALGORITHM_PARAMETERS = `      <nlaAlgorithm xmlns="https://opencor.ws/libopencor" kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters xmlns="">
          <algorithmParameter kisaoID="KISAO:0000486" value="123"/>
        </listOfAlgorithmParameters>
      </nlaAlgorithm>
`;
    const ALGORITHM_PARAMETER = `      <nlaAlgorithm xmlns="https://opencor.ws/libopencor" kisaoID="KISAO:0000282">
        <listOfAlgorithmParameters>
          <algorithmParameter xmlns="" kisaoID="KISAO:0000486" value="123"/>
        </listOfAlgorithmParameters>
      </nlaAlgorithm>
`;
    const DEFAULT_MAXIMUM_NUMBER_OF_ITERATIONS = 200;

    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(roundTripSedmlWithAlgorithm(ALGORITHM + NLA_ALGORITHM)));

    let document = new loc.SedDocument(file);

    assert.notStrictEqual(document.simulation(0).odeSolver, null);
    assert.strictEqual(document.simulation(0).nlaSolver, null);

    for (const nlaAlgorithm of [LIST_OF_ALGORITHM_PARAMETERS, ALGORITHM_PARAMETER]) {
      file.setContents(new TextEncoder().encode(roundTripSedmlWithAlgorithm(ALGORITHM + nlaAlgorithm)));

      document = new loc.SedDocument(file);

      const kinsol = document.simulation(0).nlaSolver;

      assert.notStrictEqual(kinsol, null);
      assert.strictEqual(kinsol.maximumNumberOfIterations, DEFAULT_MAXIMUM_NUMBER_OF_ITERATIONS);
    }

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with legacy NLA solver', () => {
    // Check that an unchanged legacy NLA solver is serialised as is and that a changed one gets serialised as an
    // nlaAlgorithm element, with the legacy NLA solver being removed from the annotation, which itself gets removed if
    // it becomes empty, and that the legacy NLA solver also gets removed if we don't have an NLA solver anymore.

    const ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n';
    const LEGACY_NLA_SOLVER = `        <nlaSolver xmlns="http://www.opencor.ws/" name="KINSOL">
          <solverProperty id="MaximumNumberOfIterations" value="123"/>
        </nlaSolver>
`;
    const OTHER_ANNOTATION = `        <test xmlns="https://opencor.ws/test">Some annotation.</test>
        <test xmlns="http://www.opencor.ws/">Some OpenCOR annotation.</test>
`;
    const NEW_MAXIMUM_NUMBER_OF_ITERATIONS = 369;

    for (const otherAnnotation of ['', OTHER_ANNOTATION]) {
      const sedml = roundTripSedmlWithAlgorithm(
        '      <annotation>\n' + LEGACY_NLA_SOLVER + otherAnnotation + '      </annotation>\n' + ALGORITHM
      );
      const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

      file.setContents(new TextEncoder().encode(sedml));

      const document = new loc.SedDocument(file);

      assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

      const simulation = document.simulation(0);
      const kinsol = simulation.nlaSolver;
      const annotation =
        otherAnnotation === '' ? '' : '      <annotation>\n' + otherAnnotation + '      </annotation>\n';

      kinsol.maximumNumberOfIterations = NEW_MAXIMUM_NUMBER_OF_ITERATIONS;

      assert.strictEqual(
        document.serialise(utils.RESOURCE_LOCATION),
        roundTripSedmlWithAlgorithm(annotation + ALGORITHM + nlaAlgorithm(NEW_MAXIMUM_NUMBER_OF_ITERATIONS))
      );

      simulation.nlaSolver = null;

      assert.strictEqual(
        document.serialise(utils.RESOURCE_LOCATION),
        roundTripSedmlWithAlgorithm(annotation + ALGORITHM)
      );

      loc.FileManager.instance().unmanage(file);
    }
  });

  test('Round trip with ignored legacy NLA solver', () => {
    // Check that a legacy NLA solver that is ignored, because there is an nlaAlgorithm element, is serialised as is
    // unless we don't have an NLA solver anymore, in which case it gets removed.

    const ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n';
    const ANNOTATION = `      <annotation>
        <nlaSolver xmlns="http://www.opencor.ws/" name="KINSOL">
          <solverProperty id="MaximumNumberOfIterations" value="77"/>
        </nlaSolver>
      </annotation>
`;
    const MAXIMUM_NUMBER_OF_ITERATIONS = 123;
    const NEW_MAXIMUM_NUMBER_OF_ITERATIONS = 369;

    const sedml = roundTripSedmlWithAlgorithm(ANNOTATION + ALGORITHM + nlaAlgorithm(MAXIMUM_NUMBER_OF_ITERATIONS));
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    const simulation = document.simulation(0);
    const kinsol = simulation.nlaSolver;

    kinsol.maximumNumberOfIterations = NEW_MAXIMUM_NUMBER_OF_ITERATIONS;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      roundTripSedmlWithAlgorithm(ANNOTATION + ALGORITHM + nlaAlgorithm(NEW_MAXIMUM_NUMBER_OF_ITERATIONS))
    );

    simulation.nlaSolver = null;

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), roundTripSedmlWithAlgorithm(ALGORITHM));

    loc.FileManager.instance().unmanage(file);
  });

  test('Ignored legacy NLA solver and ODE solver', () => {
    // Check that a legacy NLA solver that is ignored, because the algorithm is an NLA solver or because there is no
    // algorithm, is not used when loading a serialised document that has an ODE solver, but no NLA solver.

    const ANNOTATION = `      <annotation>
        <nlaSolver xmlns="http://www.opencor.ws/" name="KINSOL"/>
      </annotation>
`;
    const NLA_ALGORITHM = '      <algorithm kisaoID="KISAO:0000282"/>\n';

    for (const algorithm of ['', NLA_ALGORITHM]) {
      const sedml = roundTripSedmlWithAlgorithm(ANNOTATION + algorithm);
      const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

      file.setContents(new TextEncoder().encode(sedml));

      let document = new loc.SedDocument(file);

      assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

      let simulation = document.simulation(0);

      simulation.odeSolver = new loc.SolverCvode();
      simulation.nlaSolver = null;

      file.setContents(new TextEncoder().encode(document.serialise(utils.RESOURCE_LOCATION)));

      document = new loc.SedDocument(file);
      simulation = document.simulation(0);

      assert.notStrictEqual(simulation.odeSolver, null);
      assert.strictEqual(simulation.nlaSolver, null);

      loc.FileManager.instance().unmanage(file);
    }
  });

  test('Round trip with no legacy NLA solver', () => {
    // Check that an annotation that has no legacy NLA solver, be it empty or not, is serialised as is.

    const ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n';
    const EMPTY_ANNOTATION = '      <annotation/>\n';
    const OTHER_ANNOTATION = `      <annotation>
        <test xmlns="https://opencor.ws/test">Some annotation.</test>
      </annotation>
`;

    for (const annotation of [EMPTY_ANNOTATION, OTHER_ANNOTATION]) {
      const sedml = roundTripSedmlWithAlgorithm(annotation + ALGORITHM);
      const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

      file.setContents(new TextEncoder().encode(sedml));

      const document = new loc.SedDocument(file);

      assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

      loc.FileManager.instance().unmanage(file);
    }
  });

  test('Round trip with modified model changes', () => {
    const sedml = roundTripSedmlWithModel(
      'cellml_2.cellml',
      `      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="1"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;y&apos;]" newValue="2"/>
        <removeXML target="/cellml:model/cellml:component[@name=&apos;other&apos;]"/>
      </listOfChanges>
`
    );
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    const model = document.model(0);
    const change = model.change(0);

    change.variableName = 'w';
    change.newValue = '3';

    model.removeChange(model.change(1));
    model.addChange(new loc.SedChangeAttribute('main', 'z', '4'));

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      roundTripSedmlWithModel(
        'cellml_2.cellml',
        `      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;w&apos;]" newValue="3"/>
        <removeXML target="/cellml:model/cellml:component[@name=&apos;other&apos;]"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;z&apos;]" newValue="4"/>
      </listOfChanges>
`
      )
    );

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with reordered model changes', () => {
    // Check that the order of our changes is kept, with a change that we don't support being kept where it is.

    const sedml = roundTripSedmlWithModel(
      'cellml_2.cellml',
      `      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="1"/>
        <removeXML target="/cellml:model/cellml:component[@name=&apos;other&apos;]"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="2"/>
      </listOfChanges>
`
    );
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);
    const model = document.model(0);
    const change1 = model.change(0);
    const change2 = model.change(1);

    assert.strictEqual(model.removeAllChanges(), true);
    assert.strictEqual(model.addChange(change2), true);
    assert.strictEqual(model.addChange(new loc.SedChangeAttribute('main', 'x', '3')), true);
    assert.strictEqual(model.addChange(change1), true);

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      roundTripSedmlWithModel(
        'cellml_2.cellml',
        `      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="2"/>
        <removeXML target="/cellml:model/cellml:component[@name=&apos;other&apos;]"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="3"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="1"/>
      </listOfChanges>
`
      )
    );

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with model source', () => {
    // Check that a model source that still refers to the model, when resolved against the base path, is serialised as
    // is and that it is otherwise serialised relative to the base path.

    const sedml = roundTripSedmlWithModel('./cellml_2.cellml', '');
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);
    assert.strictEqual(
      document.serialise(utils.resourcePath('api')),
      roundTripSedmlWithModel('../cellml_2.cellml', '')
    );

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with model source and empty base path', () => {
    // Check that, without a base path, a relative model source is serialised as an absolute one, even if the model is
    // in the current working directory.
    // Note: our JavaScript bindings use a virtual file system, which current working directory is always "/".

    const modelFile = new loc.File('/cellml_2.cellml');

    modelFile.setContents(utils.fileContents(utils.resourcePath('cellml_2.cellml')));

    const file = new loc.File('/my_round_trip.sedml');

    file.setContents(new TextEncoder().encode(roundTripSedmlWithModel('cellml_2.cellml', '')));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(''), roundTripSedmlWithModel(`file://${modelFile.path}`, ''));

    loc.FileManager.instance().unmanage(file);
    loc.FileManager.instance().unmanage(modelFile);
  });

  test('Round trip with remote model source', () => {
    // Check that a model source that still refers to a remote model, when resolved against the base path, is serialised
    // as is and that it is otherwise serialised as the URL of the model (e.g. when it gets resolved to a local file).

    const cellmlFile = new loc.File('https://example.com/cellml_2.cellml');

    cellmlFile.setContents(utils.fileContents(utils.resourcePath('cellml_2.cellml')));

    const sedml = roundTripSedml(4);
    const file = new loc.File('https://example.com/my_round_trip.sedml');

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise('https://example.com/'), sedml);
    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      roundTripSedmlWithModel('https://example.com/cellml_2.cellml', '')
    );

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with data description source', () => {
    // Check that the source of a data description that still refers to the same file, when resolved against the base
    // path, is serialised as is and that it is otherwise serialised relative to the base path.

    const LIST_OF_MODELS = '  <listOfModels>\n';
    const LIST_OF_DATA_DESCRIPTIONS = `  <listOfDataDescriptions>
    <dataDescription id="dataDescription1" source="./data.csv"/>
    <dataDescription id="dataDescription2" source="https://example.com/data.csv"/>
    <dataDescription id="dataDescription3" source="urn:some:data"/>
    <dataDescription id="dataDescription4"/>
  </listOfDataDescriptions>
`;

    let sedml = roundTripSedml(4).replaceAll(LIST_OF_MODELS, LIST_OF_DATA_DESCRIPTIONS + LIST_OF_MODELS);
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    sedml = sedml.replaceAll('./data.csv', '../data.csv');
    sedml = sedml.replaceAll('"cellml_2.cellml"', '"../cellml_2.cellml"');

    assert.strictEqual(document.serialise(utils.resourcePath('api')), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with element namespaces', () => {
    // Check that the namespaces that are declared on an element other than the root element are serialised, including
    // when a prefix is bound to different namespaces, and that this is still the case when a simulation is modified and
    // a model is removed.

    const ROOT_NAMESPACE = ' xmlns:cellml="http://www.cellml.org/cellml/2.0#"';
    const MODEL_END = '    </model>\n';
    const CHANGES_AND_MODEL_END = `      <listOfChanges>
        <changeAttribute xmlns:cellml="http://www.cellml.org/cellml/2.0#" id="change" target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;sigma&apos;]/@initial_value" newValue="123"/>
      </listOfChanges>
    </model>
`;
    const VARIABLE = `        <variable id="variable" target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;t&apos;]" taskReference="task"/>
`;
    const VARIABLES = `        <variable xmlns:cellml="http://www.cellml.org/cellml/2.0#" xmlns:other="https://example.com/?a=1&amp;b=2" id="variable" target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;t&apos;]" taskReference="task"/>
        <variable xmlns:cellml="http://www.cellml.org/cellml/1.1#" id="variable2" metaid="metaVariable2" target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" taskReference="task"/>
`;

    let sedml = roundTripSedml(4).replaceAll(ROOT_NAMESPACE, '');

    sedml = sedml.replaceAll(MODEL_END, CHANGES_AND_MODEL_END);
    sedml = sedml.replaceAll(VARIABLE, VARIABLES);

    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    document.simulation(0).outputEndTime = 100.0;

    assert.strictEqual(document.removeModel(document.model(0)), true);

    sedml = sedml.replaceAll('outputEndTime="50"', 'outputEndTime="100"');

    const listOfModelsPos = sedml.indexOf('  <listOfModels>');

    sedml = sedml.slice(0, listOfModelsPos) + sedml.slice(sedml.indexOf('  <listOfSimulations>'));

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with modified ids', () => {
    // Check that modified ids, including swapped ones, are serialised along with the references to them.

    let sedml = roundTripSedml(4);
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);
    const model = document.model(0);
    const simulation = document.simulation(0);

    model.id = 'temporary';
    simulation.id = 'model';
    model.id = 'simulation';
    document.task(0).id = 'myTask';

    sedml = sedml.replaceAll('model id="model"', 'model id="simulation"');
    sedml = sedml.replaceAll('uniformTimeCourse id="simulation"', 'uniformTimeCourse id="model"');
    sedml = sedml.replaceAll(
      'task id="task" modelReference="model" simulationReference="simulation"',
      'task id="myTask" modelReference="simulation" simulationReference="model"'
    );
    sedml = sedml.replaceAll('taskReference="task"', 'taskReference="myTask"');

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with derived model', () => {
    // Check that the source of a model that is derived from another model is serialised as is, whatever the base path,
    // and that it still refers to that other model if the id of that other model gets modified.

    const MODEL_END = '    </model>\n';

    let sedml = roundTripSedml(4).replaceAll(
      MODEL_END,
      MODEL_END +
        `    <model id="derivedModel" language="urn:sedml:language:cellml" source="#model"/>
    <model id="modelWithNoSource" language="urn:sedml:language:cellml"/>
`
    );
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);
    assert.strictEqual(
      document.serialise(utils.resourcePath('api')),
      sedml.replaceAll('"cellml_2.cellml"', '"../cellml_2.cellml"')
    );

    document.model(0).id = 'myModel';

    sedml = sedml.replaceAll('"model"', '"myModel"');
    sedml = sedml.replaceAll('"#model"', '"#myModel"');

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with derived model using bare id', () => {
    // Check that the source of a model that is derived from another model using the bare id of that other model (i.e.
    // "model" rather than "#model"), as is the case in SED-ML L1V1 to L1V3, is serialised as is, whatever the base
    // path, and that it still refers to that other model if the id of that other model gets modified. On the other
    // hand, a source that is the id of its own model or that is not the id of a model is a file name.

    const MODEL_END = '    </model>\n';

    for (let version = 1; version <= 3; ++version) {
      let sedml = roundTripSedml(version).replaceAll(
        MODEL_END,
        MODEL_END +
          `    <model id="derivedModel" language="urn:sedml:language:cellml" source="model"/>
    <model id="otherModel" language="urn:sedml:language:cellml" source="otherModel"/>
    <model id="yetAnotherModel" language="urn:sedml:language:cellml" source="unknownModel"/>
`
      );
      const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

      file.setContents(new TextEncoder().encode(sedml));

      const document = new loc.SedDocument(file);
      let apiSedml = sedml.replaceAll('"cellml_2.cellml"', '"../cellml_2.cellml"');

      apiSedml = apiSedml.replaceAll('source="otherModel"', 'source="../otherModel"');
      apiSedml = apiSedml.replaceAll('"unknownModel"', '"../unknownModel"');

      assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);
      assert.strictEqual(document.serialise(utils.resourcePath('api')), apiSedml);

      document.model(0).id = 'myModel';
      document.model(2).id = 'myOtherModel';

      sedml = sedml.replaceAll('"model"', '"myModel"');
      sedml = sedml.replaceAll('id="otherModel"', 'id="myOtherModel"');

      assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

      loc.FileManager.instance().unmanage(file);
    }
  });

  test('Round trip with invalid id', () => {
    // Check that an invalid id, which we couldn't use, is serialised as is unless it gets modified.

    const sedml = roundTripSedml(4).replaceAll('"model"', '"my model"');
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    document.model(0).id = 'myModel';

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml.replaceAll('"my model"', '"myModel"'));

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with added objects', () => {
    // Check that added models, simulations, and tasks are serialised.

    let sedml = roundTripSedml(4);
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);
    const model = new loc.SedModel(document, document.model(0).file);
    const uniformTimeCourse = new loc.SedUniformTimeCourse(document);

    model.addChange(new loc.SedChangeAttribute('main', 'x', '1'));

    uniformTimeCourse.odeSolver = new loc.SolverForwardEuler();

    document.addModel(model);
    document.addSimulation(uniformTimeCourse);
    document.addSimulation(new loc.SedOneStep(document));
    document.addSimulation(new loc.SedSteadyState(document));
    document.addSimulation(new loc.SedAnalysis(document));
    document.addTask(new loc.SedTask(document, model, uniformTimeCourse));

    sedml = sedml.replaceAll(
      '    </model>\n  </listOfModels>',
      `    </model>
    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml">
      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;x&apos;]" newValue="1"/>
      </listOfChanges>
    </model>
  </listOfModels>`
    );
    sedml = sedml.replaceAll(
      '    </uniformTimeCourse>\n  </listOfSimulations>',
      `    </uniformTimeCourse>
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
  </listOfSimulations>`
    );
    sedml = sedml.replaceAll(
      'simulationReference="simulation"/>\n  </listOfTasks>',
      `simulationReference="simulation"/>
    <task id="task2" modelReference="model1" simulationReference="simulation1"/>
  </listOfTasks>`
    );

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with reordered objects', () => {
    // Check that the order of our models, simulations, and tasks is kept, including when a simulation needs an
    // nlaAlgorithm element.

    const LIST_OF_MODELS = '  <listOfModels>\n';
    const LIST_OF_SIMULATIONS = '  <listOfSimulations>\n';
    const LIST_OF_TASKS = '  <listOfTasks>\n';
    const ALGORITHM = '      <algorithm kisaoID="KISAO:0000019"/>\n';
    const MAXIMUM_NUMBER_OF_ITERATIONS = 123;

    let sedml = roundTripSedml(4);
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);
    const model = document.model(0);
    const simulation = document.simulation(0);
    const task = document.task(0);
    const newModel = new loc.SedModel(document, model.file);
    const newSimulation = new loc.SedSteadyState(document);
    const kinsol = new loc.SolverKinsol();

    kinsol.maximumNumberOfIterations = MAXIMUM_NUMBER_OF_ITERATIONS;

    simulation.nlaSolver = kinsol;

    assert.strictEqual(document.addModel(newModel), true);
    assert.strictEqual(document.removeModel(model), true);
    assert.strictEqual(document.addModel(model), true);
    assert.strictEqual(document.addSimulation(newSimulation), true);
    assert.strictEqual(document.removeSimulation(simulation), true);
    assert.strictEqual(document.addSimulation(simulation), true);
    assert.strictEqual(document.addTask(new loc.SedTask(document, newModel, newSimulation)), true);
    assert.strictEqual(document.removeTask(task), true);
    assert.strictEqual(document.addTask(task), true);

    sedml = sedml.replaceAll(
      LIST_OF_MODELS,
      LIST_OF_MODELS + '    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n'
    );
    sedml = sedml.replaceAll(LIST_OF_SIMULATIONS, LIST_OF_SIMULATIONS + '    <steadyState id="simulation1"/>\n');
    sedml = sedml.replaceAll(ALGORITHM, ALGORITHM + nlaAlgorithm(MAXIMUM_NUMBER_OF_ITERATIONS));
    sedml = sedml.replaceAll(
      LIST_OF_TASKS,
      LIST_OF_TASKS + '    <task id="task2" modelReference="model1" simulationReference="simulation1"/>\n'
    );

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with removed objects', () => {
    // Check that removed models, simulations, and tasks are not serialised anymore, but that the libSEDML objects that
    // reference them are kept as is.

    let sedml = roundTripSedml(4);
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.removeTask(document.task(0)), true);
    assert.strictEqual(document.removeSimulation(document.simulation(0)), true);
    assert.strictEqual(document.removeModel(document.model(0)), true);

    sedml = sedml.replaceAll(
      `  <listOfModels>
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
`,
      ''
    );

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with modified task', () => {
    // Check that the model and simulation references of a modified task are serialised.

    let sedml = roundTripSedml(4);
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);
    const task = document.task(0);
    const model = new loc.SedModel(document, document.model(0).file);

    document.addModel(model);

    task.model = model;
    task.simulation = null;

    sedml = sedml.replaceAll(
      '    </model>\n  </listOfModels>',
      `    </model>
    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
  </listOfModels>`
    );
    sedml = sedml.replaceAll(
      '<task id="task" modelReference="model" simulationReference="simulation"/>',
      '<task id="task" modelReference="model1"/>'
    );

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with implicit task', () => {
    // Check that the task that we create when there is no task to populate it from is only serialised once it has been
    // modified and not anymore once it has been removed.

    const sedml = roundTripSedml(4).replaceAll(
      `  <listOfTasks>
    <task id="task" modelReference="model" simulationReference="simulation"/>
  </listOfTasks>
`,
      ''
    );
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    const task = document.task(0);

    task.id = 'myTask';

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      sedml.replaceAll(
        '  <listOfDataGenerators>',
        `  <listOfTasks>
    <task id="myTask" modelReference="model" simulationReference="simulation"/>
  </listOfTasks>
  <listOfDataGenerators>`
      )
    );

    assert.strictEqual(document.removeTask(task), true);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with modified implicit task', () => {
    // Check that the task that we create when there is no task to populate it from is serialised once its model or its
    // simulation has been modified.

    const sedml = roundTripSedml(4).replaceAll(
      `  <listOfTasks>
    <task id="task" modelReference="model" simulationReference="simulation"/>
  </listOfTasks>
`,
      ''
    );
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);
    const task = document.task(0);

    task.simulation = null;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      sedml.replaceAll(
        '  <listOfDataGenerators>',
        `  <listOfTasks>
    <task id="task1" modelReference="model"/>
  </listOfTasks>
  <listOfDataGenerators>`
      )
    );

    task.model = null;
    task.simulation = document.simulation(0);

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      sedml.replaceAll(
        '  <listOfDataGenerators>',
        `  <listOfTasks>
    <task id="task1" simulationReference="simulation"/>
  </listOfTasks>
  <listOfDataGenerators>`
      )
    );

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with implicit task and added objects', () => {
    // Check that the task that we create when there is no task to populate it from is also serialised once a model, a
    // simulation, or a task has been added to the document and not anymore once it has been removed.

    const MODELS_END = '  </listOfModels>\n';
    const NEW_MODEL = '    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n';
    const SIMULATIONS_END = '  </listOfSimulations>\n';
    const NEW_SIMULATION = '    <steadyState id="simulation1"/>\n';
    const TASKS_START = '  <listOfTasks>\n';
    const TASKS_END = '  </listOfTasks>\n';
    const IMPLICIT_TASK = '    <task id="task1" modelReference="model" simulationReference="simulation"/>\n';
    const NEW_TASK = '    <task id="task2" modelReference="model" simulationReference="simulation1"/>\n';

    const sedml = roundTripSedml(4).replaceAll(
      `  <listOfTasks>
    <task id="task" modelReference="model" simulationReference="simulation"/>
  </listOfTasks>
`,
      ''
    );
    const sedmlWithTask = sedml.replaceAll(SIMULATIONS_END, SIMULATIONS_END + TASKS_START + IMPLICIT_TASK + TASKS_END);
    const sedmlWithSimulation = sedmlWithTask.replaceAll(SIMULATIONS_END, NEW_SIMULATION + SIMULATIONS_END);
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);
    const model = new loc.SedModel(document, document.model(0).file);

    assert.strictEqual(document.addModel(model), true);

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      sedmlWithTask.replaceAll(MODELS_END, NEW_MODEL + MODELS_END)
    );

    assert.strictEqual(document.removeModel(model), true);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    const simulation = new loc.SedSteadyState(document);

    assert.strictEqual(document.addSimulation(simulation), true);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedmlWithSimulation);

    const task = new loc.SedTask(document, document.model(0), simulation);

    assert.strictEqual(document.addTask(task), true);

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      sedmlWithSimulation.replaceAll(TASKS_END, NEW_TASK + TASKS_END)
    );

    assert.strictEqual(document.removeSimulation(simulation), true);

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      sedmlWithTask.replaceAll(TASKS_END, NEW_TASK + TASKS_END)
    );

    assert.strictEqual(document.removeTask(task), true);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with task referencing removed objects', () => {
    // Check that a task references a model or a simulation that is not in the document anymore using the id of the
    // libSEDML object to which it was linked, if any, or using its own id, otherwise.

    let sedml = roundTripSedml(4);
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);
    const task = document.task(0);
    const model = new loc.SedModel(document, document.model(0).file);

    document.addModel(model);

    task.model = model;

    assert.strictEqual(document.removeModel(model), true);
    assert.strictEqual(document.removeSimulation(document.simulation(0)), true);

    sedml = sedml.replaceAll(
      `  <listOfSimulations>
    <uniformTimeCourse id="simulation" initialTime="0" outputStartTime="0" outputEndTime="50" numberOfSteps="50000">
      <algorithm kisaoID="KISAO:0000019"/>
    </uniformTimeCourse>
  </listOfSimulations>
`,
      ''
    );
    sedml = sedml.replaceAll(
      '<task id="task" modelReference="model" simulationReference="simulation"/>',
      '<task id="task" modelReference="model1" simulationReference="simulation"/>'
    );

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with several tasks', () => {
    // Check that our task is linked to the task that references our model and simulation, even if it is not the first
    // task, and that only that task is not serialised anymore once our task has been removed.

    const TASK = '    <task id="task" modelReference="model" simulationReference="simulation"/>\n';
    const OTHER_TASK = '    <task id="otherTask" modelReference="otherModel" simulationReference="simulation"/>\n';

    const sedml = roundTripSedml(4).replaceAll(TASK, OTHER_TASK + TASK);
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    assert.strictEqual(document.removeTask(document.task(0)), true);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml.replaceAll(TASK, ''));

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with unmodelled ids', () => {
    // Check that the id of an element that we don't model (e.g. an ignored model, a task, a data generator, or an
    // output) is not given to an added object, be it by us or by the user.

    const MODEL_END = '    </model>\n';
    const IGNORED_MODEL =
      '    <model id="model1" language="urn:sedml:language:cellml" source="urn:miriam:biomodels.db:BIOMD0000000012"/>\n';
    const NEW_MODEL = '    <model id="model2" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n';
    const TASK = '    <task id="task" modelReference="model" simulationReference="simulation"/>\n';
    const OTHER_TASK = '    <task id="task1" modelReference="otherModel" simulationReference="simulation"/>\n';
    const NEW_TASK = '    <task id="task2" modelReference="model2" simulationReference="simulation"/>\n';

    let sedml = roundTripSedml(4).replaceAll(MODEL_END, MODEL_END + IGNORED_MODEL);

    sedml = sedml.replaceAll(TASK, TASK + OTHER_TASK);

    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);
    const model = new loc.SedModel(document, document.model(0).file);
    const task = new loc.SedTask(document, model, document.simulation(0));

    assert.strictEqual(model.id, 'model2');
    assert.strictEqual(task.id, 'task2');

    for (const id of ['model1', 'task', 'task1', 'dataGenerator', 'variable', 'report', 'dataSet']) {
      assert.strictEqual(model.isDuplicateId(id), true);
      assert.throws(
        () => {
          model.id = id;
        },
        { name: 'RangeError', message: 'The id is already used.' }
      );
      assert.strictEqual(model.id, 'model2');
    }

    assert.strictEqual(document.addModel(model), true);
    assert.strictEqual(document.addTask(task), true);

    sedml = sedml.replaceAll(IGNORED_MODEL, IGNORED_MODEL + NEW_MODEL);
    sedml = sedml.replaceAll(OTHER_TASK, OTHER_TASK + NEW_TASK);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with implicit task and unmodelled id', () => {
    // Check that the task that we create when there is no task to populate it from is not given the id of a task that
    // we don't model.

    const TASK = '    <task id="task" modelReference="model" simulationReference="simulation"/>\n';
    const OTHER_TASK = '    <task id="task1" modelReference="otherModel" simulationReference="simulation"/>\n';
    const NEW_TASK = '    <task id="task2" modelReference="model"/>\n';

    const sedml = roundTripSedml(4).replaceAll(TASK, OTHER_TASK);
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);
    const task = document.task(0);

    assert.strictEqual(task.id, 'task2');
    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    task.simulation = null;

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      sedml.replaceAll(OTHER_TASK, OTHER_TASK + NEW_TASK)
    );

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with linked task id', () => {
    // Check that the id of the task to which our task is linked can only be given to our task, even though our task has
    // another id.

    const sedml = roundTripSedml(4);
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);
    const task = document.task(0);
    const otherTask = new loc.SedTask(document, document.model(0), document.simulation(0));

    assert.strictEqual(task.id, 'task1');
    assert.strictEqual(otherTask.isDuplicateId('task'), true);
    assert.throws(
      () => {
        otherTask.id = 'task';
      },
      { name: 'RangeError', message: 'The id is already used.' }
    );
    assert.strictEqual(task.isDuplicateId('task'), false);

    task.id = 'task';

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with duplicate ids', () => {
    // Check that a duplicate id, which we couldn't use, cannot be given to another object for as long as it is
    // serialised as is, i.e. until the object to which it belongs is given another id.

    const MODEL_END = '    </model>\n';
    const DUPLICATE_MODEL = '    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n';
    const SIMULATION_END = '    </uniformTimeCourse>\n';
    const DUPLICATE_SIMULATION = '    <steadyState id="simulation"/>\n';

    let sedml = roundTripSedml(4).replaceAll(MODEL_END, MODEL_END + DUPLICATE_MODEL);

    sedml = sedml.replaceAll(SIMULATION_END, SIMULATION_END + DUPLICATE_SIMULATION);

    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);
    const model = new loc.SedModel(document, document.model(0).file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    document.model(0).id = 'myModel';
    document.simulation(0).id = 'mySimulation';

    for (const id of ['model', 'simulation']) {
      assert.strictEqual(model.isDuplicateId(id), true);
      assert.throws(
        () => {
          model.id = id;
        },
        { name: 'RangeError', message: 'The id is already used.' }
      );
    }

    document.model(1).id = 'otherModel';
    document.simulation(1).id = 'otherSimulation';

    for (const id of ['model', 'simulation']) {
      assert.strictEqual(model.isDuplicateId(id), false);

      model.id = id;
    }

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with renamed duplicate ids', () => {
    // Check that renaming an object that has a duplicate id only renames the references to that id if that object is
    // the first one, of its type, to have that id.

    const MODEL_END = '    </model>\n';
    const DUPLICATE_MODEL = `    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
    <model id="derivedModel" language="urn:sedml:language:cellml" source="#model"/>
`;
    const SIMULATION_END = '    </uniformTimeCourse>\n';
    const DUPLICATE_SIMULATION = '    <steadyState id="simulation"/>\n';

    let sedml = roundTripSedml(4).replaceAll(MODEL_END, MODEL_END + DUPLICATE_MODEL);

    sedml = sedml.replaceAll(SIMULATION_END, SIMULATION_END + DUPLICATE_SIMULATION);

    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    document.model(1).id = 'otherModel';
    document.simulation(1).id = 'otherSimulation';

    sedml = sedml.replaceAll(
      'id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>',
      'id="otherModel" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>'
    );
    sedml = sedml.replaceAll('steadyState id="simulation"', 'steadyState id="otherSimulation"');

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    document.model(0).id = 'myModel';
    document.simulation(0).id = 'mySimulation';

    sedml = sedml.replaceAll('"model"', '"myModel"');
    sedml = sedml.replaceAll('"#model"', '"#myModel"');
    sedml = sedml.replaceAll('"simulation"', '"mySimulation"');

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with renamed duplicate ids of different types', () => {
    // Check that renaming an object that has the same id as an object of another type only renames the references to an
    // object of its type.

    const MODEL_END = '    </model>\n';
    const OTHER_MODEL = '    <model id="otherModel" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n';

    let sedml = roundTripSedml(4).replaceAll(MODEL_END, MODEL_END + OTHER_MODEL);

    sedml = sedml.replaceAll('"simulation"', '"model"');
    sedml = sedml.replaceAll('variable id="variable"', 'variable id="model"');
    sedml = sedml.replaceAll('<ci> variable </ci>', '<ci> model </ci>');

    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    document.simulation(0).id = 'mySimulation';

    sedml = sedml.replaceAll('uniformTimeCourse id="model"', 'uniformTimeCourse id="mySimulation"');
    sedml = sedml.replaceAll('simulationReference="model"', 'simulationReference="mySimulation"');

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    document.model(0).id = 'myModel';

    sedml = sedml.replaceAll('<model id="model"', '<model id="myModel"');
    sedml = sedml.replaceAll('modelReference="model"', 'modelReference="myModel"');

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with renamed missing id', () => {
    // Check that giving an id to an object that has none doesn't rename any reference, be it a missing one or not.

    const sedml = roundTripSedml(4).replaceAll('<model id="model"', '<model');
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    document.model(0).id = 'myModel';

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml.replaceAll('<model', '<model id="myModel"'));

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with task referencing unusable ids', () => {
    // Check that a model or a simulation that has a missing or an invalid id is given one when a new task references
    // it, but that it is otherwise serialised as is.

    const TASK = '    <task id="task" modelReference="model" simulationReference="simulation"/>\n';
    const IMPLICIT_TASK = '    <task id="task1" modelReference="model1" simulationReference="simulation1"/>\n';
    const NEW_TASK = '    <task id="myTask" modelReference="model1" simulationReference="simulation1"/>\n';

    for (const id of ['', ' id="my id"']) {
      let sedml = roundTripSedml(4).replaceAll('<model id="model"', `<model${id}`);

      sedml = sedml.replaceAll('<uniformTimeCourse id="simulation"', `<uniformTimeCourse${id}`);

      const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

      file.setContents(new TextEncoder().encode(sedml));

      const document = new loc.SedDocument(file);
      const task = new loc.SedTask(document, document.model(0), document.simulation(0));

      assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

      assert.strictEqual(document.addTask(task), true);
      task.id = 'myTask';

      sedml = sedml.replaceAll(`<model${id} language`, '<model id="model1" language');
      sedml = sedml.replaceAll(
        `<uniformTimeCourse${id} initialTime`,
        '<uniformTimeCourse id="simulation1" initialTime'
      );
      sedml = sedml.replaceAll(TASK, TASK + IMPLICIT_TASK + NEW_TASK);

      assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

      loc.FileManager.instance().unmanage(file);
    }
  });

  test('Round trip with task referencing missing ids and unmodelled ids', () => {
    // Check that a model or a simulation that has no id is not given the id of another element (e.g. a task, a data
    // generator, or an output), so that its id is unique once a new task references it.

    const TASK = '    <task id="model1" modelReference="model" simulationReference="simulation"/>\n';
    const IMPLICIT_TASK = '    <task id="task1" modelReference="model3" simulationReference="simulation2"/>\n';
    const NEW_TASK = '    <task id="myTask" modelReference="model3" simulationReference="simulation2"/>\n';

    let sedml = roundTripSedml(4).replaceAll('<model id="model"', '<model');

    sedml = sedml.replaceAll('<uniformTimeCourse id="simulation"', '<uniformTimeCourse');
    sedml = sedml.replaceAll('"task"', '"model1"');
    sedml = sedml.replaceAll('"dataGenerator"', '"model2"');
    sedml = sedml.replaceAll('"report"', '"simulation1"');

    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);
    const task = new loc.SedTask(document, document.model(0), document.simulation(0));

    assert.strictEqual(document.model(0).id, 'model3');
    assert.strictEqual(document.simulation(0).id, 'simulation2');
    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    assert.strictEqual(document.addTask(task), true);
    task.id = 'myTask';

    sedml = sedml.replaceAll('<model language', '<model id="model3" language');
    sedml = sedml.replaceAll('<uniformTimeCourse initialTime', '<uniformTimeCourse id="simulation2" initialTime');
    sedml = sedml.replaceAll(TASK, TASK + IMPLICIT_TASK + NEW_TASK);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with linked task id that we would give', () => {
    // Check that our task has the id of the task to which it is linked, if that id is the one that we would give it.

    const sedml = roundTripSedml(4).replaceAll('"task"', '"task1"');
    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(sedml));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.task(0).id, 'task1');
    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with task referencing duplicate ids', () => {
    // Check that a model or a simulation that has a duplicate id is given a unique one when a new task references an
    // object that has that id, so that the task references the correct object, whatever the order of the objects.

    const LIST_OF_MODELS = '  <listOfModels>\n';
    const MODEL = `    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml">
      <notes>
        <p xmlns="http://www.w3.org/1999/xhtml">Some model notes.</p>
      </notes>
    </model>
`;
    const DUPLICATE_MODEL = '    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n';
    const RENAMED_DUPLICATE_MODEL =
      '    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n';
    const SIMULATION_END = '    </uniformTimeCourse>\n';
    const DUPLICATE_SIMULATION = '    <steadyState id="simulation"/>\n';
    const RENAMED_DUPLICATE_SIMULATION = '    <steadyState id="simulation1"/>\n';
    const OTHER_SIMULATION = '    <steadyState id="otherSimulation"/>\n';
    const TASK = '    <task id="task" modelReference="model" simulationReference="simulation"/>\n';
    const NEW_TASK = '    <task id="task1" modelReference="model" simulationReference="simulation"/>\n';
    const OTHER_NEW_TASK = '    <task id="task2" modelReference="model1" simulationReference="simulation1"/>\n';

    let originalSedml = roundTripSedml(4).replaceAll(MODEL, MODEL + DUPLICATE_MODEL);

    originalSedml = originalSedml.replaceAll(SIMULATION_END, SIMULATION_END + DUPLICATE_SIMULATION + OTHER_SIMULATION);

    const file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(originalSedml));

    const document = new loc.SedDocument(file);
    const model = document.model(0);
    const task = new loc.SedTask(document, model, document.simulation(0));
    const otherTask = new loc.SedTask(document, document.model(1), document.simulation(1));

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), originalSedml);

    assert.strictEqual(document.addTask(task), true);

    let sedml = originalSedml.replaceAll(DUPLICATE_MODEL, RENAMED_DUPLICATE_MODEL);

    sedml = sedml.replaceAll(DUPLICATE_SIMULATION, RENAMED_DUPLICATE_SIMULATION);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml.replaceAll(TASK, TASK + NEW_TASK));

    assert.strictEqual(document.removeTask(task), true);
    assert.strictEqual(document.addTask(otherTask), true);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml.replaceAll(TASK, TASK + OTHER_NEW_TASK));

    assert.strictEqual(document.removeModel(model), true);
    assert.strictEqual(document.addModel(model), true);
    assert.strictEqual(document.addTask(task), true);

    sedml = sedml.replaceAll(RENAMED_DUPLICATE_MODEL, '');
    sedml = sedml.replaceAll(LIST_OF_MODELS, LIST_OF_MODELS + RENAMED_DUPLICATE_MODEL);

    assert.strictEqual(
      document.serialise(utils.RESOURCE_LOCATION),
      sedml.replaceAll(TASK, TASK + OTHER_NEW_TASK + NEW_TASK)
    );

    loc.FileManager.instance().unmanage(file);
  });

  test('Round trip with reordered duplicate ids', () => {
    // Check that the existing references to a duplicate id still refer to the same object, i.e. the first one that has
    // that id, once the objects have been reordered or that first object has been removed.

    const MODEL = `    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml">
      <notes>
        <p xmlns="http://www.w3.org/1999/xhtml">Some model notes.</p>
      </notes>
    </model>
`;
    const DUPLICATE_MODEL = '    <model id="model" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n';
    const RENAMED_DUPLICATE_MODEL =
      '    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>\n';
    const SIMULATION = `    <uniformTimeCourse id="simulation" initialTime="0" outputStartTime="0" outputEndTime="50" numberOfSteps="50000">
      <algorithm kisaoID="KISAO:0000019"/>
    </uniformTimeCourse>
`;
    const DUPLICATE_SIMULATION = '    <steadyState id="simulation"/>\n';
    const RENAMED_DUPLICATE_SIMULATION = '    <steadyState id="simulation1"/>\n';

    let originalSedml = roundTripSedml(4).replaceAll(MODEL, MODEL + DUPLICATE_MODEL);

    originalSedml = originalSedml.replaceAll(SIMULATION, SIMULATION + DUPLICATE_SIMULATION);

    let file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(originalSedml));

    let document = new loc.SedDocument(file);
    let model = document.model(0);
    const simulation = document.simulation(0);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), originalSedml);

    assert.strictEqual(document.removeModel(model), true);
    assert.strictEqual(document.addModel(model), true);
    assert.strictEqual(document.removeSimulation(simulation), true);
    assert.strictEqual(document.addSimulation(simulation), true);

    let sedml = originalSedml.replaceAll(MODEL + DUPLICATE_MODEL, RENAMED_DUPLICATE_MODEL + MODEL);

    sedml = sedml.replaceAll(SIMULATION + DUPLICATE_SIMULATION, RENAMED_DUPLICATE_SIMULATION + SIMULATION);

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    assert.strictEqual(document.removeModel(model), true);
    assert.strictEqual(document.removeSimulation(simulation), true);

    sedml = sedml.replaceAll(MODEL, '');
    sedml = sedml.replaceAll(SIMULATION, '');

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);

    // Check that this is also the case when the duplicate id is not a valid SED-ML identifier, in which case it is the
    // first object that is given a unique id.

    originalSedml = originalSedml.replaceAll('"model"', '"my model"');
    file = new loc.File(utils.resourcePath('my_round_trip.sedml'));

    file.setContents(new TextEncoder().encode(originalSedml));

    document = new loc.SedDocument(file);
    model = document.model(0);

    assert.strictEqual(document.removeModel(model), true);
    assert.strictEqual(document.addModel(model), true);

    sedml = originalSedml.replaceAll(
      (MODEL + DUPLICATE_MODEL).replaceAll('"model"', '"my model"'),
      DUPLICATE_MODEL.replaceAll('"model"', '"my model"') + MODEL.replaceAll('"model"', '"model1"')
    );
    sedml = sedml.replaceAll('modelReference="my model"', 'modelReference="model1"');

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    loc.FileManager.instance().unmanage(file);
  });

  test('OMEX file with SED-ML master file', () => {
    // Check that the source of a model in an OMEX file is, by default, serialised relative to the master file of that
    // OMEX file, which is here in a folder of its own.

    const SEDML = `<?xml version="1.0" encoding="UTF-8"?>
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
`;

    const file = new loc.File(utils.resourcePath('api/sed/serialise/master_file_in_folder.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.hasIssues, false);
    assert.strictEqual(document.serialise(), SEDML);

    assert.strictEqual(document.addModel(new loc.SedModel(document, file.childFile(1))), true);

    const sedml = SEDML.replaceAll(
      'source="../models/model.cellml"/>',
      `source="../models/model.cellml"/>
    <model id="model1" language="urn:sedml:language:cellml" source="../models/model.cellml"/>`
    );

    assert.strictEqual(document.serialise(), sedml);

    // Check that a given base path is still used.

    assert.strictEqual(
      document.serialise(utils.resourcePath('api/sed/serialise')),
      sedml.replaceAll('../models/model.cellml', 'master_file_in_folder.omex.contents/models/model.cellml')
    );
  });

  test('OMEX file with CellML master file', () => {
    // Check that the source of a model in an OMEX file is, by default, serialised relative to the master file of that
    // OMEX file, even when that master file is a CellML file.

    const file = new loc.File(utils.resourcePath('api/sed/cellml_file_as_master_file.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.serialise(), cvodeExpectedSerialisation('cellml_2.cellml'));
  });

  test('OMEX file with external model', () => {
    // Check that the source of a model that is not located within the OMEX file from which a document was created is,
    // by default, absolute, so that it is still valid once the OMEX file has been saved somewhere else.

    const externalFile = new loc.File(utils.resourcePath('cellml_2.cellml'));

    externalFile.setContents(utils.fileContents(externalFile.path));

    const externalSource = `file://${externalFile.path}`;
    let file = new loc.File(utils.resourcePath('api/sed/serialise/master_file_in_folder.omex'));

    file.setContents(utils.fileContents(file.path));

    let document = new loc.SedDocument(file);
    let sedml = document.serialise();

    assert.strictEqual(document.addModel(new loc.SedModel(document, externalFile)), true);

    sedml = sedml.replaceAll(
      'source="../models/model.cellml"/>',
      `source="../models/model.cellml"/>
    <model id="model1" language="urn:sedml:language:cellml" source="${externalSource}"/>`
    );

    assert.strictEqual(document.serialise(), sedml);

    // Check that a given base path is still used.

    sedml = sedml.replaceAll(
      '../models/model.cellml',
      'api/sed/serialise/master_file_in_folder.omex.contents/models/model.cellml'
    );
    sedml = sedml.replaceAll(externalSource, 'cellml_2.cellml');

    assert.strictEqual(document.serialise(utils.RESOURCE_LOCATION), sedml);

    // Check that the external model can still be found once the OMEX file has been saved somewhere else.

    const savedFile = new loc.File(utils.resourcePath('some/other/folder/saved.omex'));

    savedFile.setContents(file.omexContents(document));

    let savedDocument = new loc.SedDocument(savedFile);

    assert.strictEqual(savedDocument.hasIssues, false);
    assert.strictEqual(savedDocument.modelCount, 2);
    assert.strictEqual(savedDocument.model(1).file.path, externalFile.path);

    // Check that this is also the case when the master file of the OMEX file is a CellML file.

    file = new loc.File(utils.resourcePath('api/sed/cellml_file_as_master_file.omex'));

    file.setContents(utils.fileContents(file.path));

    document = new loc.SedDocument(file);

    assert.strictEqual(document.removeModel(document.model(0)), true);
    assert.strictEqual(document.addModel(new loc.SedModel(document, externalFile)), true);

    savedFile.setContents(file.omexContents(document));

    savedDocument = new loc.SedDocument(savedFile);

    assert.strictEqual(savedDocument.hasIssues, false);
    assert.strictEqual(savedDocument.modelCount, 1);
    assert.strictEqual(savedDocument.model(0).file.path, externalFile.path);
  });
});
