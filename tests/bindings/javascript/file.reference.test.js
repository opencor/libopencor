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
import test from 'node:test';

import libOpenCOR from './libopencor.js';
import * as utils from './utils.js';

const loc = await libOpenCOR();

test.describe('File reference tests', () => {
  test.beforeEach(() => {
    loc.FileManager.instance().reset();
  });

  // Note: there is no file system in WebAssembly, so a file can only be retrieved if it is managed and has some
  //       contents, hence we create a file and set its contents for every file that must be retrievable.

  function sedmlContents(modelSources) {
    let models = '';

    for (let i = 0; i < modelSources.length; ++i) {
      models += `        <model id="model${i + 1}" language="urn:sedml:language:cellml" source="${modelSources[i]}"/>\n`;
    }

    return new TextEncoder().encode(`<?xml version='1.0' encoding='UTF-8'?>
<sedML level="1" version="3" xmlns="http://sed-ml.org/sed-ml/level1/version3">
    <listOfModels>
${models}    </listOfModels>
</sedML>
`);
  }

  function sedmlFile(modelSources) {
    const res = new loc.File(utils.resourcePath('my_file.sedml'));

    res.setContents(sedmlContents(modelSources));

    return res;
  }

  test('Non-CellML file', () => {
    const file = new loc.File(utils.resourcePath('unknown_file.txt'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.unresolvedReferences.length, 0);
  });

  test('CellML file with no imports', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.unresolvedReferences.length, 0);
  });

  test('CellML file with resolved imports', () => {
    const unitsFile = new loc.File(utils.resourcePath('support/cellml/model_with_nested_imports/units.cellml'));
    const componentFile = new loc.File(
      utils.resourcePath('support/cellml/model_with_nested_imports/components/component.cellml')
    );
    const file = new loc.File(utils.resourcePath('support/cellml/model_with_nested_imports/model.cellml'));

    unitsFile.setContents(utils.fileContents(unitsFile.path));
    componentFile.setContents(utils.fileContents(componentFile.path));
    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.unresolvedReferences.length, 0);
  });

  test('CellML file with missing local import', () => {
    const file = new loc.File(utils.resourcePath('support/cellml/model_with_invalid_imports.cellml'));

    file.setContents(utils.fileContents(file.path));

    assert.deepStrictEqual([...file.unresolvedReferences], [utils.resourcePath('support/cellml/parameters.cellml')]);
  });

  test('CellML file with unsupported scheme import', () => {
    // An import with an unsupported scheme cannot be retrieved, so there is no point in reporting it.

    const file = new loc.File(utils.resourcePath('support/cellml/model_with_unsupported_scheme_import.cellml'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.hasIssues, true);
    assert.strictEqual(file.unresolvedReferences.length, 0);
  });

  test('CellML file with invalid XML import', () => {
    // An import that is not valid XML can be retrieved, so it is not an unresolved reference.

    const importFile = new loc.File(utils.resourcePath('unknown_file.txt'));
    const file = new loc.File(utils.resourcePath('support/cellml/model_with_invalid_xml_import.cellml'));

    importFile.setContents(utils.fileContents(importFile.path));
    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.hasIssues, true);
    assert.strictEqual(file.unresolvedReferences.length, 0);
  });

  test('CellML file with in-memory imports', () => {
    // Supply the unresolved references of a CellML file with nested imports, one level at a time, as would be done from
    // JavaScript.
    // Note: the base URL doesn't exist, so the imported files can only be retrieved from memory.

    const BASE_URL = `${utils.REMOTE_BASE_PATH}/support/cellml/missing_imports/`;

    const contents = (fileName) =>
      utils.fileContents(utils.resourcePath(`support/cellml/model_with_nested_imports/${fileName}`));
    const file = new loc.File(`${BASE_URL}model.cellml`);
    const modelContents = contents('model.cellml');

    file.setContents(modelContents);

    assert.strictEqual(file.hasErrors, true);
    assert.deepStrictEqual([...file.unresolvedReferences], [`${BASE_URL}components/component.cellml`]);

    const componentFile = new loc.File(`${BASE_URL}components/component.cellml`);

    componentFile.setContents(contents('components/component.cellml'));
    file.setContents(modelContents);

    assert.strictEqual(file.hasErrors, true);
    assert.deepStrictEqual([...file.unresolvedReferences], [`${BASE_URL}units.cellml`]);

    const unitsFile = new loc.File(`${BASE_URL}units.cellml`);

    unitsFile.setContents(contents('units.cellml'));
    file.setContents(modelContents);

    assert.strictEqual(file.hasIssues, false);
    assert.strictEqual(file.unresolvedReferences.length, 0);
  });

  test('SED-ML file with resolved model', () => {
    const modelFile = new loc.File(utils.resourcePath('cellml_2.cellml'));
    const file = new loc.File(utils.resourcePath('cellml_2.sedml'));

    modelFile.setContents(utils.fileContents(modelFile.path));
    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.unresolvedReferences.length, 0);
  });

  test('SED-ML file with unsupported scheme model', () => {
    // A model source with an unsupported scheme cannot be retrieved, so there is no point in reporting it.

    const file = sedmlFile(['urn:miriam:biomodels.db:BIOMD0000000012']);

    assert.strictEqual(file.unresolvedReferences.length, 0);
  });

  test('SED-ML file with missing models', () => {
    // A model source that is used several times is only reported once.

    const file = sedmlFile(['missing_file.cellml', 'other_missing_file.cellml', 'missing_file.cellml']);

    assert.deepStrictEqual(
      [...file.unresolvedReferences],
      [utils.resourcePath('missing_file.cellml'), utils.resourcePath('other_missing_file.cellml')]
    );
  });

  test('SED-ML file with model with missing import', () => {
    // The unresolved references of a model source that is a CellML file are reported, and this only once even if that
    // model source is used several times.

    const MODEL_SOURCE = 'support/cellml/model_with_invalid_imports.cellml';

    const modelFile = new loc.File(utils.resourcePath(MODEL_SOURCE));

    modelFile.setContents(utils.fileContents(modelFile.path));

    const file = sedmlFile([MODEL_SOURCE, MODEL_SOURCE]);

    assert.deepStrictEqual([...file.unresolvedReferences], [utils.resourcePath('support/cellml/parameters.cellml')]);
  });

  test('SED-ML file with missing model that is also a missing import', () => {
    // A missing model source that is also a missing import of another model source is only reported once.

    const modelFile = new loc.File(utils.resourcePath('support/cellml/model_with_invalid_imports.cellml'));

    modelFile.setContents(utils.fileContents(modelFile.path));

    const file = sedmlFile(['support/cellml/model_with_invalid_imports.cellml', 'support/cellml/parameters.cellml']);

    assert.deepStrictEqual([...file.unresolvedReferences], [utils.resourcePath('support/cellml/parameters.cellml')]);
  });

  test('SED-ML file with itself as model', () => {
    // A model source that is not a CellML file (here, the SED-ML file itself) has no unresolved references of its own.

    const file = sedmlFile(['my_file.sedml']);

    assert.strictEqual(file.unresolvedReferences.length, 0);
  });

  test('SED-ML file with in-memory model', () => {
    // Supply the unresolved references of a SED-ML file which model has nested imports, one level at a time, as would
    // be done from JavaScript.
    // Note #1: the base URL doesn't exist, so the referenced files can only be retrieved from memory.
    // Note #2: setting the contents of the SED-ML file again has its model resolve its imports again, so there is no
    //          need for us to set the contents of the model again.

    const BASE_URL = `${utils.REMOTE_BASE_PATH}/support/cellml/missing_imports/`;

    const contents = (fileName) =>
      utils.fileContents(utils.resourcePath(`support/cellml/model_with_nested_imports/${fileName}`));
    const file = new loc.File(`${BASE_URL}simulation.sedml`);
    const fileContents = sedmlContents(['model.cellml']);

    file.setContents(fileContents);

    assert.deepStrictEqual([...file.unresolvedReferences], [`${BASE_URL}model.cellml`]);

    const modelFile = new loc.File(`${BASE_URL}model.cellml`);

    modelFile.setContents(contents('model.cellml'));
    file.setContents(fileContents);

    assert.deepStrictEqual([...file.unresolvedReferences], [`${BASE_URL}components/component.cellml`]);

    const componentFile = new loc.File(`${BASE_URL}components/component.cellml`);

    componentFile.setContents(contents('components/component.cellml'));
    file.setContents(fileContents);

    assert.deepStrictEqual([...file.unresolvedReferences], [`${BASE_URL}units.cellml`]);

    const unitsFile = new loc.File(`${BASE_URL}units.cellml`);

    unitsFile.setContents(contents('units.cellml'));
    file.setContents(fileContents);

    assert.strictEqual(file.unresolvedReferences.length, 0);
    assert.strictEqual(modelFile.hasIssues, false);
  });

  test('OMEX file with resolved references', () => {
    const file = new loc.File(utils.resourcePath('support/omex/model_with_nested_imports.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.strictEqual(file.unresolvedReferences.length, 0);
  });

  test('OMEX file with missing references', () => {
    // An OMEX file with a SED-ML file which models are a CellML file in the OMEX file, which import is missing, and a
    // CellML file outside of the OMEX file, which is missing. The missing import is reported by both the SED-ML file
    // and the CellML file, but it is only reported once.

    const file = new loc.File(utils.resourcePath('support/omex/model_with_missing_references.omex'));

    file.setContents(utils.fileContents(file.path));

    assert.deepStrictEqual(
      [...file.unresolvedReferences],
      [
        utils.resourcePath('support/omex/model_with_missing_references.omex.contents/components/component.cellml'),
        utils.resourcePath('support/omex/missing_model.cellml')
      ]
    );
  });

  test('Remote OMEX file with in-memory references', () => {
    // Supply the unresolved references of a remote OMEX file that is not downloaded, one level at a time, as would be
    // done from JavaScript.
    // Note: a remote OMEX file that is not downloaded has a virtual location, which must not change when its contents
    //       are set again, since its unresolved references would otherwise never get resolved.

    const file = new loc.File(`${utils.REMOTE_BASE_PATH}/support/omex/model_with_missing_references.omex`);
    const fileContents = utils.fileContents(utils.resourcePath('support/omex/model_with_missing_references.omex'));

    file.setContents(fileContents);

    const unresolvedReferences = [...file.unresolvedReferences];

    assert.strictEqual(unresolvedReferences.length, 2);
    assert.strictEqual(unresolvedReferences[0].endsWith('.virtual.contents/components/component.cellml'), true);

    const componentFileName = unresolvedReferences[0];
    const unitsFileName = `${componentFileName.slice(0, -'components/component.cellml'.length)}units.cellml`;
    const missingModelFileName = unresolvedReferences[1];
    const contents = (fileName) =>
      utils.fileContents(utils.resourcePath(`support/cellml/model_with_nested_imports/${fileName}`));

    const componentFile = new loc.File(componentFileName);

    componentFile.setContents(contents('components/component.cellml'));
    file.setContents(fileContents);

    assert.deepStrictEqual([...file.unresolvedReferences], [unitsFileName, missingModelFileName]);

    const unitsFile = new loc.File(unitsFileName);

    unitsFile.setContents(contents('units.cellml'));
    file.setContents(fileContents);

    assert.deepStrictEqual([...file.unresolvedReferences], [missingModelFileName]);

    const missingModelFile = new loc.File(missingModelFileName);

    missingModelFile.setContents(utils.fileContents(utils.resourcePath('cellml_2.cellml')));
    file.setContents(fileContents);

    assert.strictEqual(file.unresolvedReferences.length, 0);
  });
});
