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


def test_solver_cvode():
    MAXIMUM_STEP = 1.23
    MAXIMUM_NUMBER_OF_STEPS = 123
    INTEGRATION_METHOD = loc.SolverCvode.IntegrationMethod.AdamsMoulton
    ITERATION_TYPE = loc.SolverCvode.IterationType.Functional
    LINEAR_SOLVER = loc.SolverCvode.LinearSolver.Gmres
    PRECONDITIONER = loc.SolverCvode.Preconditioner.No
    UPPER_HALF_BANDWIDTH = 3
    LOWER_HALF_BANDWIDTH = 5
    RELATIVE_TOLERANCE = 1.23e-5
    ABSOLUTE_TOLERANCE = 3.45e-7
    INTERPOLATE_SOLUTION = False

    solver = loc.SolverCvode()

    assert solver.type == loc.Solver.Type.Ode
    assert solver.id == "KISAO:0000019"
    assert solver.name == "CVODE"

    assert solver.maximum_step == 0.0
    assert solver.maximum_number_of_steps == 500
    assert solver.integration_method == loc.SolverCvode.IntegrationMethod.Bdf
    assert solver.iteration_type == loc.SolverCvode.IterationType.Newton
    assert solver.linear_solver == loc.SolverCvode.LinearSolver.Dense
    assert solver.preconditioner == loc.SolverCvode.Preconditioner.Banded
    assert solver.upper_half_bandwidth == 0
    assert solver.lower_half_bandwidth == 0
    assert solver.relative_tolerance == 1e-07
    assert solver.absolute_tolerance == 1e-07
    assert solver.interpolate_solution

    solver.maximum_step = MAXIMUM_STEP
    solver.maximum_number_of_steps = MAXIMUM_NUMBER_OF_STEPS
    solver.integration_method = INTEGRATION_METHOD
    solver.iteration_type = ITERATION_TYPE
    solver.linear_solver = LINEAR_SOLVER
    solver.preconditioner = PRECONDITIONER
    solver.upper_half_bandwidth = UPPER_HALF_BANDWIDTH
    solver.lower_half_bandwidth = LOWER_HALF_BANDWIDTH
    solver.relative_tolerance = RELATIVE_TOLERANCE
    solver.absolute_tolerance = ABSOLUTE_TOLERANCE
    solver.interpolate_solution = INTERPOLATE_SOLUTION

    assert solver.maximum_step == MAXIMUM_STEP
    assert solver.maximum_number_of_steps == MAXIMUM_NUMBER_OF_STEPS
    assert solver.integration_method == INTEGRATION_METHOD
    assert solver.iteration_type == ITERATION_TYPE
    assert solver.linear_solver == LINEAR_SOLVER
    assert solver.preconditioner == PRECONDITIONER
    assert solver.upper_half_bandwidth == UPPER_HALF_BANDWIDTH
    assert solver.lower_half_bandwidth == LOWER_HALF_BANDWIDTH
    assert solver.relative_tolerance == RELATIVE_TOLERANCE
    assert solver.absolute_tolerance == ABSOLUTE_TOLERANCE
    assert solver.interpolate_solution == INTERPOLATE_SOLUTION


def test_solver_forward_euler():
    STEP = 0.123

    solver = loc.SolverForwardEuler()

    assert solver.type == loc.Solver.Type.Ode
    assert solver.id == "KISAO:0000030"
    assert solver.name == "Forward Euler"

    assert solver.step == 1.0

    solver.step = STEP

    assert solver.step == STEP


def test_solver_fourth_order_runge_kutta():
    STEP = 0.123

    solver = loc.SolverFourthOrderRungeKutta()

    assert solver.type == loc.Solver.Type.Ode
    assert solver.id == "KISAO:0000032"
    assert solver.name == "Fourth-order Runge-Kutta"

    assert solver.step == 1.0

    solver.step = STEP

    assert solver.step == STEP


def test_solver_heun():
    STEP = 0.123

    solver = loc.SolverHeun()

    assert solver.type == loc.Solver.Type.Ode
    assert solver.id == "KISAO:0000301"
    assert solver.name == "Heun"

    assert solver.step == 1.0

    solver.step = STEP

    assert solver.step == STEP


def test_solver_kinsol():
    MAXIMUM_NUMBER_OF_ITERATIONS = 123
    LINEAR_SOLVER = loc.SolverKinsol.LinearSolver.Gmres
    UPPER_HALF_BANDWIDTH = 3
    LOWER_HALF_BANDWIDTH = 5

    solver = loc.SolverKinsol()

    assert solver.type == loc.Solver.Type.Nla
    assert solver.id == "KISAO:0000282"
    assert solver.name == "KINSOL"

    assert solver.maximum_number_of_iterations == 200
    assert solver.linear_solver == loc.SolverKinsol.LinearSolver.Dense
    assert solver.upper_half_bandwidth == 0
    assert solver.lower_half_bandwidth == 0

    solver.maximum_number_of_iterations = MAXIMUM_NUMBER_OF_ITERATIONS
    solver.linear_solver = LINEAR_SOLVER
    solver.upper_half_bandwidth = UPPER_HALF_BANDWIDTH
    solver.lower_half_bandwidth = LOWER_HALF_BANDWIDTH

    assert solver.maximum_number_of_iterations == MAXIMUM_NUMBER_OF_ITERATIONS
    assert solver.linear_solver == LINEAR_SOLVER
    assert solver.upper_half_bandwidth == UPPER_HALF_BANDWIDTH
    assert solver.lower_half_bandwidth == LOWER_HALF_BANDWIDTH


def test_solver_second_order_runge_kutta():
    STEP = 0.123

    solver = loc.SolverSecondOrderRungeKutta()

    assert solver.type == loc.Solver.Type.Ode
    assert solver.id == "KISAO:0000381"
    assert solver.name == "Second-order Runge-Kutta"

    assert solver.step == 1.0

    solver.step = STEP

    assert solver.step == STEP
