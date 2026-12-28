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

const loc = await libOpenCOR();

test.describe('Solver basic tests', () => {
  test('Solver CVODE', () => {
    const MAXIMUM_STEP = 1.23;
    const MAXIMUM_NUMBER_OF_STEPS = 123;
    const INTEGRATION_METHOD = loc.SolverCvode.IntegrationMethod.ADAMS_MOULTON;
    const ITERATION_TYPE = loc.SolverCvode.IterationType.FUNCTIONAL;
    const LINEAR_SOLVER = loc.SolverCvode.LinearSolver.GMRES;
    const PRECONDITIONER = loc.SolverCvode.Preconditioner.NO;
    const UPPER_HALF_BANDWIDTH = 3;
    const LOWER_HALF_BANDWIDTH = 5;
    const RELATIVE_TOLERANCE = 1.23e-5;
    const ABSOLUTE_TOLERANCE = 3.45e-7;
    const INTERPOLATE_SOLUTION = false;

    const solver = new loc.SolverCvode();

    assert.strictEqual(solver.type.value, loc.Solver.Type.ODE.value);
    assert.strictEqual(solver.id, 'KISAO:0000019');
    assert.strictEqual(solver.name, 'CVODE');

    assert.strictEqual(solver.maximumStep, 0.0);
    assert.strictEqual(solver.maximumNumberOfSteps, 500);
    assert.strictEqual(solver.integrationMethod, loc.SolverCvode.IntegrationMethod.BDF);
    assert.strictEqual(solver.iterationType, loc.SolverCvode.IterationType.NEWTON);
    assert.strictEqual(solver.linearSolver, loc.SolverCvode.LinearSolver.DENSE);
    assert.strictEqual(solver.preconditioner, loc.SolverCvode.Preconditioner.BANDED);
    assert.strictEqual(solver.upperHalfBandwidth, 0);
    assert.strictEqual(solver.lowerHalfBandwidth, 0);
    assert.strictEqual(solver.relativeTolerance, 1e-7);
    assert.strictEqual(solver.absoluteTolerance, 1e-7);
    assert.strictEqual(solver.interpolateSolution, true);

    solver.maximumStep = MAXIMUM_STEP;
    solver.maximumNumberOfSteps = MAXIMUM_NUMBER_OF_STEPS;
    solver.integrationMethod = INTEGRATION_METHOD;
    solver.iterationType = ITERATION_TYPE;
    solver.linearSolver = LINEAR_SOLVER;
    solver.preconditioner = PRECONDITIONER;
    solver.upperHalfBandwidth = UPPER_HALF_BANDWIDTH;
    solver.lowerHalfBandwidth = LOWER_HALF_BANDWIDTH;
    solver.relativeTolerance = RELATIVE_TOLERANCE;
    solver.absoluteTolerance = ABSOLUTE_TOLERANCE;
    solver.interpolateSolution = INTERPOLATE_SOLUTION;

    assert.strictEqual(solver.maximumStep, MAXIMUM_STEP);
    assert.strictEqual(solver.maximumNumberOfSteps, MAXIMUM_NUMBER_OF_STEPS);
    assert.strictEqual(solver.integrationMethod, INTEGRATION_METHOD);
    assert.strictEqual(solver.iterationType, ITERATION_TYPE);
    assert.strictEqual(solver.linearSolver, LINEAR_SOLVER);
    assert.strictEqual(solver.preconditioner, PRECONDITIONER);
    assert.strictEqual(solver.upperHalfBandwidth, UPPER_HALF_BANDWIDTH);
    assert.strictEqual(solver.lowerHalfBandwidth, LOWER_HALF_BANDWIDTH);
    assert.strictEqual(solver.relativeTolerance, RELATIVE_TOLERANCE);
    assert.strictEqual(solver.absoluteTolerance, ABSOLUTE_TOLERANCE);
    assert.strictEqual(solver.interpolateSolution, INTERPOLATE_SOLUTION);
  });

  test('Solver Forward Euler', () => {
    const STEP = 0.123;

    const solver = new loc.SolverForwardEuler();

    assert.strictEqual(solver.type.value, loc.Solver.Type.ODE.value);
    assert.strictEqual(solver.id, 'KISAO:0000030');
    assert.strictEqual(solver.name, 'Forward Euler');

    assert.strictEqual(solver.step, 1.0);

    solver.step = STEP;

    assert.strictEqual(solver.step, STEP);
  });

  test('Solver fourth-order Runge-Kutta', () => {
    const STEP = 0.123;

    const solver = new loc.SolverFourthOrderRungeKutta();

    assert.strictEqual(solver.type.value, loc.Solver.Type.ODE.value);
    assert.strictEqual(solver.id, 'KISAO:0000032');
    assert.strictEqual(solver.name, 'Fourth-order Runge-Kutta');

    assert.strictEqual(solver.step, 1.0);

    solver.step = STEP;

    assert.strictEqual(solver.step, STEP);
  });

  test('Solver Heun', () => {
    const STEP = 0.123;

    const solver = new loc.SolverHeun();

    assert.strictEqual(solver.type.value, loc.Solver.Type.ODE.value);
    assert.strictEqual(solver.id, 'KISAO:0000301');
    assert.strictEqual(solver.name, 'Heun');

    assert.strictEqual(solver.step, 1.0);

    solver.step = STEP;

    assert.strictEqual(solver.step, STEP);
  });

  test('Solver KINSOL', () => {
    const MAXIMUM_NUMBER_OF_ITERATIONS = 123;
    const LINEAR_SOLVER = loc.SolverKinsol.LinearSolver.GMRES;
    const UPPER_HALF_BANDWIDTH = 3;
    const LOWER_HALF_BANDWIDTH = 5;

    const solver = new loc.SolverKinsol();

    assert.strictEqual(solver.type.value, loc.Solver.Type.NLA.value);
    assert.strictEqual(solver.id, 'KISAO:0000282');
    assert.strictEqual(solver.name, 'KINSOL');

    assert.strictEqual(solver.maximumNumberOfIterations, 200);
    assert.strictEqual(solver.linearSolver, loc.SolverKinsol.LinearSolver.DENSE);
    assert.strictEqual(solver.upperHalfBandwidth, 0);
    assert.strictEqual(solver.lowerHalfBandwidth, 0);

    solver.maximumNumberOfIterations = MAXIMUM_NUMBER_OF_ITERATIONS;
    solver.linearSolver = LINEAR_SOLVER;
    solver.upperHalfBandwidth = UPPER_HALF_BANDWIDTH;
    solver.lowerHalfBandwidth = LOWER_HALF_BANDWIDTH;

    assert.strictEqual(solver.maximumNumberOfIterations, MAXIMUM_NUMBER_OF_ITERATIONS);
    assert.strictEqual(solver.linearSolver, LINEAR_SOLVER);
    assert.strictEqual(solver.upperHalfBandwidth, UPPER_HALF_BANDWIDTH);
    assert.strictEqual(solver.lowerHalfBandwidth, LOWER_HALF_BANDWIDTH);
  });

  test('Solver second-order Runge-Kutta', () => {
    const STEP = 0.123;

    const solver = new loc.SolverSecondOrderRungeKutta();

    assert.strictEqual(solver.type.value, loc.Solver.Type.ODE.value);
    assert.strictEqual(solver.id, 'KISAO:0000381');
    assert.strictEqual(solver.name, 'Second-order Runge-Kutta');

    assert.strictEqual(solver.step, 1.0);

    solver.step = STEP;

    assert.strictEqual(solver.step, STEP);
  });
});
