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

  function file(fileNameOrUrl, contents) {
    const res = new loc.File(fileNameOrUrl);

    res.setContents(contents === undefined ? utils.fileContents(fileNameOrUrl) : contents);

    return res;
  }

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
    return file(utils.resourcePath('my_file.sedml'), sedmlContents(modelSources));
  }

  function nestedImportsContents(fileName) {
    return utils.fileContents(utils.resourcePath(`support/cellml/model_with_nested_imports/${fileName}`));
  }

  function unresolvedReferences(file) {
    return [...file.unresolvedReferences];
  }

  test('Non-CellML file', () => {
    const nonCellmlFile = file(utils.resourcePath('unknown_file.txt'));

    assert.deepStrictEqual(unresolvedReferences(nonCellmlFile), []);
  });

  test('CellML file with no imports', () => {
    const cellmlFile = file(utils.resourcePath('cellml_2.cellml'));

    assert.deepStrictEqual(unresolvedReferences(cellmlFile), []);
  });

  test('CellML file with resolved imports', () => {
    const files = [];

    for (const fileName of ['units.cellml', 'components/component.cellml', 'model.cellml']) {
      files.push(file(utils.resourcePath(`support/cellml/model_with_nested_imports/${fileName}`)));
    }

    assert.deepStrictEqual(unresolvedReferences(files[files.length - 1]), []);
  });

  test('CellML file with missing local import', () => {
    const cellmlFile = file(utils.resourcePath('support/cellml/model_with_invalid_imports.cellml'));

    assert.deepStrictEqual(unresolvedReferences(cellmlFile), [utils.resourcePath('support/cellml/parameters.cellml')]);
  });

  // Note: the "CellML file with empty local import" and "CellML file with unreadable local import" tests are not done
  //       here since they require a file system, and there is no file system in WebAssembly.

  test('CellML file with unsupported scheme import', () => {
    // An import with an unsupported scheme cannot be retrieved, so there is no point in reporting it.

    const cellmlFile = file(utils.resourcePath('support/cellml/model_with_unsupported_scheme_import.cellml'));

    assert.strictEqual(cellmlFile.hasIssues, true);
    assert.deepStrictEqual(unresolvedReferences(cellmlFile), []);
  });

  test('CellML file with invalid XML import', () => {
    // An import that is not valid XML can be retrieved, so it is not an unresolved reference.

    file(utils.resourcePath('unknown_file.txt'));

    const cellmlFile = file(utils.resourcePath('support/cellml/model_with_invalid_xml_import.cellml'));

    assert.strictEqual(cellmlFile.hasIssues, true);
    assert.deepStrictEqual(unresolvedReferences(cellmlFile), []);
  });

  test('CellML file with in-memory imports', () => {
    // Supply the unresolved references of a CellML file with nested imports, one level at a time, as would be done from
    // JavaScript.
    // Note: the base URL doesn't exist, so the imported files can only be retrieved from memory.

    const baseUrl = `${utils.REMOTE_BASE_PATH}/support/cellml/missing_imports/`;
    const modelContents = nestedImportsContents('model.cellml');
    const modelFile = file(`${baseUrl}model.cellml`, modelContents);

    assert.strictEqual(modelFile.hasErrors, true);
    assert.deepStrictEqual(unresolvedReferences(modelFile), [`${baseUrl}components/component.cellml`]);

    file(`${baseUrl}components/component.cellml`, nestedImportsContents('components/component.cellml'));
    modelFile.setContents(modelContents);

    assert.strictEqual(modelFile.hasErrors, true);
    assert.deepStrictEqual(unresolvedReferences(modelFile), [`${baseUrl}units.cellml`]);

    file(`${baseUrl}units.cellml`, nestedImportsContents('units.cellml'));
    modelFile.setContents(modelContents);

    assert.strictEqual(modelFile.hasIssues, false);
    assert.deepStrictEqual(unresolvedReferences(modelFile), []);
  });

  test('SED-ML file with resolved model', () => {
    file(utils.resourcePath('cellml_2.cellml'));

    const sedml = file(utils.resourcePath('cellml_2.sedml'));

    assert.deepStrictEqual(unresolvedReferences(sedml), []);
  });

  test('SED-ML file with unsupported scheme model', () => {
    // A model source with an unsupported scheme cannot be retrieved, so there is no point in reporting it.

    const sedml = sedmlFile(['urn:miriam:biomodels.db:BIOMD0000000012']);

    assert.deepStrictEqual(unresolvedReferences(sedml), []);
  });

  test('SED-ML file with missing models', () => {
    // A model source that is used several times is only reported once.

    const sedml = sedmlFile(['missing_file.cellml', 'other_missing_file.cellml', 'missing_file.cellml']);

    assert.deepStrictEqual(unresolvedReferences(sedml), [
      utils.resourcePath('missing_file.cellml'),
      utils.resourcePath('other_missing_file.cellml')
    ]);
  });

  test('SED-ML file with model with missing import', () => {
    // The unresolved references of a model source that is a CellML file are reported, and this only once even if that
    // model source is used several times.

    const modelSource = 'support/cellml/model_with_invalid_imports.cellml';
    file(utils.resourcePath(modelSource));

    const sedml = sedmlFile([modelSource, modelSource]);

    assert.deepStrictEqual(unresolvedReferences(sedml), [utils.resourcePath('support/cellml/parameters.cellml')]);
  });

  test('SED-ML file with missing model that is also a missing import', () => {
    // A missing model source that is also a missing import of another model source is only reported once.

    file(utils.resourcePath('support/cellml/model_with_invalid_imports.cellml'));

    const sedml = sedmlFile(['support/cellml/model_with_invalid_imports.cellml', 'support/cellml/parameters.cellml']);

    assert.deepStrictEqual(unresolvedReferences(sedml), [utils.resourcePath('support/cellml/parameters.cellml')]);
  });

  test('SED-ML file with itself as model', () => {
    // A model source that is not a CellML file (here, the SED-ML file itself) has no unresolved references of its own.

    const sedml = sedmlFile(['my_file.sedml']);

    assert.deepStrictEqual(unresolvedReferences(sedml), []);
  });

  test('SED-ML file with in-memory model', () => {
    // Supply the unresolved references of a SED-ML file which model has nested imports, one level at a time, as would
    // be done from JavaScript.
    // Note #1: the base URL doesn't exist, so the referenced files can only be retrieved from memory.
    // Note #2: setting the contents of the SED-ML file again has its model resolve its imports again, so there is no
    //          need for us to set the contents of the model again.

    const baseUrl = `${utils.REMOTE_BASE_PATH}/support/cellml/missing_imports/`;
    const sedmlContentsValue = sedmlContents(['model.cellml']);
    const sedml = file(`${baseUrl}simulation.sedml`, sedmlContentsValue);

    assert.deepStrictEqual(unresolvedReferences(sedml), [`${baseUrl}model.cellml`]);

    const modelFile = file(`${baseUrl}model.cellml`, nestedImportsContents('model.cellml'));

    sedml.setContents(sedmlContentsValue);

    assert.deepStrictEqual(unresolvedReferences(sedml), [`${baseUrl}components/component.cellml`]);

    file(`${baseUrl}components/component.cellml`, nestedImportsContents('components/component.cellml'));
    sedml.setContents(sedmlContentsValue);

    assert.deepStrictEqual(unresolvedReferences(sedml), [`${baseUrl}units.cellml`]);

    file(`${baseUrl}units.cellml`, nestedImportsContents('units.cellml'));
    sedml.setContents(sedmlContentsValue);

    assert.deepStrictEqual(unresolvedReferences(sedml), []);
    assert.strictEqual(modelFile.hasIssues, false);
  });

  test('OMEX file with resolved references', () => {
    const omexFile = file(utils.resourcePath('support/omex/model_with_nested_imports.omex'));

    assert.deepStrictEqual(unresolvedReferences(omexFile), []);
  });

  test('OMEX file with missing references', () => {
    // An OMEX file with a SED-ML file which models are a CellML file in the OMEX file, which import is missing, and a
    // CellML file outside of the OMEX file, which is missing. The missing import is reported by both the SED-ML file
    // and the CellML file, but it is only reported once.

    const omexFile = file(utils.resourcePath('support/omex/model_with_missing_references.omex'));

    assert.deepStrictEqual(unresolvedReferences(omexFile), [
      utils.resourcePath('support/omex/model_with_missing_references.omex.contents/components/component.cellml'),
      utils.resourcePath('support/omex/missing_model.cellml')
    ]);
  });

  test('Remote OMEX file with in-memory references', () => {
    // Supply the unresolved references of a remote OMEX file that is not downloaded, one level at a time, as would be
    // done from JavaScript.
    // Note: a remote OMEX file that is not downloaded has a virtual location, which must not change when its contents
    //       are set again, since its unresolved references would otherwise never get resolved.

    const fileContents = utils.fileContents(utils.resourcePath('support/omex/model_with_missing_references.omex'));
    const omexFile = file(`${utils.REMOTE_BASE_PATH}/support/omex/model_with_missing_references.omex`, fileContents);
    const references = unresolvedReferences(omexFile);

    assert.strictEqual(references.length, 2);
    assert.strictEqual(references[0].endsWith('.virtual.contents/components/component.cellml'), true);

    const componentFileName = references[0];
    const unitsFileName = `${componentFileName.slice(0, -'components/component.cellml'.length)}units.cellml`;
    const missingModelFileName = references[1];

    file(componentFileName, nestedImportsContents('components/component.cellml'));
    omexFile.setContents(fileContents);

    assert.deepStrictEqual(unresolvedReferences(omexFile), [unitsFileName, missingModelFileName]);

    file(unitsFileName, nestedImportsContents('units.cellml'));
    omexFile.setContents(fileContents);

    assert.deepStrictEqual(unresolvedReferences(omexFile), [missingModelFileName]);

    file(missingModelFileName, utils.fileContents(utils.resourcePath('cellml_2.cellml')));
    omexFile.setContents(fileContents);

    assert.deepStrictEqual(unresolvedReferences(omexFile), []);
  });
});
