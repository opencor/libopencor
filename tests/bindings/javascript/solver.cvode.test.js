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

import test from 'node:test';

import libOpenCOR from './libopencor.js';
import * as odeModel from './ode.model.js';
import * as utils from './utils.js';
import { assertIssues } from './utils.js';

const loc = await libOpenCOR();

test.describe('Solver CVODE tests', () => {
  test.beforeEach(() => {
    loc.FileManager.instance().reset();
  });

  test('Maximum step value with invalid number', () => {
    const MAXIMUM_STEP = -1.234;
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task instance | CVODE: the maximum step cannot be equal to -1.234. It must be greater or equal to 0.'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.maximumStep = MAXIMUM_STEP;

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Maximum number of steps value with invalid number', () => {
    const MAXIMUM_NUMBER_OF_STEPS = 0;
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task instance | CVODE: the maximum number of steps cannot be equal to 0. It must be greater than 0.'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.maximumNumberOfSteps = MAXIMUM_NUMBER_OF_STEPS;

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Banded linear solver and upper half-bandwidth value with number too small', () => {
    const UPPER_HALF_BANDWIDTH = -1;
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task instance | CVODE: the upper half-bandwidth cannot be equal to -1. It must be between 0 and 3.'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.BANDED;
    solver.upperHalfBandwidth = UPPER_HALF_BANDWIDTH;

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Banded linear solver and upper half-bandwidth value with number too big', () => {
    const UPPER_HALF_BANDWIDTH = 4;
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task instance | CVODE: the upper half-bandwidth cannot be equal to 4. It must be between 0 and 3.'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.BANDED;
    solver.upperHalfBandwidth = UPPER_HALF_BANDWIDTH;

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Banded linear solver and lower half-bandwidth value with number too small', () => {
    const LOWER_HALF_BANDWIDTH = -1;
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task instance | CVODE: the lower half-bandwidth cannot be equal to -1. It must be between 0 and 3.'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.BANDED;
    solver.lowerHalfBandwidth = LOWER_HALF_BANDWIDTH;

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Banded linear solver and lower half-bandwidth value with number too big', () => {
    const LOWER_HALF_BANDWIDTH = 4;
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task instance | CVODE: the lower half-bandwidth cannot be equal to 4. It must be between 0 and 3.'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.BANDED;
    solver.lowerHalfBandwidth = LOWER_HALF_BANDWIDTH;

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Relative tolerance value with invalid number', () => {
    const RELATIVE_TOLERANCE = -1.234;
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task instance | CVODE: the relative tolerance cannot be equal to -1.234. It must be greater or equal to 0.'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.relativeTolerance = RELATIVE_TOLERANCE;

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Absolute tolerance value with invalid number', () => {
    const ABSOLUTE_TOLERANCE = -1.234;
    const EXPECTED_ISSUES = [
      [
        loc.Issue.Type.ERROR,
        'Task instance | CVODE: the absolute tolerance cannot be equal to -1.234. It must be greater or equal to 0.'
      ]
    ];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.absoluteTolerance = ABSOLUTE_TOLERANCE;

    const instance = document.instantiate();

    assertIssues(loc, instance, EXPECTED_ISSUES);
  });

  test('Solve', () => {
    const STATE_VALUES = [-63.886, 0.135007, 0.984333, 0.74097];
    const STATE_ABS_TOLS = [0.001, 0.00001, 0.000001, 0.00001];
    const RATE_VALUES = [49.719, -0.128117, -0.05099, 0.09854];
    const RATE_ABS_TOLS = [0.001, 0.000001, 0.00001, 0.00001];
    const CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0];
    const CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0];
    const COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0];
    const COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0];
    const ALGEBRAIC_VALUES = [0.0, -15.9819, -823.517, 789.779, 3.9699, 0.11499, 0.00287, 0.96735, 0.54133, 0.056246];
    const ALGEBRAIC_ABS_TOLS = [0.0, 0.0001, 0.001, 0.001, 0.0001, 0.00001, 0.00001, 0.00001, 0.00001, 0.000001];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);

    odeModel.run(
      document,
      STATE_VALUES,
      STATE_ABS_TOLS,
      RATE_VALUES,
      RATE_ABS_TOLS,
      CONSTANT_VALUES,
      CONSTANT_ABS_TOLS,
      COMPUTED_CONSTANT_VALUES,
      COMPUTED_CONSTANT_ABS_TOLS,
      ALGEBRAIC_VALUES,
      ALGEBRAIC_ABS_TOLS
    );
  });

  test('Solve without interpolate solution', () => {
    const STATE_VALUES = [-63.886395, 0.135008, 0.984334, 0.740972];
    const STATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001];
    const RATE_VALUES = [49.719508, -0.128118, -0.050992, 0.098545];
    const RATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001];
    const CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0];
    const CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0];
    const COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0];
    const COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0];
    const ALGEBRAIC_VALUES = [
      0.0, -15.982019, -823.51695, 789.77946, 3.969916, 0.114985, 0.00287, 0.967348, 0.541337, 0.056246
    ];
    const ALGEBRAIC_ABS_TOLS = [
      0.0, 0.000001, 0.00001, 0.00001, 0.000001, 0.000001, 0.00001, 0.000001, 0.000001, 0.000001
    ];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.interpolateSolution = false;

    odeModel.run(
      document,
      STATE_VALUES,
      STATE_ABS_TOLS,
      RATE_VALUES,
      RATE_ABS_TOLS,
      CONSTANT_VALUES,
      CONSTANT_ABS_TOLS,
      COMPUTED_CONSTANT_VALUES,
      COMPUTED_CONSTANT_ABS_TOLS,
      ALGEBRAIC_VALUES,
      ALGEBRAIC_ABS_TOLS
    );
  });

  test('Solve with Adams-Moulton integration method', () => {
    const STATE_VALUES = [-63.89, 0.13501, 0.98434, 0.74097];
    const STATE_ABS_TOLS = [0.01, 0.0001, 0.0001, 0.0001];
    const RATE_VALUES = [49.72, -0.12812, -0.05099, 0.09855];
    const RATE_ABS_TOLS = [0.01, 0.0001, 0.0001, 0.0001];
    const CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0];
    const CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0];
    const COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0];
    const COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0];
    const ALGEBRAIC_VALUES = [0.0, -15.98, -823.52, 789.78, 3.97, 0.11499, 0.002869, 0.96735, 0.5413, 0.05625];
    const ALGEBRAIC_ABS_TOLS = [0.0, 0.01, 0.1, 0.01, 0.01, 0.0001, 0.00001, 0.0001, 0.0001, 0.00001];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.integrationMethod = loc.SolverCvode.IntegrationMethod.ADAMS_MOULTON;

    odeModel.run(
      document,
      STATE_VALUES,
      STATE_ABS_TOLS,
      RATE_VALUES,
      RATE_ABS_TOLS,
      CONSTANT_VALUES,
      CONSTANT_ABS_TOLS,
      COMPUTED_CONSTANT_VALUES,
      COMPUTED_CONSTANT_ABS_TOLS,
      ALGEBRAIC_VALUES,
      ALGEBRAIC_ABS_TOLS
    );
  });

  test('Solve with functional iteration type', () => {
    const STATE_VALUES = [-63.886, 0.13501, 0.984334, 0.74097];
    const STATE_ABS_TOLS = [0.001, 0.00001, 0.000001, 0.00001];
    const RATE_VALUES = [49.719, -0.12812, -0.05099, 0.09854];
    const RATE_ABS_TOLS = [0.001, 0.00001, 0.00001, 0.00001];
    const CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0];
    const CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0];
    const COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0];
    const COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0];
    const ALGEBRAIC_VALUES = [0.0, -15.982, -823.52, 789.78, 3.9699, 0.11499, 0.00287, 0.96735, 0.54134, 0.056246];
    const ALGEBRAIC_ABS_TOLS = [0.0, 0.001, 0.01, 0.01, 0.0001, 0.00001, 0.00001, 0.00001, 0.00001, 0.000001];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.iterationType = loc.SolverCvode.IterationType.FUNCTIONAL;

    odeModel.run(
      document,
      STATE_VALUES,
      STATE_ABS_TOLS,
      RATE_VALUES,
      RATE_ABS_TOLS,
      CONSTANT_VALUES,
      CONSTANT_ABS_TOLS,
      COMPUTED_CONSTANT_VALUES,
      COMPUTED_CONSTANT_ABS_TOLS,
      ALGEBRAIC_VALUES,
      ALGEBRAIC_ABS_TOLS
    );
  });

  test('Solve with banded linear solver', () => {
    const STATE_VALUES = [-54.958, 0.11472, 0.97137, 0.756967];
    const STATE_ABS_TOLS = [0.001, 0.00001, 0.00001, 0.000001];
    const RATE_VALUES = [47.19, -0.10201, -0.09312, 0.06289];
    const RATE_ABS_TOLS = [0.01, 0.00001, 0.00001, 0.00001];
    const CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0];
    const CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0];
    const COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0];
    const COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0];
    const ALGEBRAIC_VALUES = [0.0, -13.304, -791.43, 757.5, 3.1534, 0.18883, 0.004484, 0.92385, 0.4547, 0.062887];
    const ALGEBRAIC_ABS_TOLS = [0.0, 0.001, 0.01, 0.1, 0.0001, 0.00001, 0.000001, 0.00001, 0.0001, 0.000001];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.BANDED;

    odeModel.run(
      document,
      STATE_VALUES,
      STATE_ABS_TOLS,
      RATE_VALUES,
      RATE_ABS_TOLS,
      CONSTANT_VALUES,
      CONSTANT_ABS_TOLS,
      COMPUTED_CONSTANT_VALUES,
      COMPUTED_CONSTANT_ABS_TOLS,
      ALGEBRAIC_VALUES,
      ALGEBRAIC_ABS_TOLS
    );
  });

  test('Solve with diagonal linear solver', () => {
    const STATE_VALUES = [-63.88, 0.13501, 0.98433, 0.74097];
    const STATE_ABS_TOLS = [0.01, 0.00001, 0.00001, 0.00001];
    const RATE_VALUES = [49.72, -0.12812, -0.05099, 0.09854];
    const RATE_ABS_TOLS = [0.01, 0.0001, 0.00001, 0.00001];
    const CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0];
    const CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0];
    const COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0];
    const COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0];
    const ALGEBRAIC_VALUES = [0.0, -15.98, -823.52, 789.78, 3.9699, 0.11498, 0.00287, 0.96735, 0.54134, 0.056246];
    const ALGEBRAIC_ABS_TOLS = [0.0, 0.01, 0.1, 0.1, 0.001, 0.0001, 0.00001, 0.00001, 0.0001, 0.00001];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.DIAGONAL;

    odeModel.run(
      document,
      STATE_VALUES,
      STATE_ABS_TOLS,
      RATE_VALUES,
      RATE_ABS_TOLS,
      CONSTANT_VALUES,
      CONSTANT_ABS_TOLS,
      COMPUTED_CONSTANT_VALUES,
      COMPUTED_CONSTANT_ABS_TOLS,
      ALGEBRAIC_VALUES,
      ALGEBRAIC_ABS_TOLS
    );
  });

  test('Solve with GMRES linear solver', () => {
    const STATE_VALUES = [9.518468, 0.367366, 0.01612, 0.491145];
    const STATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001];
    const RATE_VALUES = [-0.864155, 0.064348, 0.001718, -0.052711];
    const RATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001];
    const CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0];
    const CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0];
    const COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0];
    const COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0];
    const ALGEBRAIC_VALUES = [
      0.0, 6.03944, -5.198281, 0.022996, 0.112958, 6.787605, 0.112665, 0.018857, 0.032306, 0.140794
    ];
    const ALGEBRAIC_ABS_TOLS = [
      0.0, 0.00001, 0.000001, 0.000001, 0.000001, 0.000001, 0.000001, 0.000001, 0.000001, 0.000001
    ];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.GMRES;

    odeModel.run(
      document,
      STATE_VALUES,
      STATE_ABS_TOLS,
      RATE_VALUES,
      RATE_ABS_TOLS,
      CONSTANT_VALUES,
      CONSTANT_ABS_TOLS,
      COMPUTED_CONSTANT_VALUES,
      COMPUTED_CONSTANT_ABS_TOLS,
      ALGEBRAIC_VALUES,
      ALGEBRAIC_ABS_TOLS
    );
  });

  test('Solve with BiCGStab linear solver', () => {
    const STATE_VALUES = [9.518406, 0.36737, 0.016121, 0.491141];
    const STATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001];
    const RATE_VALUES = [-0.86416, 0.064348, 0.001718, -0.05271];
    const RATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001];
    const CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0];
    const CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0];
    const COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0];
    const COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0];
    const ALGEBRAIC_VALUES = [
      0.0, 6.039422, -5.198258, 0.022996, 0.112959, 6.787581, 0.112665, 0.018857, 0.032306, 0.140793
    ];
    const ALGEBRAIC_ABS_TOLS = [
      0.0, 0.00001, 0.000001, 0.000001, 0.000001, 0.000001, 0.000001, 0.000001, 0.000001, 0.000001
    ];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.BICGSTAB;

    odeModel.run(
      document,
      STATE_VALUES,
      STATE_ABS_TOLS,
      RATE_VALUES,
      RATE_ABS_TOLS,
      CONSTANT_VALUES,
      CONSTANT_ABS_TOLS,
      COMPUTED_CONSTANT_VALUES,
      COMPUTED_CONSTANT_ABS_TOLS,
      ALGEBRAIC_VALUES,
      ALGEBRAIC_ABS_TOLS
    );
  });

  test('Solve with TFQMR linear solver', () => {
    const STATE_VALUES = [9.5181, 0.367396, 0.016121, 0.491122];
    const STATE_ABS_TOLS = [0.0001, 0.000001, 0.000001, 0.000001];
    const RATE_VALUES = [-0.864229, 0.064343, 0.001718, -0.052706];
    const RATE_ABS_TOLS = [0.00001, 0.000001, 0.000001, 0.000001];
    const CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0];
    const CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0];
    const COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0];
    const COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0];
    const ALGEBRAIC_VALUES = [
      0.0, 6.03933, -5.1981, 0.023001, 0.112961, 6.78747, 0.112663, 0.018857, 0.032307, 0.140793
    ];
    const ALGEBRAIC_ABS_TOLS = [
      0.0, 0.00001, 0.0001, 0.000001, 0.000001, 0.00001, 0.000001, 0.000001, 0.000001, 0.000001
    ];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.TFQMR;

    odeModel.run(
      document,
      STATE_VALUES,
      STATE_ABS_TOLS,
      RATE_VALUES,
      RATE_ABS_TOLS,
      CONSTANT_VALUES,
      CONSTANT_ABS_TOLS,
      COMPUTED_CONSTANT_VALUES,
      COMPUTED_CONSTANT_ABS_TOLS,
      ALGEBRAIC_VALUES,
      ALGEBRAIC_ABS_TOLS
    );
  });

  test('Solve with GMRES linear solver and no preconditioner', () => {
    const STATE_VALUES = [-63.887, 0.13501, 0.984334, 0.74097];
    const STATE_ABS_TOLS = [0.001, 0.00001, 0.000001, 0.00001];
    const RATE_VALUES = [49.72, -0.12812, -0.05099, 0.09854];
    const RATE_ABS_TOLS = [0.001, 0.00001, 0.00001, 0.00001];
    const CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0];
    const CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0];
    const COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0];
    const COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0];
    const ALGEBRAIC_VALUES = [0.0, -15.982, -823.517, 789.779, 3.9699, 0.11498, 0.00287, 0.96734, 0.54134, 0.056246];
    const ALGEBRAIC_ABS_TOLS = [0.0, 0.001, 0.001, 0.001, 0.0001, 0.00001, 0.00001, 0.00001, 0.00001, 0.000001];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.GMRES;
    solver.preconditioner = loc.SolverCvode.Preconditioner.NO;

    odeModel.run(
      document,
      STATE_VALUES,
      STATE_ABS_TOLS,
      RATE_VALUES,
      RATE_ABS_TOLS,
      CONSTANT_VALUES,
      CONSTANT_ABS_TOLS,
      COMPUTED_CONSTANT_VALUES,
      COMPUTED_CONSTANT_ABS_TOLS,
      ALGEBRAIC_VALUES,
      ALGEBRAIC_ABS_TOLS
    );
  });

  test('Solve with BiCGStab linear solver and no preconditioner', () => {
    const STATE_VALUES = [-63.886, 0.13501, 0.984333, 0.74097];
    const STATE_ABS_TOLS = [0.001, 0.00001, 0.000001, 0.00001];
    const RATE_VALUES = [49.719, -0.12812, -0.050992, 0.09854];
    const RATE_ABS_TOLS = [0.001, 0.00001, 0.0001, 0.00001];
    const CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0];
    const CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0];
    const COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0];
    const COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0];
    const ALGEBRAIC_VALUES = [0.0, -15.9819, -823.52, 789.779, 3.9699, 0.11499, 0.00287, 0.96735, 0.54133, 0.056246];
    const ALGEBRAIC_ABS_TOLS = [0.0, 0.0001, 0.01, 0.001, 0.0001, 0.00001, 0.00001, 0.00001, 0.00001, 0.000001];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.BICGSTAB;
    solver.preconditioner = loc.SolverCvode.Preconditioner.NO;

    odeModel.run(
      document,
      STATE_VALUES,
      STATE_ABS_TOLS,
      RATE_VALUES,
      RATE_ABS_TOLS,
      CONSTANT_VALUES,
      CONSTANT_ABS_TOLS,
      COMPUTED_CONSTANT_VALUES,
      COMPUTED_CONSTANT_ABS_TOLS,
      ALGEBRAIC_VALUES,
      ALGEBRAIC_ABS_TOLS
    );
  });

  test('Solve with TFQMR linear solver and no preconditioner', () => {
    const STATE_VALUES = [-63.886, 0.13501, 0.98433, 0.74097];
    const STATE_ABS_TOLS = [0.001, 0.00001, 0.00001, 0.00001];
    const RATE_VALUES = [49.719, -0.12812, -0.05099, 0.09854];
    const RATE_ABS_TOLS = [0.01, 0.00001, 0.00001, 0.00001];
    const CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0];
    const CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0];
    const COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0];
    const COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0];
    const ALGEBRAIC_VALUES = [0.0, -15.982, -823.52, 789.78, 3.9699, 0.11499, 0.00287, 0.96735, 0.54133, 0.056246];
    const ALGEBRAIC_ABS_TOLS = [0.0, 0.001, 0.01, 0.01, 0.0001, 0.00001, 0.00001, 0.00001, 0.00001, 0.000001];

    const file = new loc.File(utils.resourcePath('api/solver/ode.cellml'));

    file.setContents(utils.fileContents(file.path));

    const document = new loc.SedDocument(file);
    const simulation = document.simulations[0];
    const solver = simulation.odeSolver;

    solver.linearSolver = loc.SolverCvode.LinearSolver.TFQMR;
    solver.preconditioner = loc.SolverCvode.Preconditioner.NO;

    odeModel.run(
      document,
      STATE_VALUES,
      STATE_ABS_TOLS,
      RATE_VALUES,
      RATE_ABS_TOLS,
      CONSTANT_VALUES,
      CONSTANT_ABS_TOLS,
      COMPUTED_CONSTANT_VALUES,
      COMPUTED_CONSTANT_ABS_TOLS,
      ALGEBRAIC_VALUES,
      ALGEBRAIC_ABS_TOLS
    );
  });
});
