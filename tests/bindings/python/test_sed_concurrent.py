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
import threading
import utils


def test_parallel_independent_instances():
    # Note: in JavaScript, we run our instances using startRun() and waitForRun() rather than from several threads since
    #       JavaScript code cannot call libOpenCOR from several threads at once.

    INSTANCE_COUNT = 3
    SIMULATION_PROPERTY = 10000

    instances = []

    for _ in range(INSTANCE_COUNT):
        file = loc.File(utils.resource_path("cellml_2.cellml"))
        document = loc.SedDocument(file)
        simulation = document.simulations[0]

        simulation.number_of_steps = SIMULATION_PROPERTY
        simulation.output_end_time = float(SIMULATION_PROPERTY)

        instances.append(document.instantiate())

    completed_count = 0
    mutex = threading.Lock()

    def run_instance(instance):
        nonlocal completed_count

        instance.run()

        with mutex:
            completed_count += 1

    threads = []

    for instance in instances:
        thread = threading.Thread(target=run_instance, args=(instance,))

        threads.append(thread)
        thread.start()

    for thread in threads:
        thread.join()

    assert completed_count == INSTANCE_COUNT

    for instance in instances:
        assert instance.progress == 1.0
        assert not instance.has_issues


def test_parallel_shared_document():
    # Note: in JavaScript, we run our instances using startRun() and waitForRun() rather than from several threads since
    #       JavaScript code cannot call libOpenCOR from several threads at once.

    SIMULATION_PROPERTY = 10000

    file = loc.File(utils.resource_path("cellml_2.cellml"))
    document = loc.SedDocument(file)
    simulation = document.simulations[0]

    simulation.number_of_steps = SIMULATION_PROPERTY
    simulation.output_end_time = float(SIMULATION_PROPERTY)

    instance1 = document.instantiate()
    instance2 = document.instantiate()
    instance3 = document.instantiate()

    instance1_done = threading.Event()
    instance2_done = threading.Event()
    instance3_done = threading.Event()

    def run_instance(instance, instance_done):
        instance.run()

        instance_done.set()

    thread1 = threading.Thread(target=run_instance, args=(instance1, instance1_done))
    thread2 = threading.Thread(target=run_instance, args=(instance2, instance2_done))
    thread3 = threading.Thread(target=run_instance, args=(instance3, instance3_done))

    thread1.start()
    thread2.start()
    thread3.start()

    thread1.join()
    thread2.join()
    thread3.join()

    assert instance1_done.is_set()
    assert instance2_done.is_set()
    assert instance3_done.is_set()

    assert instance1.progress == 1.0
    assert instance2.progress == 1.0
    assert instance3.progress == 1.0

    assert not instance1.has_issues
    assert not instance2.has_issues
    assert not instance3.has_issues


def test_parallel_async_lifecycle():
    INSTANCE_COUNT = 3
    SIMULATION_PROPERTY = 10000

    instances = []

    for _ in range(INSTANCE_COUNT):
        file = loc.File(utils.resource_path("cellml_2.cellml"))
        document = loc.SedDocument(file)
        simulation = document.simulations[0]

        simulation.number_of_steps = SIMULATION_PROPERTY
        simulation.output_end_time = float(SIMULATION_PROPERTY)

        instances.append(document.instantiate())

    for instance in instances:
        assert instance.start_run() is True

    for instance in instances:
        assert instance.wait_for_run() > 0.0

    for instance in instances:
        assert instance.status == loc.SedInstance.Status.Idle
        assert not instance.has_issues


def test_parallel_instances_with_nla_systems():
    # Make sure that simulations of a model with NLA systems don't interfere with one another when run in parallel, i.e.
    # that they give the same results as when run sequentially.

    INSTANCE_COUNT = 3

    cellml_file = loc.File(utils.resource_path("api/sed/dae/model.cellml"))
    sedml_file = loc.File(utils.resource_path("api/sed/dae/model.sedml"))
    document = loc.SedDocument(sedml_file)

    def results(instance):
        instance_task = instance.tasks[0]

        return [list(instance_task.state(0)), list(instance_task.algebraic_variable(0))]

    sequential_instance = document.instantiate()

    sequential_instance.run()

    assert not sequential_instance.has_issues

    expected_results = results(sequential_instance)
    instances = []

    for _ in range(INSTANCE_COUNT):
        instances.append(document.instantiate())

    for instance in instances:
        assert instance.start_run() is True

    for instance in instances:
        assert instance.wait_for_run() > 0.0

    for instance in instances:
        assert instance.progress == 1.0
        assert not instance.has_issues
        assert results(instance) == expected_results


def test_parallel_documents_from_shared_file():
    # Make sure that documents that are created from the same SED-ML file at the same time only get their own issues.
    # Note: this has no JavaScript equivalent since JavaScript code cannot share a file between threads.

    THREAD_COUNT = 8
    DOCUMENT_COUNT = 50

    file = loc.File(utils.resource_path("api/sed/unsupported_sed_changes.omex"))

    def issue_descriptions(document):
        return [issue.description for issue in document.issues]

    expected_issue_descriptions = issue_descriptions(loc.SedDocument(file))

    assert len(expected_issue_descriptions) == 4

    valid_document_counts = [0] * THREAD_COUNT

    def create_documents(index):
        for _ in range(DOCUMENT_COUNT):
            if issue_descriptions(loc.SedDocument(file)) == expected_issue_descriptions:
                valid_document_counts[index] += 1

    threads = [
        threading.Thread(target=create_documents, args=(i,))
        for i in range(THREAD_COUNT)
    ]

    for thread in threads:
        thread.start()

    for thread in threads:
        thread.join()

    assert valid_document_counts == [DOCUMENT_COUNT] * THREAD_COUNT


def test_parallel_serialisations_of_shared_document():
    # Make sure that serialising the same document from several threads at the same time, using different base paths,
    # always uses the correct base path, be it for a document created from a CellML file or from a SED-ML file.
    # Note: this has no JavaScript equivalent since JavaScript code cannot share a document between threads.

    THREAD_COUNT = 8
    SERIALISATION_COUNT = 50

    for file_name in ["cellml_2.cellml", "api/sed/dae/model.sedml"]:
        file = loc.File(utils.resource_path(file_name))
        document = loc.SedDocument(file)
        base_paths = [utils.RESOURCE_LOCATION, utils.resource_path("api/sed")]
        expected_serialisations = [
            document.serialise(base_paths[0]),
            document.serialise(base_paths[1]),
        ]

        assert expected_serialisations[0] != expected_serialisations[1]

        valid_serialisation_counts = [0] * THREAD_COUNT

        def serialise_document(i):
            index = i % len(base_paths)

            for _ in range(SERIALISATION_COUNT):
                if (
                    document.serialise(base_paths[index])
                    == expected_serialisations[index]
                ):
                    valid_serialisation_counts[i] += 1

        threads = [
            threading.Thread(target=serialise_document, args=(i,))
            for i in range(THREAD_COUNT)
        ]

        for thread in threads:
            thread.start()

        for thread in threads:
            thread.join()

        assert valid_serialisation_counts == [SERIALISATION_COUNT] * THREAD_COUNT
