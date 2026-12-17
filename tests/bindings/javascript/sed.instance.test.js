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
import { assertIssues } from './utils.js';

const loc = await libOpenCOR();

const sleep = (ms) =>
  new Promise((resolve) => {
    setTimeout(resolve, ms);
  });

test.describe('Sed instance tests', () => {
  test.beforeEach(() => {
    loc.FileManager.instance().reset();
  });

  test('No file', () => {
    const EXPECTED_ISSUES = [
      [loc.Issue.Type.ERROR, 'The simulation experiment description does not contain any tasks to run.']
    ];

    const document = new loc.SedDocument();
    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
    assert.strictEqual(instance.progress, 0.0);

    // Make sure that the issues are still present after "running" the instance.

    assert.strictEqual(instance.run(), 0.0);
    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Empty model', () => {
    const EXPECTED_ISSUES = [[loc.Issue.Type.ERROR, 'Task | Model: the CellML file is empty.']];

    const file = new loc.File(utils.resourcePath('api/sed/empty.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('CellML file with invalid imports', () => {
    const IMPORTER_ERROR_START = 'Task | Model | CellML | Importer: ';

    const file = new loc.File(utils.resourcePath('support/cellml/model_with_invalid_imports.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assert.strictEqual(instance.issueCount, 1);
    assert.strictEqual(instance.issue(0).type.value, loc.Issue.Type.ERROR.value);
    assert.strictEqual(instance.issue(0).description.startsWith(IMPORTER_ERROR_START), true);
  });

  test('CellML file with in-memory imports', () => {
    // Note #1: the model is such that dx/dt = -x with x(0) = 1, i.e. x(t) = exp(-t).
    // Note #2: the imported files are only available in memory, so they must be available before the contents of the
    //          importing file are set.

    const ABS_TOL = 1e-5;
    const BASE_URL = 'https://example.com/model_with_nested_imports/';
    const FILE_NAMES = ['units.cellml', 'components/component.cellml', 'model.cellml'];

    const files = [];

    for (const fileName of FILE_NAMES) {
      const file = new loc.File(BASE_URL + fileName);

      file.setContents(utils.fileContents(utils.resourcePath(`support/cellml/model_with_nested_imports/${fileName}`)));

      files.push(file);
    }

    const document = new loc.SedDocument(files[files.length - 1]);
    const instance = document.instantiate();

    assert.strictEqual(instance.hasIssues, false);

    instance.run();

    assert.strictEqual(instance.hasIssues, false);

    const instanceTask = instance.tasks[0];
    const voi = instanceTask.voi;
    const state = instanceTask.state(0);

    assert.ok(voi.length > 1);

    for (let i = 0; i < voi.length; ++i) {
      assert.ok(Math.abs(state[i] - Math.exp(-voi[i])) < ABS_TOL);
    }
  });

  test('OMEX file with CellML file with imports', () => {
    // Note: the model is such that dx/dt = -x with x(0) = 1, i.e. x(t) = exp(-t).

    const ABS_TOL = 1e-5;

    const file = new loc.File(utils.resourcePath('support/omex/model_with_nested_imports.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assert.strictEqual(instance.hasIssues, false);

    instance.run();

    assert.strictEqual(instance.hasIssues, false);

    const instanceTask = instance.tasks[0];
    const voi = instanceTask.voi;
    const state = instanceTask.state(0);

    assert.ok(voi.length > 1);

    for (let i = 0; i < voi.length; ++i) {
      assert.ok(Math.abs(state[i] - Math.exp(-voi[i])) < ABS_TOL);
    }
  });

  test('HH52 with imports', () => {
    const withImportsFile = new loc.File(utils.resourcePath('api/file/hh52_with_imports.omex'));

    withImportsFile.setContents(utils.fileContents(withImportsFile.path));

    const withImportsDocument = new loc.SedDocument(withImportsFile);
    const withImportsInstance = withImportsDocument.instantiate();

    const withoutImportsFile = new loc.File(utils.resourcePath('api/file/hh52_without_imports.omex'));

    withoutImportsFile.setContents(utils.fileContents(withoutImportsFile.path));

    const withoutImportsDocument = new loc.SedDocument(withoutImportsFile);
    const withoutImportsInstance = withoutImportsDocument.instantiate();

    assert.strictEqual(withImportsInstance.hasIssues, false);
    assert.strictEqual(withoutImportsInstance.hasIssues, false);

    withImportsInstance.run();
    withoutImportsInstance.run();

    assert.strictEqual(withImportsInstance.hasIssues, false);
    assert.strictEqual(withoutImportsInstance.hasIssues, false);

    const withImportsTask = withImportsInstance.tasks[0];
    const withoutImportsTask = withoutImportsInstance.tasks[0];

    assert.ok(withImportsTask.voi.length > 1);
    assert.strictEqual(withImportsTask.voi.length, withoutImportsTask.voi.length);
    assert.strictEqual(withImportsTask.stateCount, withoutImportsTask.stateCount);

    for (let i = 0; i < withImportsTask.voi.length; ++i) {
      assert.strictEqual(withImportsTask.voi[i], withoutImportsTask.voi[i]);
    }

    for (let i = 0; i < withImportsTask.stateCount; ++i) {
      for (let j = 0; j < withImportsTask.voi.length; ++j) {
        assert.strictEqual(withImportsTask.state(i)[j], withoutImportsTask.state(i)[j]);
      }
    }
  });

  test('Invalid CellML file', () => {
    const EXPECTED_ISSUES = [
      [loc.Issue.Type.ERROR, 'Task | Model: the CellML file is invalid.'],
      [
        loc.Issue.Type.ERROR,
        "Task | Model | CellML | Analyser: equation 'x+y+z' in component 'my_component' is not an equality statement (i.e. LHS = RHS)."
      ]
    ];

    const file = new loc.File(utils.resourcePath('error.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('CellML file with units prefix out of range', () => {
    // Note: libCellML handles such a units prefix by catching the std::out_of_range exception thrown by std::stoi(), so
    //       this checks that exceptions can be caught everywhere in libOpenCOR, including in our third-party libraries.

    const EXPECTED_ISSUES = [
      [loc.Issue.Type.ERROR, 'Task | Model: the CellML file is invalid.'],
      [
        loc.Issue.Type.ERROR,
        "Task | Model | CellML | Analyser: prefix '92233720368547758077876856757465433' of a unit referencing 'second' in units 'my_units' is out of the integer range."
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/sed/units_prefix_out_of_range.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Overconstrained CellML file', () => {
    const EXPECTED_ISSUES = [
      [loc.Issue.Type.ERROR, 'Task | Model: the CellML file is overconstrained.'],
      [
        loc.Issue.Type.ERROR,
        "Task | Model | CellML | Analyser: variable 'x' in component 'my_component' is overconstrained."
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/sed/overconstrained.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Underconstrained CellML file', () => {
    const EXPECTED_ISSUES = [
      [loc.Issue.Type.ERROR, 'Task | Model: the CellML file is underconstrained.'],
      [
        loc.Issue.Type.ERROR,
        "Task | Model | CellML | Analyser: the type of variable 'x' in component 'my_component' is unknown."
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/sed/underconstrained.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Unsuitably constrained CellML file', () => {
    const EXPECTED_ISSUES = [
      [loc.Issue.Type.ERROR, 'Task | Model: the CellML file is unsuitably constrained.'],
      [
        loc.Issue.Type.ERROR,
        "Task | Model | CellML | Analyser: variable 'y' in component 'my_component' is overconstrained."
      ],
      [
        loc.Issue.Type.ERROR,
        "Task | Model | CellML | Analyser: the type of variable 'x' in component 'my_component' is unknown."
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/sed/unsuitably_constrained.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Algebraic model', () => {
    const file = new loc.File(utils.resourcePath('api/sed/algebraic.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    instance.run();

    assert.strictEqual(instance.hasIssues, false);
  });

  test('Asynchronous run without active run', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.strictEqual(instance.waitForRun(), 0.0);
  });

  test('Asynchronous run lifecycle', async () => {
    const WAIT_ITERATIONS = 60000;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assert.strictEqual(instance.startRun(), true);

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.status === loc.SedInstance.Status.IDLE) {
        break;
      }

      await sleep(1);
    }

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.ok(instance.waitForRun() > 0.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Asynchronous run can be restarted', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assert.strictEqual(instance.startRun(), true);
    assert.ok(instance.waitForRun() > 0.0);
    assert.strictEqual(instance.hasIssues, false);

    assert.strictEqual(instance.startRun(), true);
    assert.ok(instance.waitForRun() > 0.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Many asynchronous runs', () => {
    // Note: each asynchronous run is done in its own thread, the resources of which must be released once the run has
    //       been waited for. Otherwise, our WASM version would run out of memory after a few hundred runs.

    const RUN_COUNT = 300;
    const SIMULATION_PROPERTY = 10;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.numberOfSteps = SIMULATION_PROPERTY;
    simulation.outputEndTime = SIMULATION_PROPERTY;

    const instance = document.instantiate();

    for (let i = 0; i < RUN_COUNT; ++i) {
      assert.strictEqual(instance.startRun(), true);
      assert.ok(instance.waitForRun() > 0.0);
    }

    assert.strictEqual(instance.hasIssues, false);
  });

  test('Asynchronous run without threading support', () => {
    // Note: this has no C++ or Python equivalent since threads are always supported in C++ and Python while, in a Web
    //       browser, they are only supported if the page is cross-origin isolated, i.e. if SharedArrayBuffer is
    //       available, hence we simulate this by hiding SharedArrayBuffer.

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();
    const sharedArrayBuffer = globalThis.SharedArrayBuffer;

    delete globalThis.SharedArrayBuffer;

    try {
      assert.throws(
        () => {
          instance.startRun();
        },
        {
          name: 'Error',
          message:
            'The instance cannot be run in a background thread since threads are not supported (in a Web browser, the page must be cross-origin isolated).'
        }
      );
    } finally {
      globalThis.SharedArrayBuffer = sharedArrayBuffer;
    }

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);

    // The instance can still be run, be it synchronously or, once threads are supported again, asynchronously.

    assert.ok(instance.run() > 0.0);
    assert.strictEqual(instance.startRun(), true);
    assert.ok(instance.waitForRun() > 0.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Progress before any run', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assert.strictEqual(instance.progress, 0.0);
    assert.strictEqual(instance.tasks[0].progress, 0.0);
  });

  test('Progress of algebraic model', () => {
    const file = new loc.File(utils.resourcePath('api/sed/algebraic.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assert.strictEqual(instance.progress, 0.0);

    instance.run();

    assert.strictEqual(instance.progress, 1.0);
    assert.strictEqual(instance.tasks[0].progress, 1.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Progress of ODE model', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assert.strictEqual(instance.progress, 0.0);

    instance.run();

    assert.strictEqual(instance.progress, 1.0);
    assert.strictEqual(instance.tasks[0].progress, 1.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Stop run', async () => {
    const SIMULATION_PROPERTY = 1000000;
    const WAIT_ITERATIONS = 60000;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.numberOfSteps = SIMULATION_PROPERTY;
    simulation.outputEndTime = SIMULATION_PROPERTY;

    const instance = document.instantiate();

    assert.strictEqual(instance.startRun(), true);

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.progress > 0.0) {
        break;
      }

      await sleep(1);
    }

    instance.stopRun();

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.status === loc.SedInstance.Status.IDLE) {
        break;
      }

      await sleep(1);
    }

    assert.ok(instance.progress < 1.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Stop run results have NaNs', async () => {
    const SIMULATION_PROPERTY = 1000000;
    const WAIT_ITERATIONS = 60000;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.numberOfSteps = SIMULATION_PROPERTY;
    simulation.outputEndTime = SIMULATION_PROPERTY;

    const instance = document.instantiate();

    assert.strictEqual(instance.startRun(), true);

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.progress > 0.0) {
        break;
      }

      await sleep(1);
    }

    instance.stopRun();

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.status === loc.SedInstance.Status.IDLE) {
        break;
      }

      await sleep(1);
    }

    assert.ok(instance.progress < 1.0);
    assert.strictEqual(instance.hasIssues, false);

    const instanceTask = instance.tasks[0];
    const voi = instanceTask.voi;
    const state = instanceTask.state(0);

    assert.strictEqual(voi.length, state.length);
    assert.strictEqual(voi.length, SIMULATION_PROPERTY + 1);

    assert.strictEqual(Number.isNaN(voi[0]), false);
    assert.strictEqual(Number.isNaN(state[0]), false);

    let nanIndex = voi.length;

    for (let i = 1; i < voi.length; ++i) {
      if (Number.isNaN(state[i])) {
        nanIndex = i;

        break;
      }
    }

    assert.ok(nanIndex < voi.length);
    assert.strictEqual(Number.isNaN(voi[nanIndex]), true);
    assert.ok(nanIndex < voi.length - 1);
  });

  test('Stop run when not running', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    // Calling stopRun() when idle is a no-op.

    instance.stopRun();

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.strictEqual(instance.progress, 0.0);
  });

  test('Stop run when not running does not affect next run', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    instance.stopRun();
    instance.run();

    assert.strictEqual(instance.progress, 1.0);
    assert.strictEqual(instance.hasIssues, false);

    instance.stopRun();

    assert.strictEqual(instance.startRun(), true);
    assert.ok(instance.waitForRun() > 0.0);
    assert.strictEqual(instance.progress, 1.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Stop run right after start run', () => {
    const SIMULATION_PROPERTY = 1000000;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.numberOfSteps = SIMULATION_PROPERTY;
    simulation.outputEndTime = SIMULATION_PROPERTY;

    const instance = document.instantiate();

    assert.strictEqual(instance.startRun(), true);

    instance.stopRun();
    instance.waitForRun();

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.ok(instance.progress < 1.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Pause run right after start run', async () => {
    const SIMULATION_PROPERTY = 1000000;
    const PAUSE_SLEEP = 50;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.numberOfSteps = SIMULATION_PROPERTY;
    simulation.outputEndTime = SIMULATION_PROPERTY;

    const instance = document.instantiate();

    assert.strictEqual(instance.startRun(), true);

    instance.pauseRun();

    await sleep(PAUSE_SLEEP);

    assert.strictEqual(instance.status, loc.SedInstance.Status.PAUSED);

    instance.stopRun();
    instance.waitForRun();

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.ok(instance.progress < 1.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Stop run before output start time', async () => {
    // Note: our output start time is such that it would take our simulation a very long time to reach it, so we are
    //       guaranteed to stop our run before it gets reached.

    const OUTPUT_START_TIME = 1.0e9;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const instance = document.instantiate();

    // Run our instance so that we have some results.

    assert.ok(instance.run() > 0.0);
    assert.strictEqual(instance.hasIssues, false);

    const instanceTask = instance.tasks[0];
    const voi = instanceTask.voi;

    assert.strictEqual(Number.isNaN(voi[0]), false);

    // Start our run and stop it before it reaches the output start time, which means that we have no results to report.
    // Our results should therefore not have been reallocated (since their size has not changed), but they should all be
    // NaN values.

    simulation.outputStartTime = OUTPUT_START_TIME;
    simulation.outputEndTime = OUTPUT_START_TIME + simulation.numberOfSteps;

    assert.strictEqual(instance.startRun(), true);

    instance.stopRun();
    instance.waitForRun();

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.strictEqual(instance.progress, 0.0);
    assert.strictEqual(instance.hasIssues, false);
    assert.strictEqual(instanceTask.voi.byteOffset, voi.byteOffset);

    const allNaN = (values) => values.length > 0 && values.every((value) => Number.isNaN(value));

    assert.strictEqual(allNaN(instanceTask.voi), true);

    for (let i = 0; i < instanceTask.stateCount; ++i) {
      assert.strictEqual(allNaN(instanceTask.state(i)), true);
      assert.strictEqual(allNaN(instanceTask.rate(i)), true);
    }

    for (let i = 0; i < instanceTask.constantCount; ++i) {
      assert.strictEqual(allNaN(instanceTask.constant(i)), true);
    }

    for (let i = 0; i < instanceTask.computedConstantCount; ++i) {
      assert.strictEqual(allNaN(instanceTask.computedConstant(i)), true);
    }

    for (let i = 0; i < instanceTask.algebraicVariableCount; ++i) {
      assert.strictEqual(allNaN(instanceTask.algebraicVariable(i)), true);
    }
  });

  test('Pause run and resume run', async () => {
    const SIMULATION_PROPERTY = 1000000;
    const WAIT_ITERATIONS = 60000;
    const PAUSE_SLEEP = 50;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.numberOfSteps = SIMULATION_PROPERTY;
    simulation.outputEndTime = SIMULATION_PROPERTY;

    const instance = document.instantiate();

    assert.strictEqual(instance.startRun(), true);

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.progress > 0.0) {
        break;
      }

      await sleep(1);
    }

    instance.pauseRun();

    await sleep(PAUSE_SLEEP);

    instance.resumeRun();
    instance.stopRun();

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.status === loc.SedInstance.Status.IDLE) {
        break;
      }

      await sleep(1);
    }

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.ok(instance.progress < 1.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Pause run and resume run when not running', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    instance.pauseRun();
    instance.resumeRun();

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.strictEqual(instance.progress, 0.0);
  });

  test('Pause run then stop run', async () => {
    const SIMULATION_PROPERTY = 1000000;
    const WAIT_ITERATIONS = 60000;
    const PAUSE_SLEEP = 50;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.numberOfSteps = SIMULATION_PROPERTY;
    simulation.outputEndTime = SIMULATION_PROPERTY;

    const instance = document.instantiate();

    assert.strictEqual(instance.startRun(), true);

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.progress > 0.0) {
        break;
      }

      await sleep(1);
    }

    instance.pauseRun();

    await sleep(PAUSE_SLEEP);

    instance.stopRun();

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.status === loc.SedInstance.Status.IDLE) {
        break;
      }

      await sleep(1);
    }

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.ok(instance.progress < 1.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Delete paused instance', async () => {
    const SIMULATION_PROPERTY = 1000000;
    const WAIT_ITERATIONS = 60000;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.numberOfSteps = SIMULATION_PROPERTY;
    simulation.outputEndTime = SIMULATION_PROPERTY;

    const instance = document.instantiate();
    const instanceTask = instance.tasks[0];

    assert.strictEqual(instance.startRun(), true);

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.progress > 0.0) {
        break;
      }

      await sleep(1);
    }

    instance.pauseRun();

    assert.strictEqual(instance.status, loc.SedInstance.Status.PAUSED);

    // Delete our paused instance, something that would hang if our run was not stopped first.

    instance.delete();

    assert.ok(instanceTask.progress < 1.0);
  });

  test('Pause run and resume run with natural completion', async () => {
    const MODERATE_STEP_COUNT = 50000;
    const WAIT_ITERATIONS = 60000;
    const PAUSE_SLEEP = 50;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.numberOfSteps = MODERATE_STEP_COUNT;
    simulation.outputEndTime = MODERATE_STEP_COUNT;

    const instance = document.instantiate();

    assert.strictEqual(instance.startRun(), true);

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.progress > 0.0) {
        break;
      }

      await sleep(1);
    }

    instance.pauseRun();

    await sleep(PAUSE_SLEEP);

    instance.resumeRun();

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.status === loc.SedInstance.Status.IDLE) {
        break;
      }

      await sleep(1);
    }

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.ok(instance.waitForRun() > 0.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Delay', () => {
    const DELAY = 5.0;
    const FRACTIONAL_DELAY = 0.0125;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assert.strictEqual(instance.delay, 0.0);

    instance.delay = DELAY;

    assert.strictEqual(instance.delay, DELAY);

    instance.delay = FRACTIONAL_DELAY;

    assert.strictEqual(instance.delay, FRACTIONAL_DELAY);

    instance.delay = 0.0;

    assert.strictEqual(instance.delay, 0.0);

    // A negative or NaN delay is treated as no delay while a huge delay is capped.

    instance.delay = -DELAY;

    assert.strictEqual(instance.delay, 0.0);

    instance.delay = Number.NaN;

    assert.strictEqual(instance.delay, 0.0);

    instance.delay = Number.POSITIVE_INFINITY;

    assert.ok(instance.delay > 0.0);
    assert.ok(instance.delay < Number.POSITIVE_INFINITY);
  });

  test('Fractional delay slows down run', () => {
    const STEP_COUNT = 1000;
    const DELAY = 0.1;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.numberOfSteps = STEP_COUNT;
    simulation.outputEndTime = STEP_COUNT;

    const instance = document.instantiate();

    instance.delay = DELAY;

    // Each output point, but our initial one, is made available at least DELAY milliseconds after the previous one (on
    // average, see SedInstance::setDelay()), so our run must take at least STEP_COUNT * DELAY milliseconds.

    const runStart = performance.now();

    instance.run();

    const runTime = performance.now() - runStart;

    assert.ok(runTime >= STEP_COUNT * DELAY);
    assert.strictEqual(instance.progress, 1.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Delay slows down run', () => {
    const STEP_COUNT = 10;
    const DELAY = 50;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.numberOfSteps = STEP_COUNT;
    simulation.outputEndTime = STEP_COUNT;

    const instance = document.instantiate();

    instance.delay = DELAY;

    // Note #1: each output point, but our initial one, is made available at least DELAY milliseconds after the previous
    //          one, so our run must take at least STEP_COUNT * DELAY milliseconds.
    // Note #2: the time spent waiting for our delay is not included in the elapsed time of our run. We wait for DELAY
    //          milliseconds minus the time it takes to compute an output point, so as long as computing an output point
    //          takes less than DELAY / 2 milliseconds, we wait for at least STEP_COUNT * DELAY / 2 milliseconds, which
    //          must therefore be missing from our elapsed time.

    const runStart = performance.now();
    const elapsedTime = instance.run();
    const runTime = performance.now() - runStart;

    assert.ok(runTime >= STEP_COUNT * DELAY);
    assert.ok(elapsedTime <= runTime - 0.5 * STEP_COUNT * DELAY);
    assert.strictEqual(instance.progress, 1.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Delay interrupted by stop run', async () => {
    const LONG_DELAY = 3600000;
    const WAIT_ITERATIONS = 60000;
    const SLEEP = 50;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    instance.delay = LONG_DELAY;

    assert.strictEqual(instance.startRun(), true);

    // Give our run time to compute its first output point and start waiting for our delay before stopping it.

    await sleep(SLEEP);

    instance.stopRun();

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.status === loc.SedInstance.Status.IDLE) {
        break;
      }

      await sleep(1);
    }

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.strictEqual(instance.progress, 0.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Delay removed while running', async () => {
    const LONG_DELAY = 3600000;
    const WAIT_ITERATIONS = 60000;
    const SLEEP = 50;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    instance.delay = LONG_DELAY;

    assert.strictEqual(instance.startRun(), true);

    // Give our run time to compute its first output point and start waiting for our delay before removing it.

    await sleep(SLEEP);

    assert.strictEqual(instance.progress, 0.0);

    instance.delay = 0;

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.status === loc.SedInstance.Status.IDLE) {
        break;
      }

      await sleep(1);
    }

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.strictEqual(instance.progress, 1.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Delay set while running', async () => {
    const SIMULATION_PROPERTY = 1000000;
    const LONG_DELAY = 3600000;
    const WAIT_ITERATIONS = 60000;
    const SLEEP = 50;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.numberOfSteps = SIMULATION_PROPERTY;
    simulation.outputEndTime = SIMULATION_PROPERTY;

    const instance = document.instantiate();

    assert.strictEqual(instance.startRun(), true);

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.progress > 0.0) {
        break;
      }

      await sleep(1);
    }

    // Pause our run (so that its progress doesn't change while we set our delay), set a long delay, and resume our run.
    // The next output point must be made available straight away, after which our delay must apply.

    instance.pauseRun();

    await sleep(SLEEP);

    const pausedProgress = instance.progress;

    instance.delay = LONG_DELAY;
    instance.resumeRun();

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.progress > pausedProgress) {
        break;
      }

      await sleep(1);
    }

    const delayedProgress = instance.progress;

    assert.ok(delayedProgress > pausedProgress);

    await sleep(SLEEP);

    assert.strictEqual(instance.status, loc.SedInstance.Status.RUNNING);
    assert.strictEqual(instance.progress, delayedProgress);

    instance.stopRun();

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.status === loc.SedInstance.Status.IDLE) {
        break;
      }

      await sleep(1);
    }

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Delay suspended by pause run', async () => {
    const DELAY = 600;
    const WAIT_ITERATIONS = 60000;
    const SLEEP = 50;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    instance.delay = DELAY;

    const runStart = performance.now();

    assert.strictEqual(instance.startRun(), true);

    // Pause our run while it waits for our delay and remain paused for longer than our delay, and check that our first
    // output point is not made available while we are paused.

    await sleep(SLEEP);

    const pauseStart = performance.now();

    instance.pauseRun();

    await sleep(2 * DELAY);

    assert.strictEqual(instance.status, loc.SedInstance.Status.PAUSED);
    assert.strictEqual(instance.progress, 0.0);

    // Resume our run and check that our first output point is only made available once whatever was left of our delay,
    // when we paused our run, has elapsed. That is at least DELAY - (pauseStart - runStart) milliseconds after resuming
    // our run, but we only check for half of it to allow for some timing noise.

    const resumeStart = performance.now();

    instance.resumeRun();

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.progress > 0.0) {
        break;
      }

      await sleep(1);
    }

    const firstPointTime = performance.now() - resumeStart;
    const pauseTime = pauseStart - runStart;

    assert.ok(instance.progress > 0.0);
    assert.ok(firstPointTime >= 0.5 * (DELAY - pauseTime));

    // Remove our delay so that our run can complete quickly.

    instance.delay = 0;

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.status === loc.SedInstance.Status.IDLE) {
        break;
      }

      await sleep(1);
    }

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.strictEqual(instance.progress, 1.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Delay paused then stopped', async () => {
    const LONG_DELAY = 3600000;
    const WAIT_ITERATIONS = 60000;
    const SLEEP = 50;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    instance.delay = LONG_DELAY;

    assert.strictEqual(instance.startRun(), true);

    // Pause our run while it waits for our delay, remove our delay (which must not resume our run), and then stop it.

    await sleep(SLEEP);

    instance.pauseRun();
    instance.delay = 0;

    await sleep(SLEEP);

    assert.strictEqual(instance.status, loc.SedInstance.Status.PAUSED);
    assert.strictEqual(instance.progress, 0.0);

    instance.stopRun();

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.status === loc.SedInstance.Status.IDLE) {
        break;
      }

      await sleep(1);
    }

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.strictEqual(instance.progress, 0.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Start run while already running', async () => {
    const SIMULATION_PROPERTY = 1000000;
    const WAIT_ITERATIONS = 60000;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.numberOfSteps = SIMULATION_PROPERTY;
    simulation.outputEndTime = SIMULATION_PROPERTY;

    const instance = document.instantiate();

    assert.strictEqual(instance.startRun(), true);

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.progress > 0.0) {
        break;
      }

      await sleep(1);
    }

    assert.strictEqual(instance.startRun(), false);

    instance.stopRun();

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.status === loc.SedInstance.Status.IDLE) {
        break;
      }

      await sleep(1);
    }

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.ok(instance.progress < 1.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Start run right after status is idle', async () => {
    // Note: a run is flagged as not running anymore just before it completes, so make sure that a new run can be
    //       started as soon as our instance is reported as idle.

    const NUMBER_OF_STEPS = 10;
    const NUMBER_OF_RUNS = 1000;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.numberOfSteps = NUMBER_OF_STEPS;
    simulation.outputEndTime = NUMBER_OF_STEPS;

    const instance = document.instantiate();

    for (let i = 0; i < NUMBER_OF_RUNS; ++i) {
      assert.strictEqual(instance.startRun(), true);

      // Note: this has no C++ or Python equivalent since the threads of our previous runs can only be cleaned up when
      //       we return to the event loop, which we must do or we would eventually run out of memory. We do it here
      //       rather than once our run has completed so that a new run is still started as soon as our instance is
      //       reported as idle.

      await sleep(0);

      while (instance.status !== loc.SedInstance.Status.IDLE) {}
    }

    assert.ok(instance.waitForRun() > 0.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Start run after previous run completed', async () => {
    const WAIT_ITERATIONS = 60000;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assert.strictEqual(instance.startRun(), true);

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.status === loc.SedInstance.Status.IDLE) {
        break;
      }

      await sleep(1);
    }

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);

    assert.strictEqual(instance.startRun(), true);

    for (let i = 0; i < WAIT_ITERATIONS; ++i) {
      if (instance.status === loc.SedInstance.Status.IDLE) {
        break;
      }

      await sleep(1);
    }

    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.ok(instance.waitForRun() > 0.0);
    assert.strictEqual(instance.hasIssues, false);
  });

  test('Results allocated when starting run', () => {
    // Note: the results of a task must be (re)allocated before startRun() returns, so that they can be safely retrieved
    //       while the task is being run (e.g., to plot them progressively).

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const instance = document.instantiate();

    // Run our instance so that our results get allocated.

    assert.ok(instance.run() > 0.0);
    assert.strictEqual(instance.hasIssues, false);

    const instanceTask = instance.tasks[0];
    const numberOfSteps = simulation.numberOfSteps;

    assert.strictEqual(instanceTask.voi.length, numberOfSteps + 1);

    // Change the size of our results and start running our instance, which means that our results must have been
    // reallocated by the time startRun() returns and that they must remain valid for the whole run.

    simulation.numberOfSteps = 2 * numberOfSteps;

    assert.strictEqual(instance.startRun(), true);

    const voi = instanceTask.voi;
    const state = instanceTask.state(0);

    assert.strictEqual(voi.length, 2 * numberOfSteps + 1);
    assert.strictEqual(state.length, 2 * numberOfSteps + 1);

    // Retrieve our results while our instance is running. They should always be the same arrays and they should never
    // contain any NaN values (our results are either not yet computed, i.e. zeros, or computed).

    while (instance.status !== loc.SedInstance.Status.IDLE) {
      assert.strictEqual(instanceTask.voi.byteOffset, voi.byteOffset);
      assert.strictEqual(instanceTask.state(0).byteOffset, state.byteOffset);
      assert.strictEqual(
        voi.some((value) => Number.isNaN(value)),
        false
      );
      assert.strictEqual(
        state.some((value) => Number.isNaN(value)),
        false
      );
    }

    assert.ok(instance.waitForRun() > 0.0);
    assert.strictEqual(instance.hasIssues, false);
    assert.strictEqual(instance.progress, 1.0);
    assert.strictEqual(instanceTask.voi.byteOffset, voi.byteOffset);
    assert.strictEqual(instanceTask.state(0).byteOffset, state.byteOffset);
    assert.strictEqual(voi[voi.length - 1], simulation.outputEndTime);
    assert.strictEqual(Number.isNaN(state[state.length - 1]), false);
  });

  test('Simulation settings used when starting run', () => {
    // Note: the simulation settings used by a run are those in effect when the run is started, even if they get changed
    //       while the run is in progress.

    const FACTOR = 2;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const instance = document.instantiate();
    const outputEndTime = simulation.outputEndTime;
    const numberOfSteps = simulation.numberOfSteps;

    assert.strictEqual(instance.startRun(), true);

    simulation.outputEndTime = FACTOR * outputEndTime;
    simulation.numberOfSteps = FACTOR * numberOfSteps;

    assert.ok(instance.waitForRun() > 0.0);
    assert.strictEqual(instance.hasIssues, false);

    const instanceTask = instance.tasks[0];
    const voi = instanceTask.voi;

    assert.strictEqual(voi.length, numberOfSteps + 1);
    assert.strictEqual(voi[voi.length - 1], outputEndTime);

    // Running our instance again should use our new simulation settings.

    assert.ok(instance.run() > 0.0);
    assert.strictEqual(instance.hasIssues, false);

    assert.strictEqual(instanceTask.voi.length, FACTOR * numberOfSteps + 1);
    assert.strictEqual(instanceTask.voi[instanceTask.voi.length - 1], FACTOR * outputEndTime);
  });

  test('Model changes used when starting run', () => {
    // Note: the model changes used by a run are those in effect when the run is started, even if they get changed while
    //       the run is in progress.

    const file = new loc.File(utils.resourcePath('api/sed/variables_initialised_using_variables.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const model = document.model(0);
    const change = new loc.SedChangeAttribute('main', 'k', '5.0');

    model.addChange(change);

    const instance = document.instantiate();

    assert.strictEqual(instance.startRun(), true);

    change.newValue = '7.0';
    model.addChange(new loc.SedChangeAttribute('main', 'x', '9.0'));

    assert.ok(instance.waitForRun() > 0.0);
    assert.strictEqual(instance.hasIssues, false);

    const instanceTask = instance.tasks[0];

    assert.strictEqual(instanceTask.stateName(0), 'main/x');
    assert.strictEqual(instanceTask.state(0)[0], 5.0);

    // Running our instance again should use our new model changes.

    assert.ok(instance.run() > 0.0);
    assert.strictEqual(instance.hasIssues, false);

    assert.strictEqual(instanceTask.state(0)[0], 9.0);

    model.removeChange(model.changes[1]);

    assert.ok(instance.run() > 0.0);
    assert.strictEqual(instance.hasIssues, false);

    assert.strictEqual(instanceTask.state(0)[0], 7.0);
  });

  test('Change model after stop run', async () => {
    // Note: stopping a run doesn't wait for it to be done, so our model may get changed while the stopped run is still
    //       in progress, which must not affect it.

    const NUMBER_OF_RUNS = 1000;

    const file = new loc.File(utils.resourcePath('api/sed/variables_initialised_using_variables.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const model = document.model(0);
    const instance = document.instantiate();

    for (let i = 0; i < NUMBER_OF_RUNS; ++i) {
      assert.strictEqual(instance.startRun(), true);

      instance.stopRun();

      model.removeAllChanges();
      model.addChange(new loc.SedChangeAttribute('main', 'k', String(i)));

      instance.waitForRun();

      assert.strictEqual(instance.hasIssues, false);

      // Note: this has no C++ or Python equivalent since the threads of our previous runs can only be cleaned up when
      //       we return to the event loop, which we must do or we would eventually run out of memory.

      await sleep(0);
    }

    // Running our instance again should use our last model change.

    assert.ok(instance.run() > 0.0);
    assert.strictEqual(instance.hasIssues, false);

    const instanceTask = instance.tasks[0];

    assert.strictEqual(instanceTask.stateName(0), 'main/x');
    assert.strictEqual(instanceTask.state(0)[0], NUMBER_OF_RUNS - 1);
  });

  test('Model changes that cannot be applied', () => {
    // Note: model changes that cannot be applied are reported and ignored, but they don't prevent an instance from
    //       being run, whether they are present when the instance is created or added afterwards.

    const EXPECTED_INSTANTIATION_ISSUES = [
      [
        loc.Issue.Type.WARNING,
        "Task instance | Change attribute: the variable 'unknown' in component 'main' could not be found and therefore could not be changed."
      ]
    ];
    const EXPECTED_RUN_ISSUES = [
      [
        loc.Issue.Type.WARNING,
        "Task | Change attribute: the variable 'unknown' in component 'main' could not be found and therefore could not be changed."
      ]
    ];
    const EXPECTED_OTHER_RUN_ISSUES = [
      [
        loc.Issue.Type.WARNING,
        "Task | Change attribute: the computed constant 'cc' in component 'main' cannot be changed. Only state variables and constants can be changed."
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/sed/variables_initialised_using_variables.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const model = document.model(0);

    model.addChange(new loc.SedChangeAttribute('main', 'k', '5.0'));
    model.addChange(new loc.SedChangeAttribute('main', 'unknown', '7.0'));

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_INSTANTIATION_ISSUES);

    assert.ok(instance.run() > 0.0);
    assertIssues(loc, instance, EXPECTED_RUN_ISSUES);

    const instanceTask = instance.tasks[0];

    assert.strictEqual(instanceTask.stateName(0), 'main/x');
    assert.strictEqual(instanceTask.state(0)[0], 5.0);

    // Removing our model change that cannot be applied and running our instance again should not report any issues.

    model.removeChange(model.changes[1]);

    assert.ok(instance.run() > 0.0);
    assert.strictEqual(instance.hasIssues, false);

    assert.strictEqual(instanceTask.state(0)[0], 5.0);

    // Adding another model change that cannot be applied and running our instance again should report it.

    model.addChange(new loc.SedChangeAttribute('main', 'cc', '9.0'));

    assert.ok(instance.run() > 0.0);
    assertIssues(loc, instance, EXPECTED_OTHER_RUN_ISSUES);

    assert.strictEqual(instanceTask.state(0)[0], 5.0);

    // Removing that model change and running our instance again should not report any issues.

    model.removeChange(model.changes[1]);

    assert.ok(instance.run() > 0.0);
    assert.strictEqual(instance.hasIssues, false);

    assert.strictEqual(instanceTask.state(0)[0], 5.0);
  });

  test('Initialisation fixed by model changes', () => {
    // Note: an initialisation issue (e.g., an NLA system that cannot be solved) doesn't prevent an instance from being
    //       run once it has been fixed (e.g., using some model changes), even if it was present when the instance was
    //       created.

    const EXPECTED_INSTANTIATION_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task instance | KINSOL: the NLA system could not be solved (it contains some Inf and/or NaN values).'
      ]
    ];
    const EXPECTED_RUN_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task | KINSOL: the NLA system could not be solved (it contains some Inf and/or NaN values).'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/sed/kinsol_with_inf_and_or_nan_values.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const model = document.model(0);
    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_INSTANTIATION_ISSUES);

    assert.strictEqual(instance.run(), 0.0);
    assertIssues(loc, instance, EXPECTED_RUN_ISSUES);

    // Adding some model changes that fix our NLA system and running our instance again should not report any issues.

    model.addChange(new loc.SedChangeAttribute('main', 'q_3', '1.0'));
    model.addChange(new loc.SedChangeAttribute('main', 'q_4', '1.0'));

    assert.ok(instance.run() > 0.0);
    assert.strictEqual(instance.hasIssues, false);

    const instanceTask = instance.tasks[0];

    assert.strictEqual(instanceTask.stateName(2), 'main/q_3');
    assert.strictEqual(instanceTask.state(2)[0], 1.0);

    // Removing those model changes and running our instance again should report our initialisation issue again.

    model.removeAllChanges();

    assert.strictEqual(instance.run(), 0.0);
    assertIssues(loc, instance, EXPECTED_RUN_ISSUES);
  });

  test('Run while asynchronous run in progress', () => {
    // Note: running an instance while it is already being run asynchronously should wait for the asynchronous run to
    //       complete before running the instance again.

    const MODERATE_STEP_COUNT = 10000;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.numberOfSteps = MODERATE_STEP_COUNT;
    simulation.outputEndTime = MODERATE_STEP_COUNT;

    const instance = document.instantiate();

    assert.strictEqual(instance.startRun(), true);
    assert.ok(instance.run() > 0.0);
    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assert.strictEqual(instance.progress, 1.0);
    assert.strictEqual(instance.hasIssues, false);

    const instanceTask = instance.tasks[0];
    const voi = instanceTask.voi;

    assert.strictEqual(voi.length, MODERATE_STEP_COUNT + 1);
    assert.strictEqual(voi[voi.length - 1], MODERATE_STEP_COUNT);
    assert.strictEqual(Number.isNaN(instanceTask.state(0)[voi.length - 1]), false);
  });

  test('ODE model', () => {
    const EXPECTED_ISSUES = [
      [loc.Issue.Type.ERROR, 'Task | CVODE: at t = 0.00140013827899996, mxstep steps taken before reaching tout.']
    ];

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const NOK_MAXIMUM_NUMBER_OF_STEPS = 10;

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    const cvode = simulation.odeSolver;

    cvode.maximumNumberOfSteps = NOK_MAXIMUM_NUMBER_OF_STEPS;

    let instance = document.instantiate();

    assert.strictEqual(instance.hasIssues, false);

    instance.run();

    assertIssues(loc, instance, EXPECTED_ISSUES);

    const OK_MAXIMUM_NUMBER_OF_STEPS = 500;

    cvode.maximumNumberOfSteps = OK_MAXIMUM_NUMBER_OF_STEPS;

    instance = document.instantiate();

    instance.run();

    assert.strictEqual(instance.hasIssues, false);
  });

  test('ODE model with no ODE solver', () => {
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires an ODE solver but none is provided."
      ]
    ];

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    document.simulations[0].odeSolver = null;

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('ODE model with non-uniform time course simulation', () => {
    const ONE_STEP_EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which (currently) requires a uniform time course simulation."
      ]
    ];
    const STEADY_STATE_EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        "Task | Simulation: simulation 'simulation2' is to be used with model 'model1' which (currently) requires a uniform time course simulation."
      ]
    ];

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument();
    const model = new loc.SedModel(document, file);
    const oneStep = new loc.SedOneStep(document);
    const steadyState = new loc.SedSteadyState(document);
    const task = new loc.SedTask(document, model, oneStep);

    oneStep.odeSolver = new loc.SolverCvode();
    steadyState.odeSolver = new loc.SolverCvode();

    document.addModel(model);
    document.addSimulation(oneStep);
    document.addSimulation(steadyState);
    document.addTask(task);

    let instance = document.instantiate();

    assertIssues(loc, instance, ONE_STEP_EXPECTED_ISSUES);

    task.simulation = steadyState;

    instance = document.instantiate();

    assertIssues(loc, instance, STEADY_STATE_EXPECTED_ISSUES);
  });

  test('ODE model with invalid number of steps', () => {
    const ZERO_STEPS_EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires a strictly positive number of steps but 0 is provided."
      ]
    ];
    const NEGATIVE_STEPS_EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires a strictly positive number of steps but -100 is provided."
      ]
    ];

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.numberOfSteps = 0;

    let instance = document.instantiate();

    assertIssues(loc, instance, ZERO_STEPS_EXPECTED_ISSUES);

    simulation.numberOfSteps = -100;

    instance = document.instantiate();

    assertIssues(loc, instance, NEGATIVE_STEPS_EXPECTED_ISSUES);

    // Running the instance should not do anything, but it should still leave it idle.

    assert.strictEqual(instance.startRun(), true);
    assert.strictEqual(instance.waitForRun(), 0.0);
    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assertIssues(loc, instance, NEGATIVE_STEPS_EXPECTED_ISSUES);

    // Make sure that the number of steps is not reported as invalid anymore once it has been fixed.

    simulation.numberOfSteps = 1000;

    instance = document.instantiate();

    assert.strictEqual(instance.hasIssues, false);
    assert.ok(instance.run() > 0.0);
    assert.strictEqual(instance.hasIssues, false);

    // Make sure that an invalid number of steps is reported when running an instance even if it was valid when the
    // instance was created.

    const instanceTask = instance.tasks[0];

    simulation.numberOfSteps = 0;

    assert.strictEqual(instance.run(), 0.0);
    assertIssues(loc, instance, ZERO_STEPS_EXPECTED_ISSUES);
    assert.strictEqual(instanceTask.voi.length, 1001);

    simulation.numberOfSteps = -100;

    assert.strictEqual(instance.startRun(), true);
    assert.strictEqual(instance.waitForRun(), 0.0);
    assert.strictEqual(instance.status, loc.SedInstance.Status.IDLE);
    assertIssues(loc, instance, NEGATIVE_STEPS_EXPECTED_ISSUES);
    assert.strictEqual(instanceTask.voi.length, 1001);

    // Make sure that the instance can be run again once the number of steps has been fixed.

    simulation.numberOfSteps = 500;

    assert.ok(instance.run() > 0.0);
    assert.strictEqual(instance.hasIssues, false);
    assert.strictEqual(instanceTask.voi.length, 501);
  });

  test('ODE model with invalid times', () => {
    const INITIAL_TIME_EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires finite times such that initialTime <= outputStartTime < outputEndTime but 5, 0, and 50 are provided."
      ]
    ];
    const OUTPUT_END_TIME_EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires finite times such that initialTime <= outputStartTime < outputEndTime but 0, 5, and 5 are provided."
      ]
    ];
    const TIMES_AND_STEPS_EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires finite times such that initialTime <= outputStartTime < outputEndTime but 0, 5, and 5 are provided."
      ],
      [
        loc.Issue.Type.ERROR,
        "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires a strictly positive number of steps but 0 is provided."
      ]
    ];

    const FIVE = 5.0;
    const FIFTY = 50.0;

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    // Initial time after the output start time.

    simulation.initialTime = FIVE;
    simulation.outputStartTime = 0.0;
    simulation.outputEndTime = FIFTY;

    let instance = document.instantiate();

    assertIssues(loc, instance, INITIAL_TIME_EXPECTED_ISSUES);

    // Output start time equal to the output end time.

    simulation.initialTime = 0.0;
    simulation.outputStartTime = FIVE;
    simulation.outputEndTime = FIVE;

    instance = document.instantiate();

    assertIssues(loc, instance, OUTPUT_END_TIME_EXPECTED_ISSUES);

    // Both invalid times and an invalid number of steps.

    simulation.numberOfSteps = 0;

    instance = document.instantiate();

    assertIssues(loc, instance, TIMES_AND_STEPS_EXPECTED_ISSUES);

    // Non-finite times.

    simulation.outputEndTime = Number.NaN;
    simulation.numberOfSteps = 10;

    instance = document.instantiate();

    assert.strictEqual(instance.errorCount, 1);

    simulation.outputEndTime = Number.POSITIVE_INFINITY;

    instance = document.instantiate();

    assert.strictEqual(instance.errorCount, 1);

    simulation.initialTime = Number.NEGATIVE_INFINITY;
    simulation.outputStartTime = 0.0;
    simulation.outputEndTime = FIFTY;

    instance = document.instantiate();

    assert.strictEqual(instance.errorCount, 1);

    simulation.initialTime = 0.0;
    simulation.outputStartTime = Number.NaN;

    instance = document.instantiate();

    assert.strictEqual(instance.errorCount, 1);

    // Valid times, but then made invalid after instantiation.

    simulation.outputStartTime = 0.0;
    simulation.outputEndTime = FIFTY;
    simulation.numberOfSteps = FIFTY;

    instance = document.instantiate();

    assert.strictEqual(instance.hasIssues, false);
    assert.ok(instance.run() > 0.0);
    assert.strictEqual(instance.hasIssues, false);
    assert.strictEqual(instance.progress, 1.0);

    simulation.outputStartTime = FIVE;
    simulation.outputEndTime = FIVE;

    assert.strictEqual(instance.run(), 0.0);
    assertIssues(loc, instance, OUTPUT_END_TIME_EXPECTED_ISSUES);
    assert.strictEqual(instance.progress, 0.0);

    // Valid times again.

    simulation.outputStartTime = 0.0;
    simulation.outputEndTime = FIFTY;

    assert.ok(instance.run() > 0.0);
    assert.strictEqual(instance.hasIssues, false);
    assert.strictEqual(instance.progress, 1.0);
  });

  test('ODE model results reused when run again', () => {
    // Note: our results are returned as views on the WebAssembly heap, so make sure that they remain valid when running
    //       an instance again with the same number of steps.

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    instance.run();

    assert.strictEqual(instance.hasIssues, false);

    const instanceTask = instance.tasks[0];
    const voi = instanceTask.voi;
    const state = instanceTask.state(0);

    instance.run();

    assert.strictEqual(instance.hasIssues, false);
    assert.strictEqual(instanceTask.voi.byteOffset, voi.byteOffset);
    assert.strictEqual(instanceTask.state(0).byteOffset, state.byteOffset);
    assert.strictEqual(voi[voi.length - 1], instanceTask.voi[voi.length - 1]);
    assert.strictEqual(state[state.length - 1], instanceTask.state(0)[state.length - 1]);
  });

  test('ODE model with rounding error on output end time', () => {
    // Note: with an output start time of -1, an output end time of 0, and 49 steps, the time of the last step is
    //       computed as -1 + 49 * (1 / 49), which is not exactly 0 due to rounding errors. This used to result in an
    //       extra step being taken and its results being written past the end of our results arrays.

    const file = new loc.File(utils.resourcePath('cellml_2.cellml'));

    file.setContents(utils.fileContents(file.path));

    const INITIAL_TIME = -1.0;
    const OUTPUT_END_TIME = 0.0;
    const NUMBER_OF_STEPS = 49;

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.initialTime = INITIAL_TIME;
    simulation.outputStartTime = INITIAL_TIME;
    simulation.outputEndTime = OUTPUT_END_TIME;
    simulation.numberOfSteps = NUMBER_OF_STEPS;

    const instance = document.instantiate();

    assert.strictEqual(instance.hasIssues, false);

    instance.run();

    assert.strictEqual(instance.hasIssues, false);
    assert.strictEqual(instance.progress, 1.0);

    const voi = instance.tasks[0].voi;

    assert.strictEqual(voi.length, NUMBER_OF_STEPS + 1);
    assert.strictEqual(voi[0], INITIAL_TIME);
    assert.strictEqual(voi[voi.length - 1], OUTPUT_END_TIME);
  });

  test('NLA model', () => {
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task instance | KINSOL: the upper half-bandwidth cannot be equal to -1. It must be between 0 and 0.'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/sed/nla.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const kinsol = simulation.nlaSolver;

    kinsol.linearSolver = loc.SolverKinsol.LinearSolver.BANDED;
    kinsol.upperHalfBandwidth = -1;

    let instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);

    kinsol.linearSolver = loc.SolverKinsol.LinearSolver.DENSE;

    instance = document.instantiate();

    assert.strictEqual(instance.hasIssues, false);
  });

  test('NLA model with no NLA solver', () => {
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires an NLA solver but none is provided."
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/sed/nla.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    document.simulations[0].nlaSolver = null;

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('DAE model', () => {
    const EXPECTED_INSTANTIATION_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task instance | KINSOL: the upper half-bandwidth cannot be equal to -1. It must be between 0 and 0.'
      ]
    ];
    const EXPECTED_RUN_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task | KINSOL: the upper half-bandwidth cannot be equal to -1. It must be between 0 and 0.'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/sed/dae.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const kinsol = simulation.nlaSolver;

    kinsol.linearSolver = loc.SolverKinsol.LinearSolver.BANDED;
    kinsol.upperHalfBandwidth = -1;

    let instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_INSTANTIATION_ISSUES);

    instance.run();

    assertIssues(loc, instance, EXPECTED_RUN_ISSUES);

    kinsol.linearSolver = loc.SolverKinsol.LinearSolver.DENSE;

    instance = document.instantiate();

    instance.run();

    assert.strictEqual(instance.hasIssues, false);
  });

  test('DAE model with no ODE or NLA solver', () => {
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires an ODE solver but none is provided."
      ],
      [
        loc.Issue.Type.ERROR,
        "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires an NLA solver but none is provided."
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/sed/dae.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];

    simulation.odeSolver = null;
    simulation.nlaSolver = null;

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('DAE model with non-uniform time course simulation', () => {
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which (currently) requires a uniform time course simulation."
      ],
      [
        loc.Issue.Type.ERROR,
        "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires an ODE solver but none is provided."
      ],
      [
        loc.Issue.Type.ERROR,
        "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires an NLA solver but none is provided."
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/sed/dae.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument();
    const model = new loc.SedModel(document, file);
    const oneStep = new loc.SedOneStep(document);
    const task = new loc.SedTask(document, model, oneStep);

    document.addModel(model);
    document.addSimulation(oneStep);
    document.addTask(task);

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('DAE model with failing ODE solver', () => {
    const EXPECTED_ISSUES = [
      [loc.Issue.Type.ERROR, 'Task | CVODE: at t = 1.08537561647883e-09, mxstep steps taken before reaching tout.']
    ];

    const file = new loc.File(utils.resourcePath('api/sed/dae.cellml'));

    file.setContents(utils.fileContents(file.path));

    const NOK_MAXIMUM_NUMBER_OF_STEPS = 1;

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const cvode = simulation.odeSolver;

    cvode.maximumNumberOfSteps = NOK_MAXIMUM_NUMBER_OF_STEPS;

    const instance = document.instantiate();

    assert.strictEqual(instance.hasIssues, false);

    instance.run();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('OMEX file', () => {
    const file = new loc.File(utils.resourcePath('cellml_2.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    instance.run();

    assert.strictEqual(instance.hasIssues, false);
  });

  test('OMEX file with CellML file as master file', () => {
    const file = new loc.File(utils.resourcePath('api/sed/cellml_file_as_master_file.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assert.strictEqual(instance.hasIssues, false);
  });

  test('DAE model from CellML file', () => {
    const file = new loc.File(utils.resourcePath('api/sed/dae/model.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.hasIssues, false);

    const instance = document.instantiate();

    assert.strictEqual(instance.hasIssues, false);

    instance.run();

    assert.strictEqual(instance.hasIssues, false);
  });

  test('DAE model from SED-ML file', () => {
    const cellmlFile = new loc.File(utils.resourcePath('api/sed/dae/model.cellml'));

    cellmlFile.setContents(utils.fileContents(cellmlFile.path));

    const sedmlFile = new loc.File(utils.resourcePath('api/sed/dae/model.sedml'));

    sedmlFile.setContents(utils.fileContents(sedmlFile.path));

    const document = new loc.SedDocument(sedmlFile);

    assert.strictEqual(document.hasIssues, false);

    const nlaSolver = document.simulations[0].nlaSolver;

    assert.strictEqual(nlaSolver.linearSolver, loc.SolverKinsol.LinearSolver.GMRES);
    assert.strictEqual(nlaSolver.maximumNumberOfIterations, 123);
    assert.strictEqual(nlaSolver.upperHalfBandwidth, 1);
    assert.strictEqual(nlaSolver.lowerHalfBandwidth, 1);

    const instance = document.instantiate();

    assert.strictEqual(instance.hasIssues, false);

    instance.run();

    assert.strictEqual(instance.hasIssues, false);
  });

  test('DAE model from OMEX file', () => {
    const file = new loc.File(utils.resourcePath('api/sed/dae/model.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.hasIssues, false);

    const nlaSolver = document.simulations[0].nlaSolver;

    assert.strictEqual(nlaSolver.linearSolver, loc.SolverKinsol.LinearSolver.GMRES);
    assert.strictEqual(nlaSolver.maximumNumberOfIterations, 123);
    assert.strictEqual(nlaSolver.upperHalfBandwidth, 1);
    assert.strictEqual(nlaSolver.lowerHalfBandwidth, 1);

    const instance = document.instantiate();

    assert.strictEqual(instance.hasIssues, false);

    instance.run();

    assert.strictEqual(instance.hasIssues, false);
  });

  test('DAE model from legacy SED-ML file', () => {
    const cellmlFile = new loc.File(utils.resourcePath('api/sed/dae/model.cellml'));

    cellmlFile.setContents(utils.fileContents(cellmlFile.path));

    const sedmlFile = new loc.File(utils.resourcePath('api/sed/dae/model_legacy.sedml'));

    sedmlFile.setContents(utils.fileContents(sedmlFile.path));

    const document = new loc.SedDocument(sedmlFile);

    assert.strictEqual(document.hasIssues, false);

    const nlaSolver = document.simulations[0].nlaSolver;

    assert.strictEqual(nlaSolver.linearSolver, loc.SolverKinsol.LinearSolver.GMRES);
    assert.strictEqual(nlaSolver.maximumNumberOfIterations, 123);
    assert.strictEqual(nlaSolver.upperHalfBandwidth, 1);
    assert.strictEqual(nlaSolver.lowerHalfBandwidth, 1);

    const instance = document.instantiate();

    assert.strictEqual(instance.hasIssues, false);

    instance.run();

    assert.strictEqual(instance.hasIssues, false);
  });

  test('DAE model from legacy OMEX file', () => {
    const file = new loc.File(utils.resourcePath('api/sed/dae/model_legacy.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    assert.strictEqual(document.hasIssues, false);

    const nlaSolver = document.simulations[0].nlaSolver;

    assert.strictEqual(nlaSolver.linearSolver, loc.SolverKinsol.LinearSolver.GMRES);
    assert.strictEqual(nlaSolver.maximumNumberOfIterations, 123);
    assert.strictEqual(nlaSolver.upperHalfBandwidth, 1);
    assert.strictEqual(nlaSolver.lowerHalfBandwidth, 1);

    const instance = document.instantiate();

    assert.strictEqual(instance.hasIssues, false);

    instance.run();

    assert.strictEqual(instance.hasIssues, false);
  });

  test('Simulation with initial time', () => {
    const file = new loc.File(utils.resourcePath('api/sed/simulation_with_initial_time.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assert.strictEqual(instance.hasIssues, false);

    instance.run();

    assert.strictEqual(instance.hasIssues, false);
    assert.strictEqual(instance.progress, 1.0);

    const VOI_SIZE = 50001;
    const VOI_START = 0.0;
    const VOI_END = 50.0;

    const instanceTask = instance.tasks[0];
    const voi = instanceTask.voi;

    assert.strictEqual(voi.length, VOI_SIZE);
    assert.strictEqual(voi[0], VOI_START);
    assert.strictEqual(voi[voi.length - 1], VOI_END);

    const INITIAL_VALUE = 1.0;

    const x = instanceTask.state(0);
    const y = instanceTask.state(1);
    const z = instanceTask.state(2);

    assert.strictEqual(x.length, VOI_SIZE);
    assert.strictEqual(y.length, VOI_SIZE);
    assert.strictEqual(z.length, VOI_SIZE);

    assert.notStrictEqual(x[0], INITIAL_VALUE);
    assert.notStrictEqual(y[0], INITIAL_VALUE);
    assert.notStrictEqual(z[0], INITIAL_VALUE);
  });

  test('Simulation with initial time failing', () => {
    const file = new loc.File(utils.resourcePath('api/sed/simulation_with_initial_time_failing.omex'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();

    assert.strictEqual(instance.hasIssues, false);
    assert.strictEqual(instance.run(), 0.0);
    assert.strictEqual(instance.hasIssues, true);

    // Our simulation failed before reaching its output start time, so we have no results to report, i.e. our results
    // should all be NaN values.

    const instanceTask = instance.tasks[0];
    const voi = instanceTask.voi;
    const state = instanceTask.state(0);

    assert.ok(voi.length > 0);
    assert.strictEqual(
      voi.every((value) => Number.isNaN(value)),
      true
    );
    assert.strictEqual(
      state.every((value) => Number.isNaN(value)),
      true
    );
  });

  test('Changes to variables used to initialise other variables', () => {
    const file = new loc.File(utils.resourcePath('api/sed/variables_initialised_using_variables.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const instance = document.instantiate();
    const model = document.model(0);
    const instanceTask = instance.tasks[0];

    const initialValue = (name) => {
      for (let i = 0; i < instanceTask.stateCount; ++i) {
        if (instanceTask.stateName(i) === name) {
          return instanceTask.state(i)[0];
        }
      }

      for (let i = 0; i < instanceTask.constantCount; ++i) {
        if (instanceTask.constantName(i) === name) {
          return instanceTask.constant(i)[0];
        }
      }

      for (let i = 0; i < instanceTask.computedConstantCount; ++i) {
        if (instanceTask.computedConstantName(i) === name) {
          return instanceTask.computedConstant(i)[0];
        }
      }

      return Number.NaN;
    };

    const checkInitialValues = (expectedInitialValues) => {
      instance.run();

      assert.strictEqual(instance.hasIssues, false);

      for (const [name, expectedInitialValue] of Object.entries(expectedInitialValues)) {
        assert.ok(Math.abs(initialValue(name) - expectedInitialValue) <= 1e-12 * Math.abs(expectedInitialValue), name);
      }
    };

    // No changes.

    checkInitialValues({
      'main/x': 3.0,
      'main/y': 3.0,
      'main/k2': 3.0,
      'main/k3': 3.0,
      'main/cc': 6.0,
      'main/z': 6.0,
      'main/w': 6.0,
      'main/v': 3.0,
      'main/u': 0.005,
      'main/q': 0.005,
      'main/r': 2.0
    });

    // Change a constant that is used (directly or indirectly) to initialise some variables.

    model.addChange(new loc.SedChangeAttribute('main', 'k', '5.0'));

    checkInitialValues({
      'main/x': 5.0,
      'main/y': 5.0,
      'main/k2': 5.0,
      'main/k3': 5.0,
      'main/cc': 10.0,
      'main/z': 10.0,
      'main/w': 10.0,
      'main/v': 5.0,
      'main/u': 0.005,
      'main/q': 0.005,
      'main/r': 2.0
    });

    // Change a state that is used (directly or indirectly) to initialise some variables.

    model.addChange(new loc.SedChangeAttribute('main', 'x', '7.0'));

    checkInitialValues({
      'main/x': 7.0,
      'main/y': 7.0,
      'main/k2': 5.0,
      'main/k3': 7.0,
      'main/cc': 14.0,
      'main/z': 14.0,
      'main/w': 14.0,
      'main/v': 5.0,
      'main/u': 0.005,
      'main/q': 0.005,
      'main/r': 2.0
    });

    // Change a state that is initialised using a computed constant.

    model.addChange(new loc.SedChangeAttribute('main', 'z', '1.0'));

    checkInitialValues({
      'main/x': 7.0,
      'main/y': 7.0,
      'main/k2': 5.0,
      'main/k3': 7.0,
      'main/cc': 14.0,
      'main/z': 1.0,
      'main/w': 1.0,
      'main/v': 5.0,
      'main/u': 0.005,
      'main/q': 0.005,
      'main/r': 2.0
    });

    // Change a constant that is initialised using a state.

    model.addChange(new loc.SedChangeAttribute('main', 'k3', '2.0'));

    checkInitialValues({
      'main/x': 7.0,
      'main/y': 7.0,
      'main/k2': 5.0,
      'main/k3': 2.0,
      'main/cc': 4.0,
      'main/z': 1.0,
      'main/w': 1.0,
      'main/v': 5.0,
      'main/u': 0.005,
      'main/q': 0.005,
      'main/r': 2.0
    });

    // Change some constants that are used to initialise some variables in another component and with different units.

    model.addChange(new loc.SedChangeAttribute('initialisation', 'u_init', '2.0'));
    model.addChange(new loc.SedChangeAttribute('initialisation', 'p', '4.0'));

    checkInitialValues({
      'main/x': 7.0,
      'main/y': 7.0,
      'main/k2': 5.0,
      'main/k3': 2.0,
      'main/cc': 4.0,
      'main/z': 1.0,
      'main/w': 1.0,
      'main/v': 5.0,
      'main/u': 0.002,
      'main/q': 0.004,
      'main/r': 2.0
    });

    // Change a constant that is used to initialise a variable in the same component but with different units.

    model.addChange(new loc.SedChangeAttribute('main', 's', '4.0'));

    checkInitialValues({
      'main/x': 7.0,
      'main/y': 7.0,
      'main/k2': 5.0,
      'main/k3': 2.0,
      'main/cc': 4.0,
      'main/z': 1.0,
      'main/w': 1.0,
      'main/v': 5.0,
      'main/u': 0.002,
      'main/q': 0.004,
      'main/r': 4.0
    });

    // Remove all our changes.

    model.removeAllChanges();

    checkInitialValues({
      'main/x': 3.0,
      'main/y': 3.0,
      'main/k2': 3.0,
      'main/k3': 3.0,
      'main/cc': 6.0,
      'main/z': 6.0,
      'main/w': 6.0,
      'main/v': 3.0,
      'main/u': 0.005,
      'main/q': 0.005,
      'main/r': 2.0
    });
  });
});
