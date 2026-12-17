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
import time
import utils
from utils import assert_issues


def test_no_file():
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "The simulation experiment description does not contain any tasks to run.",
        ],
    ]

    document = loc.SedDocument()
    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)
    assert instance.progress == 0.0

    # Make sure that the issues are still present after "running" the instance.

    assert instance.run() == 0.0
    assert_issues(instance, EXPECTED_ISSUES)


def test_empty_model():
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Model: the CellML file is empty.",
        ],
    ]

    file = loc.File(utils.resource_path("api/sed/empty.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_cellml_file_with_invalid_imports():
    IMPORTER_ERROR_START = "Task | Model | CellML | Importer: "

    file = loc.File(
        utils.resource_path("support/cellml/model_with_invalid_imports.cellml")
    )
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert instance.issue_count == 1
    assert instance.issue(0).type == loc.Issue.Type.Error
    assert instance.issue(0).description.startswith(IMPORTER_ERROR_START)


def test_cellml_file_with_imports():
    # Note #1: the model is such that dx/dt = -x with x(0) = 1, i.e. x(t) = exp(-t).
    # Note #2: this has no JavaScript equivalent since our JavaScript bindings never retrieve the contents of a file, so
    #          an imported file is never retrieved.

    ABS_TOL = 1e-5

    file = loc.File(
        utils.resource_path("support/cellml/model_with_nested_imports/model.cellml")
    )
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert not instance.has_issues

    instance.run()

    assert not instance.has_issues

    instance_task = instance.tasks[0]
    voi = instance_task.voi
    state = instance_task.state(0)

    assert len(voi) > 1

    for i in range(len(voi)):
        assert math.isclose(state[i], math.exp(-voi[i]), abs_tol=ABS_TOL)


def test_cellml_file_with_in_memory_imports():
    # Note #1: the model is such that dx/dt = -x with x(0) = 1, i.e. x(t) = exp(-t).
    # Note #2: the imported files are only available in memory, so they must be available before the contents of the
    #          importing file are set.

    ABS_TOL = 1e-5
    BASE_URL = "https://example.com/model_with_nested_imports/"
    FILE_NAMES = ["units.cellml", "components/component.cellml", "model.cellml"]

    files = []

    for file_name in FILE_NAMES:
        file = loc.File(BASE_URL + file_name, False)

        file.contents = utils.text_to_list(
            utils.text_file_contents(
                utils.resource_path(
                    "support/cellml/model_with_nested_imports/" + file_name
                )
            )
        )

        files.append(file)

    document = loc.SedDocument(files[-1])
    instance = document.instantiate()

    assert not instance.has_issues

    instance.run()

    assert not instance.has_issues

    instance_task = instance.tasks[0]
    voi = instance_task.voi
    state = instance_task.state(0)

    assert len(voi) > 1

    for i in range(len(voi)):
        assert math.isclose(state[i], math.exp(-voi[i]), abs_tol=ABS_TOL)


def test_omex_file_with_cellml_file_with_imports():
    # Note: the model is such that dx/dt = -x with x(0) = 1, i.e. x(t) = exp(-t).

    ABS_TOL = 1e-5

    file = loc.File(utils.resource_path("support/omex/model_with_nested_imports.omex"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert not instance.has_issues

    instance.run()

    assert not instance.has_issues

    instance_task = instance.tasks[0]
    voi = instance_task.voi
    state = instance_task.state(0)

    assert len(voi) > 1

    for i in range(len(voi)):
        assert math.isclose(state[i], math.exp(-voi[i]), abs_tol=ABS_TOL)


def test_hh52_with_imports():
    with_imports_file = loc.File(utils.resource_path("api/file/hh52_with_imports.omex"))
    with_imports_document = loc.SedDocument(with_imports_file)
    with_imports_instance = with_imports_document.instantiate()

    without_imports_file = loc.File(
        utils.resource_path("api/file/hh52_without_imports.omex")
    )
    without_imports_document = loc.SedDocument(without_imports_file)
    without_imports_instance = without_imports_document.instantiate()

    assert not with_imports_instance.has_issues
    assert not without_imports_instance.has_issues

    with_imports_instance.run()
    without_imports_instance.run()

    assert not with_imports_instance.has_issues
    assert not without_imports_instance.has_issues

    with_imports_task = with_imports_instance.tasks[0]
    without_imports_task = without_imports_instance.tasks[0]

    assert len(with_imports_task.voi) > 1
    assert len(with_imports_task.voi) == len(without_imports_task.voi)
    assert with_imports_task.state_count == without_imports_task.state_count

    for i in range(len(with_imports_task.voi)):
        assert math.isclose(with_imports_task.voi[i], without_imports_task.voi[i])

    for i in range(with_imports_task.state_count):
        for j in range(len(with_imports_task.voi)):
            assert math.isclose(
                with_imports_task.state(i)[j],
                without_imports_task.state(i)[j],
            )


def test_invalid_cellml_file():
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Model: the CellML file is invalid.",
        ],
        [
            loc.Issue.Type.Error,
            "Task | Model | CellML | Analyser: equation 'x+y+z' in component 'my_component' is not an equality statement (i.e. LHS = RHS).",
        ],
    ]

    file = loc.File(utils.resource_path("error.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_cellml_file_with_units_prefix_out_of_range():
    # Note: libCellML handles such a units prefix by catching the std::out_of_range exception thrown by std::stoi(), so
    #       this checks that exceptions can be caught everywhere in libOpenCOR, including in our third-party libraries.

    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Model: the CellML file is invalid.",
        ],
        [
            loc.Issue.Type.Error,
            "Task | Model | CellML | Analyser: prefix '92233720368547758077876856757465433' of a unit referencing 'second' in units 'my_units' is out of the integer range.",
        ],
    ]

    file = loc.File(utils.resource_path("api/sed/units_prefix_out_of_range.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_overconstrained_cellml_file():
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Model: the CellML file is overconstrained.",
        ],
        [
            loc.Issue.Type.Error,
            "Task | Model | CellML | Analyser: variable 'x' in component 'my_component' is overconstrained.",
        ],
    ]

    file = loc.File(utils.resource_path("api/sed/overconstrained.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_underconstrained_cellml_file():
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Model: the CellML file is underconstrained.",
        ],
        [
            loc.Issue.Type.Error,
            "Task | Model | CellML | Analyser: the type of variable 'x' in component 'my_component' is unknown.",
        ],
    ]

    file = loc.File(utils.resource_path("api/sed/underconstrained.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_unsuitably_constrained_cellml_file():
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Model: the CellML file is unsuitably constrained.",
        ],
        [
            loc.Issue.Type.Error,
            "Task | Model | CellML | Analyser: variable 'y' in component 'my_component' is overconstrained.",
        ],
        [
            loc.Issue.Type.Error,
            "Task | Model | CellML | Analyser: the type of variable 'x' in component 'my_component' is unknown.",
        ],
    ]

    file = loc.File(utils.resource_path("api/sed/unsuitably_constrained.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_algebraic_model():
    file = loc.File(utils.resource_path("api/sed/algebraic.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    instance.run()

    assert not instance.has_issues


def test_asynchronous_run_without_active_run():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.wait_for_run() == 0.0


def test_asynchronous_run_lifecycle():
    WAIT_ITERATIONS = 60000

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert instance.start_run() is True

    for _ in range(WAIT_ITERATIONS):
        if instance.status == loc.SedInstance.Status.Idle:
            break

        time.sleep(0.001)

    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.wait_for_run() > 0.0
    assert not instance.has_issues


def test_asynchronous_run_can_be_restarted():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert instance.start_run() is True
    assert instance.wait_for_run() > 0.0
    assert not instance.has_issues

    assert instance.start_run() is True
    assert instance.wait_for_run() > 0.0
    assert not instance.has_issues


def test_many_asynchronous_runs():
    # Note: each asynchronous run is done in its own thread, the resources of which must be released once the run has
    #       been waited for. Otherwise, our WASM version would run out of memory after a few hundred runs.

    RUN_COUNT = 300
    SIMULATION_PROPERTY = 10

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = SIMULATION_PROPERTY
    simulation.output_end_time = float(SIMULATION_PROPERTY)

    instance = document.instantiate()

    for _ in range(RUN_COUNT):
        assert instance.start_run() is True
        assert instance.wait_for_run() > 0.0

    assert not instance.has_issues


def test_progress_before_any_run():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert instance.progress == 0.0
    assert instance.tasks[0].progress == 0.0


def test_progress_of_algebraic_model():
    file = loc.File(utils.resource_path("api/sed/algebraic.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert instance.progress == 0.0

    instance.run()

    assert instance.progress == 1.0
    assert instance.tasks[0].progress == 1.0
    assert not instance.has_issues


def test_progress_of_ode_model():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert instance.progress == 0.0

    instance.run()

    assert instance.progress == 1.0
    assert instance.tasks[0].progress == 1.0
    assert not instance.has_issues


def test_stop_run():
    SIMULATION_PROPERTY = 1000000
    WAIT_ITERATIONS = 60000

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = SIMULATION_PROPERTY
    simulation.output_end_time = float(SIMULATION_PROPERTY)

    instance = document.instantiate()

    assert instance.start_run() is True

    for _ in range(WAIT_ITERATIONS):
        if instance.progress > 0.0:
            break

        time.sleep(0.001)

    instance.stop_run()

    for _ in range(WAIT_ITERATIONS):
        if instance.status == loc.SedInstance.Status.Idle:
            break

        time.sleep(0.001)

    assert instance.progress < 1.0
    assert not instance.has_issues


def test_stop_run_results_have_nans():
    SIMULATION_PROPERTY = 1000000
    WAIT_ITERATIONS = 60000

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = SIMULATION_PROPERTY
    simulation.output_end_time = float(SIMULATION_PROPERTY)

    instance = document.instantiate()

    assert instance.start_run() is True

    for _ in range(WAIT_ITERATIONS):
        if instance.progress > 0.0:
            break

        time.sleep(0.001)

    instance.stop_run()

    for _ in range(WAIT_ITERATIONS):
        if instance.status == loc.SedInstance.Status.Idle:
            break

        time.sleep(0.001)

    assert instance.progress < 1.0
    assert not instance.has_issues

    instance_task = instance.tasks[0]
    voi = instance_task.voi
    state = instance_task.state(0)

    assert len(voi) == len(state)
    assert len(voi) == SIMULATION_PROPERTY + 1

    assert not math.isnan(voi[0])
    assert not math.isnan(state[0])

    nan_index = len(voi)

    for i in range(1, len(voi)):
        if math.isnan(state[i]):
            nan_index = i

            break

    assert nan_index < len(voi)
    assert math.isnan(voi[nan_index])
    assert nan_index < len(voi) - 1


def test_stop_run_when_not_running():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    # Calling stop_run() when idle is a no-op.

    instance.stop_run()

    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.progress == 0.0


def test_stop_run_when_not_running_does_not_affect_next_run():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    instance.stop_run()
    instance.run()

    assert instance.progress == 1.0
    assert not instance.has_issues

    instance.stop_run()

    assert instance.start_run() is True
    assert instance.wait_for_run() > 0.0
    assert instance.progress == 1.0
    assert not instance.has_issues


def test_stop_run_right_after_start_run():
    SIMULATION_PROPERTY = 1000000

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = SIMULATION_PROPERTY
    simulation.output_end_time = float(SIMULATION_PROPERTY)

    instance = document.instantiate()

    assert instance.start_run() is True

    instance.stop_run()
    instance.wait_for_run()

    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.progress < 1.0
    assert not instance.has_issues


def test_pause_run_right_after_start_run():
    SIMULATION_PROPERTY = 1000000
    PAUSE_SLEEP = 0.05

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = SIMULATION_PROPERTY
    simulation.output_end_time = float(SIMULATION_PROPERTY)

    instance = document.instantiate()

    assert instance.start_run() is True

    instance.pause_run()

    time.sleep(PAUSE_SLEEP)

    assert instance.status == loc.SedInstance.Status.Paused

    instance.stop_run()
    instance.wait_for_run()

    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.progress < 1.0
    assert not instance.has_issues


def test_stop_run_before_output_start_time():
    # Note: our output start time is such that it would take our simulation a very long time to reach it, so we are
    #       guaranteed to stop our run before it gets reached.

    OUTPUT_START_TIME = 1.0e9

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    instance = document.instantiate()

    # Run our instance so that we have some results.

    assert instance.run() > 0.0
    assert not instance.has_issues

    instance_task = instance.tasks[0]
    voi = instance_task.voi

    assert not math.isnan(voi[0])

    # Start our run and stop it before it reaches the output start time, which means that we have no results to report.
    # Our results should therefore not have been reallocated (since their size has not changed), but they should all be
    # NaN values.

    simulation.output_start_time = OUTPUT_START_TIME
    simulation.output_end_time = OUTPUT_START_TIME + float(simulation.number_of_steps)

    assert instance.start_run() is True

    instance.stop_run()
    instance.wait_for_run()

    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.progress == 0.0
    assert not instance.has_issues
    assert (
        instance_task.voi.__array_interface__["data"][0]
        == voi.__array_interface__["data"][0]
    )

    def all_nan(values):
        return len(values) > 0 and all(math.isnan(value) for value in values)

    assert all_nan(instance_task.voi)

    for i in range(instance_task.state_count):
        assert all_nan(instance_task.state(i))
        assert all_nan(instance_task.rate(i))

    for i in range(instance_task.constant_count):
        assert all_nan(instance_task.constant(i))

    for i in range(instance_task.computed_constant_count):
        assert all_nan(instance_task.computed_constant(i))

    for i in range(instance_task.algebraic_variable_count):
        assert all_nan(instance_task.algebraic_variable(i))


def test_pause_run_and_resume_run():
    SIMULATION_PROPERTY = 1000000
    WAIT_ITERATIONS = 60000
    PAUSE_SLEEP = 0.05

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = SIMULATION_PROPERTY
    simulation.output_end_time = float(SIMULATION_PROPERTY)

    instance = document.instantiate()

    assert instance.start_run() is True

    for _ in range(WAIT_ITERATIONS):
        if instance.progress > 0.0:
            break

        time.sleep(0.001)

    instance.pause_run()

    time.sleep(PAUSE_SLEEP)

    instance.resume_run()
    instance.stop_run()

    for _ in range(WAIT_ITERATIONS):
        if instance.status == loc.SedInstance.Status.Idle:
            break

        time.sleep(0.001)

    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.progress < 1.0
    assert not instance.has_issues


def test_pause_run_and_resume_run_when_not_running():
    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    instance.pause_run()
    instance.resume_run()

    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.progress == 0.0


def test_pause_run_then_stop_run():
    SIMULATION_PROPERTY = 1000000
    WAIT_ITERATIONS = 60000
    PAUSE_SLEEP = 0.05

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = SIMULATION_PROPERTY
    simulation.output_end_time = float(SIMULATION_PROPERTY)

    instance = document.instantiate()

    assert instance.start_run() is True

    for _ in range(WAIT_ITERATIONS):
        if instance.progress > 0.0:
            break

        time.sleep(0.001)

    instance.pause_run()

    time.sleep(PAUSE_SLEEP)

    instance.stop_run()

    for _ in range(WAIT_ITERATIONS):
        if instance.status == loc.SedInstance.Status.Idle:
            break

        time.sleep(0.001)

    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.progress < 1.0
    assert not instance.has_issues


def test_delete_paused_instance():
    SIMULATION_PROPERTY = 1000000
    WAIT_ITERATIONS = 60000

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = SIMULATION_PROPERTY
    simulation.output_end_time = float(SIMULATION_PROPERTY)

    instance = document.instantiate()
    instance_task = instance.tasks[0]

    assert instance.start_run() is True

    for _ in range(WAIT_ITERATIONS):
        if instance.progress > 0.0:
            break

        time.sleep(0.001)

    instance.pause_run()

    assert instance.status == loc.SedInstance.Status.Paused

    # Delete our paused instance, something that would hang if our run was not stopped first.

    del instance

    assert instance_task.progress < 1.0


def test_pause_run_and_resume_run_with_natural_completion():
    MODERATE_STEP_COUNT = 50000
    WAIT_ITERATIONS = 60000
    PAUSE_SLEEP = 0.05

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = MODERATE_STEP_COUNT
    simulation.output_end_time = float(MODERATE_STEP_COUNT)

    instance = document.instantiate()

    assert instance.start_run() is True

    for _ in range(WAIT_ITERATIONS):
        if instance.progress > 0.0:
            break

        time.sleep(0.001)

    instance.pause_run()

    time.sleep(PAUSE_SLEEP)

    instance.resume_run()

    for _ in range(WAIT_ITERATIONS):
        if instance.status == loc.SedInstance.Status.Idle:
            break

        time.sleep(0.001)

    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.wait_for_run() > 0.0
    assert not instance.has_issues


def test_delay():
    DELAY = 5.0
    FRACTIONAL_DELAY = 0.0125

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert instance.delay == 0.0

    instance.delay = DELAY

    assert instance.delay == DELAY

    instance.delay = FRACTIONAL_DELAY

    assert instance.delay == FRACTIONAL_DELAY

    instance.delay = 0.0

    assert instance.delay == 0.0

    # A negative or NaN delay is treated as no delay while a huge delay is capped.

    instance.delay = -DELAY

    assert instance.delay == 0.0

    instance.delay = math.nan

    assert instance.delay == 0.0

    instance.delay = math.inf

    assert instance.delay > 0.0
    assert instance.delay < math.inf


def test_fractional_delay_slows_down_run():
    STEP_COUNT = 1000
    DELAY = 0.1

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = STEP_COUNT
    simulation.output_end_time = float(STEP_COUNT)

    instance = document.instantiate()

    instance.delay = DELAY

    # Each output point, but our initial one, is made available at least DELAY milliseconds after the previous one (on
    # average, see SedInstance::setDelay()), so our run must take at least STEP_COUNT * DELAY milliseconds.

    run_start = time.perf_counter()

    instance.run()

    run_time = 1000.0 * (time.perf_counter() - run_start)

    assert run_time >= STEP_COUNT * DELAY
    assert instance.progress == 1.0
    assert not instance.has_issues


def test_delay_slows_down_run():
    STEP_COUNT = 10
    DELAY = 50

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = STEP_COUNT
    simulation.output_end_time = float(STEP_COUNT)

    instance = document.instantiate()

    instance.delay = DELAY

    # Note #1: each output point, but our initial one, is made available at least DELAY milliseconds after the previous
    #          one, so our run must take at least STEP_COUNT * DELAY milliseconds.
    # Note #2: the time spent waiting for our delay is not included in the elapsed time of our run. We wait for DELAY
    #          milliseconds minus the time it takes to compute an output point, so as long as computing an output point
    #          takes less than DELAY / 2 milliseconds, we wait for at least STEP_COUNT * DELAY / 2 milliseconds, which
    #          must therefore be missing from our elapsed time.

    run_start = time.perf_counter()
    elapsed_time = instance.run()
    run_time = 1000.0 * (time.perf_counter() - run_start)

    assert run_time >= STEP_COUNT * DELAY
    assert elapsed_time <= run_time - 0.5 * STEP_COUNT * DELAY
    assert instance.progress == 1.0
    assert not instance.has_issues


def test_delay_interrupted_by_stop_run():
    LONG_DELAY = 3600000
    WAIT_ITERATIONS = 60000
    SLEEP = 0.05

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    instance.delay = LONG_DELAY

    assert instance.start_run() is True

    # Give our run time to compute its first output point and start waiting for our delay before stopping it.

    time.sleep(SLEEP)

    instance.stop_run()

    for _ in range(WAIT_ITERATIONS):
        if instance.status == loc.SedInstance.Status.Idle:
            break

        time.sleep(0.001)

    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.progress == 0.0
    assert not instance.has_issues


def test_delay_removed_while_running():
    LONG_DELAY = 3600000
    WAIT_ITERATIONS = 60000
    SLEEP = 0.05

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    instance.delay = LONG_DELAY

    assert instance.start_run() is True

    # Give our run time to compute its first output point and start waiting for our delay before removing it.

    time.sleep(SLEEP)

    assert instance.progress == 0.0

    instance.delay = 0

    for _ in range(WAIT_ITERATIONS):
        if instance.status == loc.SedInstance.Status.Idle:
            break

        time.sleep(0.001)

    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.progress == 1.0
    assert not instance.has_issues


def test_delay_set_while_running():
    SIMULATION_PROPERTY = 1000000
    LONG_DELAY = 3600000
    WAIT_ITERATIONS = 60000
    SLEEP = 0.05

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = SIMULATION_PROPERTY
    simulation.output_end_time = float(SIMULATION_PROPERTY)

    instance = document.instantiate()

    assert instance.start_run() is True

    for _ in range(WAIT_ITERATIONS):
        if instance.progress > 0.0:
            break

        time.sleep(0.001)

    # Pause our run (so that its progress doesn't change while we set our delay), set a long delay, and resume our run.
    # The next output point must be made available straight away, after which our delay must apply.

    instance.pause_run()

    time.sleep(SLEEP)

    paused_progress = instance.progress

    instance.delay = LONG_DELAY
    instance.resume_run()

    for _ in range(WAIT_ITERATIONS):
        if instance.progress > paused_progress:
            break

        time.sleep(0.001)

    delayed_progress = instance.progress

    assert delayed_progress > paused_progress

    time.sleep(SLEEP)

    assert instance.status == loc.SedInstance.Status.Running
    assert instance.progress == delayed_progress

    instance.stop_run()

    for _ in range(WAIT_ITERATIONS):
        if instance.status == loc.SedInstance.Status.Idle:
            break

        time.sleep(0.001)

    assert instance.status == loc.SedInstance.Status.Idle
    assert not instance.has_issues


def test_delay_suspended_by_pause_run():
    DELAY = 600
    WAIT_ITERATIONS = 60000
    SLEEP = 0.05

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    instance.delay = DELAY

    run_start = time.perf_counter()

    assert instance.start_run() is True

    # Pause our run while it waits for our delay and remain paused for longer than our delay, and check that our first
    # output point is not made available while we are paused.

    time.sleep(SLEEP)

    pause_start = time.perf_counter()

    instance.pause_run()

    time.sleep(0.002 * DELAY)

    assert instance.status == loc.SedInstance.Status.Paused
    assert instance.progress == 0.0

    # Resume our run and check that our first output point is only made available once whatever was left of our delay,
    # when we paused our run, has elapsed. That is at least DELAY - (pause_start - run_start) milliseconds after
    # resuming our run, but we only check for half of it to allow for some timing noise.

    resume_start = time.perf_counter()

    instance.resume_run()

    for _ in range(WAIT_ITERATIONS):
        if instance.progress > 0.0:
            break

        time.sleep(0.001)

    first_point_time = 1000.0 * (time.perf_counter() - resume_start)
    pause_time = 1000.0 * (pause_start - run_start)

    assert instance.progress > 0.0
    assert first_point_time >= 0.5 * (DELAY - pause_time)

    # Remove our delay so that our run can complete quickly.

    instance.delay = 0

    for _ in range(WAIT_ITERATIONS):
        if instance.status == loc.SedInstance.Status.Idle:
            break

        time.sleep(0.001)

    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.progress == 1.0
    assert not instance.has_issues


def test_delay_paused_then_stopped():
    LONG_DELAY = 3600000
    WAIT_ITERATIONS = 60000
    SLEEP = 0.05

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    instance.delay = LONG_DELAY

    assert instance.start_run() is True

    # Pause our run while it waits for our delay, remove our delay (which must not resume our run), and then stop it.

    time.sleep(SLEEP)

    instance.pause_run()
    instance.delay = 0

    time.sleep(SLEEP)

    assert instance.status == loc.SedInstance.Status.Paused
    assert instance.progress == 0.0

    instance.stop_run()

    for _ in range(WAIT_ITERATIONS):
        if instance.status == loc.SedInstance.Status.Idle:
            break

        time.sleep(0.001)

    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.progress == 0.0
    assert not instance.has_issues


def test_start_run_while_already_running():
    SIMULATION_PROPERTY = 1000000
    WAIT_ITERATIONS = 60000

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = SIMULATION_PROPERTY
    simulation.output_end_time = float(SIMULATION_PROPERTY)

    instance = document.instantiate()

    assert instance.start_run() is True

    for _ in range(WAIT_ITERATIONS):
        if instance.progress > 0.0:
            break

        time.sleep(0.001)

    assert instance.start_run() is False

    instance.stop_run()

    for _ in range(WAIT_ITERATIONS):
        if instance.status == loc.SedInstance.Status.Idle:
            break

        time.sleep(0.001)

    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.progress < 1.0
    assert not instance.has_issues


def test_start_run_right_after_status_is_idle():
    # Note: a run is flagged as not running anymore just before it completes, so make sure that a new run can be started
    #       as soon as our instance is reported as idle.

    NUMBER_OF_STEPS = 10
    NUMBER_OF_RUNS = 1000

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = NUMBER_OF_STEPS
    simulation.output_end_time = float(NUMBER_OF_STEPS)

    instance = document.instantiate()

    for _ in range(NUMBER_OF_RUNS):
        assert instance.start_run() is True

        while instance.status != loc.SedInstance.Status.Idle:
            pass

    assert instance.wait_for_run() > 0.0
    assert not instance.has_issues


def test_start_run_after_previous_run_completed():
    WAIT_ITERATIONS = 60000

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert instance.start_run() is True

    for _ in range(WAIT_ITERATIONS):
        if instance.status == loc.SedInstance.Status.Idle:
            break

        time.sleep(0.001)

    assert instance.status == loc.SedInstance.Status.Idle

    assert instance.start_run() is True

    for _ in range(WAIT_ITERATIONS):
        if instance.status == loc.SedInstance.Status.Idle:
            break

        time.sleep(0.001)

    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.wait_for_run() > 0.0
    assert not instance.has_issues


def test_results_allocated_when_starting_run():
    # Note: the results of a task must be (re)allocated before start_run() returns, so that they can be safely retrieved
    #       while the task is being run (e.g., to plot them progressively).

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    instance = document.instantiate()

    # Run our instance so that our results get allocated.

    assert instance.run() > 0.0
    assert not instance.has_issues

    instance_task = instance.tasks[0]
    number_of_steps = simulation.number_of_steps

    assert len(instance_task.voi) == number_of_steps + 1

    # Change the size of our results and start running our instance, which means that our results must have been
    # reallocated by the time start_run() returns and that they must remain valid for the whole run.

    simulation.number_of_steps = 2 * number_of_steps

    assert instance.start_run() is True

    voi = instance_task.voi
    state = instance_task.state(0)

    assert len(voi) == 2 * number_of_steps + 1
    assert len(state) == 2 * number_of_steps + 1

    # Retrieve our results while our instance is running. They should always be the same arrays and they should never
    # contain any NaN values (our results are either not yet computed, i.e. zeros, or computed).

    while instance.status != loc.SedInstance.Status.Idle:
        assert (
            instance_task.voi.__array_interface__["data"][0]
            == voi.__array_interface__["data"][0]
        )
        assert (
            instance_task.state(0).__array_interface__["data"][0]
            == state.__array_interface__["data"][0]
        )
        assert not any(math.isnan(value) for value in voi)
        assert not any(math.isnan(value) for value in state)

    assert instance.wait_for_run() > 0.0
    assert not instance.has_issues
    assert instance.progress == 1.0
    assert (
        instance_task.voi.__array_interface__["data"][0]
        == voi.__array_interface__["data"][0]
    )
    assert (
        instance_task.state(0).__array_interface__["data"][0]
        == state.__array_interface__["data"][0]
    )
    assert voi[-1] == simulation.output_end_time
    assert not math.isnan(state[-1])


def test_simulation_settings_used_when_starting_run():
    # Note: the simulation settings used by a run are those in effect when the run is started, even if they get changed
    #       while the run is in progress.

    FACTOR = 2

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    instance = document.instantiate()
    output_end_time = simulation.output_end_time
    number_of_steps = simulation.number_of_steps

    assert instance.start_run() is True

    simulation.output_end_time = FACTOR * output_end_time
    simulation.number_of_steps = FACTOR * number_of_steps

    assert instance.wait_for_run() > 0.0
    assert not instance.has_issues

    instance_task = instance.tasks[0]
    voi = instance_task.voi

    assert len(voi) == number_of_steps + 1
    assert voi[-1] == output_end_time

    # Running our instance again should use our new simulation settings.

    assert instance.run() > 0.0
    assert not instance.has_issues

    assert len(instance_task.voi) == FACTOR * number_of_steps + 1
    assert instance_task.voi[-1] == FACTOR * output_end_time


def test_model_changes_used_when_starting_run():
    # Note: the model changes used by a run are those in effect when the run is started, even if they get changed while
    #       the run is in progress.

    file = loc.File(
        utils.resource_path("api/sed/variables_initialised_using_variables.cellml")
    )
    document = loc.SedDocument(file)
    model = document.model(0)
    change = loc.SedChangeAttribute("main", "k", "5.0")

    model.add_change(change)

    instance = document.instantiate()

    assert instance.start_run() is True

    change.new_value = "7.0"
    model.add_change(loc.SedChangeAttribute("main", "x", "9.0"))

    assert instance.wait_for_run() > 0.0
    assert not instance.has_issues

    instance_task = instance.tasks[0]

    assert instance_task.state_name(0) == "main/x"
    assert instance_task.state(0)[0] == 5.0

    # Running our instance again should use our new model changes.

    assert instance.run() > 0.0
    assert not instance.has_issues

    assert instance_task.state(0)[0] == 9.0

    model.remove_change(model.changes[1])

    assert instance.run() > 0.0
    assert not instance.has_issues

    assert instance_task.state(0)[0] == 7.0


def test_change_model_after_stop_run():
    # Note: stopping a run doesn't wait for it to be done, so our model may get changed while the stopped run is still
    #       in progress, which must not affect it.

    NUMBER_OF_RUNS = 1000

    file = loc.File(
        utils.resource_path("api/sed/variables_initialised_using_variables.cellml")
    )
    document = loc.SedDocument(file)
    model = document.model(0)
    instance = document.instantiate()

    for i in range(NUMBER_OF_RUNS):
        assert instance.start_run() is True

        instance.stop_run()

        model.remove_all_changes()
        model.add_change(loc.SedChangeAttribute("main", "k", str(i)))

        instance.wait_for_run()

        assert not instance.has_issues

    # Running our instance again should use our last model change.

    assert instance.run() > 0.0
    assert not instance.has_issues

    instance_task = instance.tasks[0]

    assert instance_task.state_name(0) == "main/x"
    assert instance_task.state(0)[0] == NUMBER_OF_RUNS - 1


def test_model_changes_that_cannot_be_applied():
    # Note: model changes that cannot be applied are reported and ignored, but they don't prevent an instance from being
    #       run, whether they are present when the instance is created or added afterwards.

    EXPECTED_INSTANTIATION_ISSUES = [
        [
            loc.Issue.Type.Warning,
            "Task instance | Change attribute: the variable 'unknown' in component 'main' could not be found and therefore could not be changed.",
        ],
    ]
    EXPECTED_RUN_ISSUES = [
        [
            loc.Issue.Type.Warning,
            "Task | Change attribute: the variable 'unknown' in component 'main' could not be found and therefore could not be changed.",
        ],
    ]
    EXPECTED_OTHER_RUN_ISSUES = [
        [
            loc.Issue.Type.Warning,
            "Task | Change attribute: the computed constant 'cc' in component 'main' cannot be changed. Only state variables and constants can be changed.",
        ],
    ]

    file = loc.File(
        utils.resource_path("api/sed/variables_initialised_using_variables.cellml")
    )
    document = loc.SedDocument(file)
    model = document.model(0)

    model.add_change(loc.SedChangeAttribute("main", "k", "5.0"))
    model.add_change(loc.SedChangeAttribute("main", "unknown", "7.0"))

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_INSTANTIATION_ISSUES)

    assert instance.run() > 0.0
    assert_issues(instance, EXPECTED_RUN_ISSUES)

    instance_task = instance.tasks[0]

    assert instance_task.state_name(0) == "main/x"
    assert instance_task.state(0)[0] == 5.0

    # Removing our model change that cannot be applied and running our instance again should not report any issues.

    model.remove_change(model.changes[1])

    assert instance.run() > 0.0
    assert not instance.has_issues

    assert instance_task.state(0)[0] == 5.0

    # Adding another model change that cannot be applied and running our instance again should report it.

    model.add_change(loc.SedChangeAttribute("main", "cc", "9.0"))

    assert instance.run() > 0.0
    assert_issues(instance, EXPECTED_OTHER_RUN_ISSUES)

    assert instance_task.state(0)[0] == 5.0

    # Removing that model change and running our instance again should not report any issues.

    model.remove_change(model.changes[1])

    assert instance.run() > 0.0
    assert not instance.has_issues

    assert instance_task.state(0)[0] == 5.0


def test_initialisation_fixed_by_model_changes():
    # Note: an initialisation issue (e.g., an NLA system that cannot be solved) doesn't prevent an instance from being
    #       run once it has been fixed (e.g., using some model changes), even if it was present when the instance was
    #       created.

    EXPECTED_INSTANTIATION_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task instance | KINSOL: the NLA system could not be solved (it contains some Inf and/or NaN values).",
        ],
    ]
    EXPECTED_RUN_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | KINSOL: the NLA system could not be solved (it contains some Inf and/or NaN values).",
        ],
    ]

    file = loc.File(
        utils.resource_path("api/sed/kinsol_with_inf_and_or_nan_values.cellml")
    )
    document = loc.SedDocument(file)
    model = document.model(0)
    instance = document.instantiate()

    assert_issues(instance, EXPECTED_INSTANTIATION_ISSUES)

    assert instance.run() == 0.0
    assert_issues(instance, EXPECTED_RUN_ISSUES)

    # Adding some model changes that fix our NLA system and running our instance again should not report any issues.

    model.add_change(loc.SedChangeAttribute("main", "q_3", "1.0"))
    model.add_change(loc.SedChangeAttribute("main", "q_4", "1.0"))

    assert instance.run() > 0.0
    assert not instance.has_issues

    instance_task = instance.tasks[0]

    assert instance_task.state_name(2) == "main/q_3"
    assert instance_task.state(2)[0] == 1.0

    # Removing those model changes and running our instance again should report our initialisation issue again.

    model.remove_all_changes()

    assert instance.run() == 0.0
    assert_issues(instance, EXPECTED_RUN_ISSUES)


def test_run_while_asynchronous_run_in_progress():
    # Note: running an instance while it is already being run asynchronously should wait for the asynchronous run to
    #       complete before running the instance again.

    MODERATE_STEP_COUNT = 10000

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = MODERATE_STEP_COUNT
    simulation.output_end_time = float(MODERATE_STEP_COUNT)

    instance = document.instantiate()

    assert instance.start_run() is True
    assert instance.run() > 0.0
    assert instance.status == loc.SedInstance.Status.Idle
    assert instance.progress == 1.0
    assert not instance.has_issues

    instance_task = instance.tasks[0]
    voi = instance_task.voi

    assert len(voi) == MODERATE_STEP_COUNT + 1
    assert voi[-1] == float(MODERATE_STEP_COUNT)
    assert not math.isnan(instance_task.state(0)[-1])


def test_ode_model():
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | CVODE: at t = 0.00140013827899996, mxstep steps taken before reaching tout.",
        ],
    ]

    NOK_MAXIMUM_NUMBER_OF_STEPS = 10

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    cvode = simulation.ode_solver

    cvode.maximum_number_of_steps = NOK_MAXIMUM_NUMBER_OF_STEPS

    instance = document.instantiate()

    assert not instance.has_issues

    instance.run()

    assert_issues(instance, EXPECTED_ISSUES)

    OK_MAXIMUM_NUMBER_OF_STEPS = 500

    cvode.maximum_number_of_steps = OK_MAXIMUM_NUMBER_OF_STEPS

    instance = document.instantiate()

    instance.run()

    assert not instance.has_issues


def test_ode_model_with_no_ode_solver():
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires an ODE solver but none is provided.",
        ],
    ]

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)

    document.simulations[0].ode_solver = None

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_ode_model_with_non_uniform_time_course_simulation():
    ONE_STEP_EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which (currently) requires a uniform time course simulation.",
        ],
    ]
    STEADY_STATE_EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Simulation: simulation 'simulation2' is to be used with model 'model1' which (currently) requires a uniform time course simulation.",
        ],
    ]

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument()
    model = loc.SedModel(document, file)
    one_step = loc.SedOneStep(document)
    steady_state = loc.SedSteadyState(document)
    task = loc.SedTask(document, model, one_step)

    one_step.ode_solver = loc.SolverCvode()
    steady_state.ode_solver = loc.SolverCvode()

    document.add_model(model)
    document.add_simulation(one_step)
    document.add_simulation(steady_state)
    document.add_task(task)

    instance = document.instantiate()

    assert_issues(instance, ONE_STEP_EXPECTED_ISSUES)

    task.simulation = steady_state

    instance = document.instantiate()

    assert_issues(instance, STEADY_STATE_EXPECTED_ISSUES)


def test_ode_model_with_invalid_number_of_steps():
    ZERO_STEPS_EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires a strictly positive number of steps but 0 is provided.",
        ],
    ]
    NEGATIVE_STEPS_EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires a strictly positive number of steps but -100 is provided.",
        ],
    ]

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = 0

    instance = document.instantiate()

    assert_issues(instance, ZERO_STEPS_EXPECTED_ISSUES)

    simulation.number_of_steps = -100

    instance = document.instantiate()

    assert_issues(instance, NEGATIVE_STEPS_EXPECTED_ISSUES)

    # Running the instance should not do anything, but it should still leave it idle.

    assert instance.start_run() is True
    assert instance.wait_for_run() == 0.0
    assert instance.status == loc.SedInstance.Status.Idle
    assert_issues(instance, NEGATIVE_STEPS_EXPECTED_ISSUES)

    # Make sure that the number of steps is not reported as invalid anymore once it has been fixed.

    simulation.number_of_steps = 1000

    instance = document.instantiate()

    assert not instance.has_issues
    assert instance.run() > 0.0
    assert not instance.has_issues

    # Make sure that an invalid number of steps is reported when running an instance even if it was valid when the
    # instance was created.

    instance_task = instance.tasks[0]

    simulation.number_of_steps = 0

    assert instance.run() == 0.0
    assert_issues(instance, ZERO_STEPS_EXPECTED_ISSUES)
    assert len(instance_task.voi) == 1001

    simulation.number_of_steps = -100

    assert instance.start_run() is True
    assert instance.wait_for_run() == 0.0
    assert instance.status == loc.SedInstance.Status.Idle
    assert_issues(instance, NEGATIVE_STEPS_EXPECTED_ISSUES)
    assert len(instance_task.voi) == 1001

    # Make sure that the instance can be run again once the number of steps has been fixed.

    simulation.number_of_steps = 500

    assert instance.run() > 0.0
    assert not instance.has_issues
    assert len(instance_task.voi) == 501


def test_ode_model_with_invalid_times():
    INITIAL_TIME_EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires finite times such that initialTime <= outputStartTime < outputEndTime but 5, 0, and 50 are provided.",
        ],
    ]
    OUTPUT_END_TIME_EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires finite times such that initialTime <= outputStartTime < outputEndTime but 0, 5, and 5 are provided.",
        ],
    ]
    TIMES_AND_STEPS_EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires finite times such that initialTime <= outputStartTime < outputEndTime but 0, 5, and 5 are provided.",
        ],
        [
            loc.Issue.Type.Error,
            "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires a strictly positive number of steps but 0 is provided.",
        ],
    ]

    FIVE = 5.0
    FIFTY = 50.0

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    # Initial time after the output start time.

    simulation.initial_time = FIVE
    simulation.output_start_time = 0.0
    simulation.output_end_time = FIFTY

    instance = document.instantiate()

    assert_issues(instance, INITIAL_TIME_EXPECTED_ISSUES)

    # Output start time equal to the output end time.

    simulation.initial_time = 0.0
    simulation.output_start_time = FIVE
    simulation.output_end_time = FIVE

    instance = document.instantiate()

    assert_issues(instance, OUTPUT_END_TIME_EXPECTED_ISSUES)

    # Both invalid times and an invalid number of steps.

    simulation.number_of_steps = 0

    instance = document.instantiate()

    assert_issues(instance, TIMES_AND_STEPS_EXPECTED_ISSUES)

    # Non-finite times.

    simulation.output_end_time = math.nan
    simulation.number_of_steps = 10

    instance = document.instantiate()

    assert instance.error_count == 1

    simulation.output_end_time = math.inf

    instance = document.instantiate()

    assert instance.error_count == 1

    simulation.initial_time = -math.inf
    simulation.output_start_time = 0.0
    simulation.output_end_time = FIFTY

    instance = document.instantiate()

    assert instance.error_count == 1

    simulation.initial_time = 0.0
    simulation.output_start_time = math.nan

    instance = document.instantiate()

    assert instance.error_count == 1

    # Valid times, but then made invalid after instantiation.

    simulation.output_start_time = 0.0
    simulation.output_end_time = FIFTY
    simulation.number_of_steps = int(FIFTY)

    instance = document.instantiate()

    assert not instance.has_issues
    assert instance.run() > 0.0
    assert not instance.has_issues
    assert instance.progress == 1.0

    simulation.output_start_time = FIVE
    simulation.output_end_time = FIVE

    assert instance.run() == 0.0
    assert_issues(instance, OUTPUT_END_TIME_EXPECTED_ISSUES)
    assert instance.progress == 0.0

    # Valid times again.

    simulation.output_start_time = 0.0
    simulation.output_end_time = FIFTY

    assert instance.run() > 0.0
    assert not instance.has_issues
    assert instance.progress == 1.0


def test_ode_model_results_reused_when_run_again():
    # Note: our results are returned as zero-copy NumPy arrays, so make sure that they remain valid when running an
    #       instance again with the same number of steps.

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    instance.run()

    assert not instance.has_issues

    instance_task = instance.tasks[0]
    voi = instance_task.voi
    state = instance_task.state(0)

    instance.run()

    assert not instance.has_issues
    assert (
        instance_task.voi.__array_interface__["data"][0]
        == voi.__array_interface__["data"][0]
    )
    assert (
        instance_task.state(0).__array_interface__["data"][0]
        == state.__array_interface__["data"][0]
    )
    assert voi[-1] == instance_task.voi[-1]
    assert state[-1] == instance_task.state(0)[-1]


def test_ode_model_with_rounding_error_on_output_end_time():
    # Note: with an output start time of -1, an output end time of 0, and 49 steps, the time of the last step is
    #       computed as -1 + 49 * (1 / 49), which is not exactly 0 due to rounding errors. This used to result in an
    #       extra step being taken and its results being written past the end of our results arrays.

    INITIAL_TIME = -1.0
    OUTPUT_END_TIME = 0.0
    NUMBER_OF_STEPS = 49

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.initial_time = INITIAL_TIME
    simulation.output_start_time = INITIAL_TIME
    simulation.output_end_time = OUTPUT_END_TIME
    simulation.number_of_steps = NUMBER_OF_STEPS

    instance = document.instantiate()

    assert not instance.has_issues

    instance.run()

    assert not instance.has_issues
    assert instance.progress == 1.0

    voi = instance.tasks[0].voi

    assert len(voi) == NUMBER_OF_STEPS + 1
    assert voi[0] == INITIAL_TIME
    assert voi[-1] == OUTPUT_END_TIME


def test_nla_model():
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task instance | KINSOL: the upper half-bandwidth cannot be equal to -1. It must be between 0 and 0.",
        ],
    ]

    file = loc.File(utils.resource_path("api/sed/nla.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    kinsol = simulation.nla_solver

    kinsol.linear_solver = loc.SolverKinsol.LinearSolver.Banded
    kinsol.upper_half_bandwidth = -1

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)

    kinsol.linear_solver = loc.SolverKinsol.LinearSolver.Dense

    instance = document.instantiate()

    assert not instance.has_issues


def test_nla_model_with_no_nla_solver():
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires an NLA solver but none is provided.",
        ],
    ]

    file = loc.File(utils.resource_path("api/sed/nla.cellml"))
    document = loc.SedDocument(file)

    document.simulations[0].nla_solver = None

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_dae_model():
    EXPECTED_INSTANTIATION_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task instance | KINSOL: the upper half-bandwidth cannot be equal to -1. It must be between 0 and 0.",
        ],
    ]
    EXPECTED_RUN_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | KINSOL: the upper half-bandwidth cannot be equal to -1. It must be between 0 and 0.",
        ],
    ]

    file = loc.File(utils.resource_path("api/sed/dae.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    kinsol = simulation.nla_solver

    kinsol.linear_solver = loc.SolverKinsol.LinearSolver.Banded
    kinsol.upper_half_bandwidth = -1

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_INSTANTIATION_ISSUES)

    instance.run()

    assert_issues(instance, EXPECTED_RUN_ISSUES)

    kinsol.linear_solver = loc.SolverKinsol.LinearSolver.Dense

    instance = document.instantiate()

    instance.run()

    assert not instance.has_issues


def test_dae_model_with_no_ode_or_nla_solver():
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires an ODE solver but none is provided.",
        ],
        [
            loc.Issue.Type.Error,
            "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires an NLA solver but none is provided.",
        ],
    ]

    file = loc.File(utils.resource_path("api/sed/dae.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.ode_solver = None
    simulation.nla_solver = None

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_dae_model_with_non_uniform_time_course_simulation():
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which (currently) requires a uniform time course simulation.",
        ],
        [
            loc.Issue.Type.Error,
            "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires an ODE solver but none is provided.",
        ],
        [
            loc.Issue.Type.Error,
            "Task | Simulation: simulation 'simulation1' is to be used with model 'model1' which requires an NLA solver but none is provided.",
        ],
    ]

    file = loc.File(utils.resource_path("api/sed/dae.cellml"))
    document = loc.SedDocument()
    model = loc.SedModel(document, file)
    one_step = loc.SedOneStep(document)
    task = loc.SedTask(document, model, one_step)

    document.add_model(model)
    document.add_simulation(one_step)
    document.add_task(task)

    instance = document.instantiate()

    assert_issues(instance, EXPECTED_ISSUES)


def test_dae_model_with_failing_ode_solver():
    EXPECTED_ISSUES = [
        [
            loc.Issue.Type.Error,
            "Task | CVODE: at t = 1.08537561647883e-09, mxstep steps taken before reaching tout.",
        ],
    ]

    NOK_MAXIMUM_NUMBER_OF_STEPS = 1

    file = loc.File(utils.resource_path("api/sed/dae.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]
    cvode = simulation.ode_solver

    cvode.maximum_number_of_steps = NOK_MAXIMUM_NUMBER_OF_STEPS

    instance = document.instantiate()

    assert not instance.has_issues

    instance.run()

    assert_issues(instance, EXPECTED_ISSUES)


def test_omex_file():
    file = loc.File(utils.resource_path("cellml_2.omex"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    instance.run()

    assert not instance.has_issues


def test_omex_file_with_cellml_file_as_master_file():
    file = loc.File(utils.resource_path("api/sed/cellml_file_as_master_file.omex"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert not instance.has_issues


def test_dae_model_from_cellml_file():
    file = loc.File(utils.resource_path("api/sed/dae/model.cellml"))
    document = loc.SedDocument(file)

    assert not document.has_issues

    instance = document.instantiate()

    assert not instance.has_issues

    instance.run()

    assert not instance.has_issues


def test_dae_model_from_sedml_file():
    cellml_file = loc.File(utils.resource_path("api/sed/dae/model.cellml"))
    sedml_file = loc.File(utils.resource_path("api/sed/dae/model.sedml"))
    document = loc.SedDocument(sedml_file)

    assert not document.has_issues

    nla_solver = document.simulations[0].nla_solver

    assert nla_solver.linear_solver == loc.SolverKinsol.LinearSolver.Gmres
    assert nla_solver.maximum_number_of_iterations == 123
    assert nla_solver.upper_half_bandwidth == 1
    assert nla_solver.lower_half_bandwidth == 1

    instance = document.instantiate()

    assert not instance.has_issues

    instance.run()

    assert not instance.has_issues


def test_dae_model_from_omex_file():
    file = loc.File(utils.resource_path("api/sed/dae/model.omex"))
    document = loc.SedDocument(file)

    assert not document.has_issues

    nla_solver = document.simulations[0].nla_solver

    assert nla_solver.linear_solver == loc.SolverKinsol.LinearSolver.Gmres
    assert nla_solver.maximum_number_of_iterations == 123
    assert nla_solver.upper_half_bandwidth == 1
    assert nla_solver.lower_half_bandwidth == 1

    instance = document.instantiate()

    assert not instance.has_issues

    instance.run()

    assert not instance.has_issues


def test_dae_model_from_legacy_sedml_file():
    cellml_file = loc.File(utils.resource_path("api/sed/dae/model.cellml"))
    sedml_file = loc.File(utils.resource_path("api/sed/dae/model_legacy.sedml"))
    document = loc.SedDocument(sedml_file)

    assert not document.has_issues

    nla_solver = document.simulations[0].nla_solver

    assert nla_solver.linear_solver == loc.SolverKinsol.LinearSolver.Gmres
    assert nla_solver.maximum_number_of_iterations == 123
    assert nla_solver.upper_half_bandwidth == 1
    assert nla_solver.lower_half_bandwidth == 1

    instance = document.instantiate()

    assert not instance.has_issues

    instance.run()

    assert not instance.has_issues


def test_dae_model_from_legacy_omex_file():
    file = loc.File(utils.resource_path("api/sed/dae/model_legacy.omex"))
    document = loc.SedDocument(file)

    assert not document.has_issues

    nla_solver = document.simulations[0].nla_solver

    assert nla_solver.linear_solver == loc.SolverKinsol.LinearSolver.Gmres
    assert nla_solver.maximum_number_of_iterations == 123
    assert nla_solver.upper_half_bandwidth == 1
    assert nla_solver.lower_half_bandwidth == 1

    instance = document.instantiate()

    assert not instance.has_issues

    instance.run()

    assert not instance.has_issues


def test_simulation_with_initial_time():
    file = loc.File(utils.resource_path("api/sed/simulation_with_initial_time.omex"))
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert not instance.has_issues

    instance.run()

    assert not instance.has_issues
    assert instance.progress == 1.0

    VOI_SIZE = 50001
    VOI_START = 0.0
    VOI_END = 50.0

    instance_task = instance.tasks[0]
    voi = instance_task.voi

    assert len(voi) == VOI_SIZE
    assert voi[0] == VOI_START
    assert voi[-1] == VOI_END

    INITIAL_VALUE = 1.0

    x = instance_task.state(0)
    y = instance_task.state(1)
    z = instance_task.state(2)

    assert len(x) == VOI_SIZE
    assert len(y) == VOI_SIZE
    assert len(z) == VOI_SIZE

    assert x[0] != INITIAL_VALUE
    assert y[0] != INITIAL_VALUE
    assert z[0] != INITIAL_VALUE


def test_simulation_with_initial_time_failing():
    file = loc.File(
        utils.resource_path("api/sed/simulation_with_initial_time_failing.omex")
    )
    document = loc.SedDocument(file)
    instance = document.instantiate()

    assert not instance.has_issues
    assert instance.run() == 0.0
    assert instance.has_issues

    # Our simulation failed before reaching its output start time, so we have no results to report, i.e. our results
    # should all be NaN values.

    instance_task = instance.tasks[0]
    voi = instance_task.voi
    state = instance_task.state(0)

    assert len(voi) > 0
    assert all(math.isnan(value) for value in voi)
    assert all(math.isnan(value) for value in state)


def test_changes_to_variables_used_to_initialise_other_variables():
    file = loc.File(
        utils.resource_path("api/sed/variables_initialised_using_variables.cellml")
    )
    document = loc.SedDocument(file)
    instance = document.instantiate()
    model = document.model(0)
    instance_task = instance.tasks[0]

    def initial_value(name):
        for i in range(instance_task.state_count):
            if instance_task.state_name(i) == name:
                return instance_task.state(i)[0]

        for i in range(instance_task.constant_count):
            if instance_task.constant_name(i) == name:
                return instance_task.constant(i)[0]

        for i in range(instance_task.computed_constant_count):
            if instance_task.computed_constant_name(i) == name:
                return instance_task.computed_constant(i)[0]

        return math.nan

    def check_initial_values(expected_initial_values):
        instance.run()

        assert not instance.has_issues

        for name, expected_initial_value in expected_initial_values.items():
            assert math.isclose(
                initial_value(name), expected_initial_value, rel_tol=1e-12
            ), name

    # No changes.

    check_initial_values(
        {
            "main/x": 3.0,
            "main/y": 3.0,
            "main/k2": 3.0,
            "main/k3": 3.0,
            "main/cc": 6.0,
            "main/z": 6.0,
            "main/w": 6.0,
            "main/v": 3.0,
            "main/u": 0.005,
            "main/q": 0.005,
            "main/r": 2.0,
        }
    )

    # Change a constant that is used (directly or indirectly) to initialise some variables.

    model.add_change(loc.SedChangeAttribute("main", "k", "5.0"))

    check_initial_values(
        {
            "main/x": 5.0,
            "main/y": 5.0,
            "main/k2": 5.0,
            "main/k3": 5.0,
            "main/cc": 10.0,
            "main/z": 10.0,
            "main/w": 10.0,
            "main/v": 5.0,
            "main/u": 0.005,
            "main/q": 0.005,
            "main/r": 2.0,
        }
    )

    # Change a state that is used (directly or indirectly) to initialise some variables.

    model.add_change(loc.SedChangeAttribute("main", "x", "7.0"))

    check_initial_values(
        {
            "main/x": 7.0,
            "main/y": 7.0,
            "main/k2": 5.0,
            "main/k3": 7.0,
            "main/cc": 14.0,
            "main/z": 14.0,
            "main/w": 14.0,
            "main/v": 5.0,
            "main/u": 0.005,
            "main/q": 0.005,
            "main/r": 2.0,
        }
    )

    # Change a state that is initialised using a computed constant.

    model.add_change(loc.SedChangeAttribute("main", "z", "1.0"))

    check_initial_values(
        {
            "main/x": 7.0,
            "main/y": 7.0,
            "main/k2": 5.0,
            "main/k3": 7.0,
            "main/cc": 14.0,
            "main/z": 1.0,
            "main/w": 1.0,
            "main/v": 5.0,
            "main/u": 0.005,
            "main/q": 0.005,
            "main/r": 2.0,
        }
    )

    # Change a constant that is initialised using a state.

    model.add_change(loc.SedChangeAttribute("main", "k3", "2.0"))

    check_initial_values(
        {
            "main/x": 7.0,
            "main/y": 7.0,
            "main/k2": 5.0,
            "main/k3": 2.0,
            "main/cc": 4.0,
            "main/z": 1.0,
            "main/w": 1.0,
            "main/v": 5.0,
            "main/u": 0.005,
            "main/q": 0.005,
            "main/r": 2.0,
        }
    )

    # Change some constants that are used to initialise some variables in another component and with different units.

    model.add_change(loc.SedChangeAttribute("initialisation", "u_init", "2.0"))
    model.add_change(loc.SedChangeAttribute("initialisation", "p", "4.0"))

    check_initial_values(
        {
            "main/x": 7.0,
            "main/y": 7.0,
            "main/k2": 5.0,
            "main/k3": 2.0,
            "main/cc": 4.0,
            "main/z": 1.0,
            "main/w": 1.0,
            "main/v": 5.0,
            "main/u": 0.002,
            "main/q": 0.004,
            "main/r": 2.0,
        }
    )

    # Change a constant that is used to initialise a variable in the same component but with different units.

    model.add_change(loc.SedChangeAttribute("main", "s", "4.0"))

    check_initial_values(
        {
            "main/x": 7.0,
            "main/y": 7.0,
            "main/k2": 5.0,
            "main/k3": 2.0,
            "main/cc": 4.0,
            "main/z": 1.0,
            "main/w": 1.0,
            "main/v": 5.0,
            "main/u": 0.002,
            "main/q": 0.004,
            "main/r": 4.0,
        }
    )

    # Remove all our changes.

    model.remove_all_changes()

    check_initial_values(
        {
            "main/x": 3.0,
            "main/y": 3.0,
            "main/k2": 3.0,
            "main/k3": 3.0,
            "main/cc": 6.0,
            "main/z": 6.0,
            "main/w": 6.0,
            "main/v": 3.0,
            "main/u": 0.005,
            "main/q": 0.005,
            "main/r": 2.0,
        }
    )
