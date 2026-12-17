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
import ode_model
import utils
from utils import assert_issues


def test_maximum_step_value_with_invalid_number():
    MAXIMUM_STEP = -1.234
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task instance | CVODE: the maximum step cannot be equal to -1.234. It must be greater or equal to 0.",
        ]
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.maximum_step = MAXIMUM_STEP

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_maximum_number_of_steps_value_with_invalid_number():
    MAXIMUM_NUMBER_OF_STEPS = 0
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task instance | CVODE: the maximum number of steps cannot be equal to 0. It must be greater than 0.",
        ]
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.maximum_number_of_steps = MAXIMUM_NUMBER_OF_STEPS

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_banded_linear_solver_and_upper_half_bandwidth_value_with_number_too_small():
    UPPER_HALF_BANDWIDTH = -1
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task instance | CVODE: the upper half-bandwidth cannot be equal to -1. It must be between 0 and 3.",
        ]
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Banded
    solver.upper_half_bandwidth = UPPER_HALF_BANDWIDTH

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_banded_linear_solver_and_upper_half_bandwidth_value_with_number_too_big():
    UPPER_HALF_BANDWIDTH = 4
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task instance | CVODE: the upper half-bandwidth cannot be equal to 4. It must be between 0 and 3.",
        ]
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Banded
    solver.upper_half_bandwidth = UPPER_HALF_BANDWIDTH

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_banded_linear_solver_and_lower_half_bandwidth_value_with_number_too_small():
    LOWER_HALF_BANDWIDTH = -1
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task instance | CVODE: the lower half-bandwidth cannot be equal to -1. It must be between 0 and 3.",
        ]
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Banded
    solver.lower_half_bandwidth = LOWER_HALF_BANDWIDTH

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_banded_linear_solver_and_lower_half_bandwidth_value_with_number_too_big():
    LOWER_HALF_BANDWIDTH = 4
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task instance | CVODE: the lower half-bandwidth cannot be equal to 4. It must be between 0 and 3.",
        ]
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Banded
    solver.lower_half_bandwidth = LOWER_HALF_BANDWIDTH

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_relative_tolerance_value_with_invalid_number():
    RELATIVE_TOLERANCE = -1.234
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task instance | CVODE: the relative tolerance cannot be equal to -1.234. It must be greater or equal to 0.",
        ]
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.relative_tolerance = RELATIVE_TOLERANCE

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_absolute_tolerance_value_with_invalid_number():
    ABSOLUTE_TOLERANCE = -1.234
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task instance | CVODE: the absolute tolerance cannot be equal to -1.234. It must be greater or equal to 0.",
        ]
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.absolute_tolerance = ABSOLUTE_TOLERANCE

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_solve():
    STATE_VALUES = [-63.886, 0.135007, 0.984333, 0.74097]
    STATE_ABS_TOLS = [0.001, 0.00001, 0.000001, 0.00001]
    RATE_VALUES = [49.719, -0.128117, -0.05099, 0.09854]
    RATE_ABS_TOLS = [0.001, 0.000001, 0.00001, 0.00001]
    CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0]
    CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0]
    COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0]
    COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0]
    ALGEBRAIC_VALUES = [
        0.0,
        -15.9819,
        -823.517,
        789.779,
        3.9699,
        0.11499,
        0.00287,
        0.96735,
        0.54133,
        0.056246,
    ]
    ALGEBRAIC_ABS_TOLS = [
        0.0,
        0.0001,
        0.001,
        0.001,
        0.0001,
        0.00001,
        0.00001,
        0.00001,
        0.00001,
        0.000001,
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)

    ode_model.run(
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
        ALGEBRAIC_ABS_TOLS,
    )


def test_solve_without_interpolate_solution():
    STATE_VALUES = [-63.886395, 0.135008, 0.984334, 0.740972]
    STATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001]
    RATE_VALUES = [49.719508, -0.128118, -0.050992, 0.098545]
    RATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001]
    CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0]
    CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0]
    COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0]
    COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0]
    ALGEBRAIC_VALUES = [
        0.0,
        -15.982019,
        -823.51695,
        789.77946,
        3.969916,
        0.114985,
        0.00287,
        0.967348,
        0.541337,
        0.056246,
    ]
    ALGEBRAIC_ABS_TOLS = [
        0.0,
        0.000001,
        0.00001,
        0.00001,
        0.000001,
        0.000001,
        0.00001,
        0.000001,
        0.000001,
        0.000001,
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.interpolate_solution = False

    ode_model.run(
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
        ALGEBRAIC_ABS_TOLS,
    )


def test_solve_with_adams_moulton_integration_method():
    STATE_VALUES = [-63.89, 0.13501, 0.98434, 0.74097]
    STATE_ABS_TOLS = [0.01, 0.0001, 0.0001, 0.0001]
    RATE_VALUES = [49.720, -0.12812, -0.05099, 0.09855]
    RATE_ABS_TOLS = [0.01, 0.0001, 0.0001, 0.0001]
    CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0]
    CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0]
    COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0]
    COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0]
    ALGEBRAIC_VALUES = [
        0.0,
        -15.98,
        -823.52,
        789.78,
        3.97,
        0.11499,
        0.002869,
        0.96735,
        0.5413,
        0.05625,
    ]
    ALGEBRAIC_ABS_TOLS = [
        0.0,
        0.01,
        0.1,
        0.01,
        0.01,
        0.0001,
        0.00001,
        0.0001,
        0.0001,
        0.00001,
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.integration_method = loc.SolverCvode.IntegrationMethod.AdamsMoulton

    ode_model.run(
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
        ALGEBRAIC_ABS_TOLS,
    )


def test_solve_with_functional_iteration_type():
    STATE_VALUES = [-63.886, 0.13501, 0.984334, 0.74097]
    STATE_ABS_TOLS = [0.001, 0.00001, 0.000001, 0.00001]
    RATE_VALUES = [49.719, -0.12812, -0.05099, 0.09854]
    RATE_ABS_TOLS = [0.001, 0.00001, 0.00001, 0.00001]
    CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0]
    CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0]
    COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0]
    COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0]
    ALGEBRAIC_VALUES = [
        0.0,
        -15.982,
        -823.52,
        789.78,
        3.9699,
        0.11499,
        0.00287,
        0.96735,
        0.54134,
        0.056246,
    ]
    ALGEBRAIC_ABS_TOLS = [
        0.0,
        0.001,
        0.01,
        0.01,
        0.0001,
        0.00001,
        0.00001,
        0.00001,
        0.00001,
        0.000001,
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.iteration_type = loc.SolverCvode.IterationType.Functional

    ode_model.run(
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
        ALGEBRAIC_ABS_TOLS,
    )


def test_solve_with_banded_linear_solver():
    STATE_VALUES = [-54.958, 0.11472, 0.97137, 0.756967]
    STATE_ABS_TOLS = [0.001, 0.00001, 0.00001, 0.000001]
    RATE_VALUES = [47.190, -0.10201, -0.09312, 0.06289]
    RATE_ABS_TOLS = [0.01, 0.00001, 0.00001, 0.00001]
    CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0]
    CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0]
    COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0]
    COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0]
    ALGEBRAIC_VALUES = [
        0.0,
        -13.304,
        -791.43,
        757.5,
        3.1534,
        0.18883,
        0.004484,
        0.92385,
        0.4547,
        0.062887,
    ]
    ALGEBRAIC_ABS_TOLS = [
        0.0,
        0.001,
        0.01,
        0.1,
        0.0001,
        0.00001,
        0.000001,
        0.00001,
        0.0001,
        0.000001,
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Banded

    ode_model.run(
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
        ALGEBRAIC_ABS_TOLS,
    )


def test_solve_with_diagonal_linear_solver():
    STATE_VALUES = [-63.88, 0.13501, 0.98433, 0.74097]
    STATE_ABS_TOLS = [0.01, 0.00001, 0.00001, 0.00001]
    RATE_VALUES = [49.72, -0.12812, -0.05099, 0.09854]
    RATE_ABS_TOLS = [0.01, 0.0001, 0.00001, 0.00001]
    CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0]
    CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0]
    COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0]
    COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0]
    ALGEBRAIC_VALUES = [
        0.0,
        -15.98,
        -823.52,
        789.78,
        3.9699,
        0.11498,
        0.00287,
        0.96735,
        0.54134,
        0.056246,
    ]
    ALGEBRAIC_ABS_TOLS = [
        0.0,
        0.01,
        0.1,
        0.1,
        0.001,
        0.0001,
        0.00001,
        0.00001,
        0.0001,
        0.00001,
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Diagonal

    ode_model.run(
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
        ALGEBRAIC_ABS_TOLS,
    )


def test_solve_with_gmres_linear_solver():
    STATE_VALUES = [9.518468, 0.367366, 0.01612, 0.491145]
    STATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001]
    RATE_VALUES = [-0.864155, 0.064348, 0.001718, -0.052711]
    RATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001]
    CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0]
    CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0]
    COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0]
    COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0]
    ALGEBRAIC_VALUES = [
        0.0,
        6.03944,
        -5.198281,
        0.022996,
        0.112958,
        6.787605,
        0.112665,
        0.018857,
        0.032306,
        0.140794,
    ]
    ALGEBRAIC_ABS_TOLS = [
        0.0,
        0.00001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Gmres

    ode_model.run(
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
        ALGEBRAIC_ABS_TOLS,
    )


def test_solve_with_bicgstab_linear_solver():
    STATE_VALUES = [9.518406, 0.36737, 0.016121, 0.491141]
    STATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001]
    RATE_VALUES = [-0.864160, 0.064348, 0.001718, -0.052710]
    RATE_ABS_TOLS = [0.000001, 0.000001, 0.000001, 0.000001]
    CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0]
    CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0]
    COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0]
    COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0]
    ALGEBRAIC_VALUES = [
        0.0,
        6.039422,
        -5.198258,
        0.022996,
        0.112959,
        6.787581,
        0.112665,
        0.018857,
        0.032306,
        0.140793,
    ]
    ALGEBRAIC_ABS_TOLS = [
        0.0,
        0.00001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Bicgstab

    ode_model.run(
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
        ALGEBRAIC_ABS_TOLS,
    )


def test_solve_with_tfqmr_linear_solver():
    STATE_VALUES = [9.5181, 0.367396, 0.016121, 0.491122]
    STATE_ABS_TOLS = [0.0001, 0.000001, 0.000001, 0.000001]
    RATE_VALUES = [-0.864229, 0.064343, 0.001718, -0.052706]
    RATE_ABS_TOLS = [0.00001, 0.000001, 0.000001, 0.000001]
    CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0]
    CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0]
    COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0]
    COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0]
    ALGEBRAIC_VALUES = [
        0.0,
        6.03933,
        -5.1981,
        0.023001,
        0.112961,
        6.78747,
        0.112663,
        0.018857,
        0.032307,
        0.140793,
    ]
    ALGEBRAIC_ABS_TOLS = [
        0.0,
        0.00001,
        0.0001,
        0.000001,
        0.000001,
        0.00001,
        0.000001,
        0.000001,
        0.000001,
        0.000001,
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Tfqmr

    ode_model.run(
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
        ALGEBRAIC_ABS_TOLS,
    )


def test_solve_with_gmres_linear_solver_and_no_preconditioner():
    STATE_VALUES = [-63.887, 0.13501, 0.984334, 0.74097]
    STATE_ABS_TOLS = [0.001, 0.00001, 0.000001, 0.00001]
    RATE_VALUES = [49.720, -0.12812, -0.05099, 0.09854]
    RATE_ABS_TOLS = [0.001, 0.00001, 0.00001, 0.00001]
    CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0]
    CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0]
    COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0]
    COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0]
    ALGEBRAIC_VALUES = [
        0.0,
        -15.982,
        -823.517,
        789.779,
        3.9699,
        0.11498,
        0.00287,
        0.96734,
        0.54134,
        0.056246,
    ]
    ALGEBRAIC_ABS_TOLS = [
        0.0,
        0.001,
        0.001,
        0.001,
        0.0001,
        0.00001,
        0.00001,
        0.00001,
        0.00001,
        0.000001,
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Gmres
    solver.preconditioner = loc.SolverCvode.Preconditioner.No

    ode_model.run(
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
        ALGEBRAIC_ABS_TOLS,
    )


def test_solve_with_bicgstab_linear_solver_and_no_preconditioner():
    STATE_VALUES = [-63.886, 0.13501, 0.984333, 0.74097]
    STATE_ABS_TOLS = [0.001, 0.00001, 0.000001, 0.00001]
    RATE_VALUES = [49.719, -0.12812, -0.050992, 0.09854]
    RATE_ABS_TOLS = [0.001, 0.00001, 0.0001, 0.00001]
    CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0]
    CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0]
    COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0]
    COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0]
    ALGEBRAIC_VALUES = [
        0.0,
        -15.9819,
        -823.52,
        789.779,
        3.9699,
        0.11499,
        0.00287,
        0.96735,
        0.54133,
        0.056246,
    ]
    ALGEBRAIC_ABS_TOLS = [
        0.0,
        0.0001,
        0.01,
        0.001,
        0.0001,
        0.00001,
        0.00001,
        0.00001,
        0.00001,
        0.000001,
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Bicgstab
    solver.preconditioner = loc.SolverCvode.Preconditioner.No

    ode_model.run(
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
        ALGEBRAIC_ABS_TOLS,
    )


def test_solve_with_tfqmr_linear_solver_and_no_preconditioner():
    STATE_VALUES = [-63.886, 0.13501, 0.98433, 0.74097]
    STATE_ABS_TOLS = [0.001, 0.00001, 0.00001, 0.00001]
    RATE_VALUES = [49.719, -0.12812, -0.05099, 0.09854]
    RATE_ABS_TOLS = [0.01, 0.00001, 0.00001, 0.00001]
    CONSTANT_VALUES = [1.0, 0.0, 0.3, 120.0, 36.0]
    CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0, 0.0, 0.0]
    COMPUTED_CONSTANT_VALUES = [-10.613, -115.0, 12.0]
    COMPUTED_CONSTANT_ABS_TOLS = [0.0, 0.0, 0.0]
    ALGEBRAIC_VALUES = [
        0.0,
        -15.982,
        -823.52,
        789.78,
        3.9699,
        0.11499,
        0.00287,
        0.96735,
        0.54133,
        0.056246,
    ]
    ALGEBRAIC_ABS_TOLS = [
        0.0,
        0.001,
        0.01,
        0.01,
        0.0001,
        0.00001,
        0.00001,
        0.00001,
        0.00001,
        0.000001,
    ]

    file = loc.File(utils.resource_path("api/solver/ode.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    solver = simulation.ode_solver

    solver.linear_solver = loc.SolverCvode.LinearSolver.Tfqmr
    solver.preconditioner = loc.SolverCvode.Preconditioner.No

    ode_model.run(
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
        ALGEBRAIC_ABS_TOLS,
    )
