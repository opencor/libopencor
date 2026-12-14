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

#include "tests/utils.h"

#include <libopencor>

#include <algorithm>
#include <cmath>

TEST(CoverageSedTest, initialise)
{
    static const std::string expectedSerialisation {R"(<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4"/>
)"};

    auto document {libOpenCOR::SedDocument::create()};

    EXPECT_EQ(document->serialise(), expectedSerialisation);
}

TEST(CoverageSedTest, models)
{
    auto document {libOpenCOR::SedDocument::create()};

    EXPECT_FALSE(document->hasModels());
    EXPECT_EQ(document->modelCount(), 0U);
    EXPECT_EQ(document->models().size(), 0U);
    EXPECT_FALSE(document->addModel(nullptr));

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("file.txt"))};
    auto model {libOpenCOR::SedModel::create(document, file)};

    EXPECT_EQ(model->file(), file);

    EXPECT_TRUE(document->addModel(model));

    EXPECT_TRUE(document->hasModels());
    EXPECT_EQ(document->modelCount(), 1U);
    EXPECT_EQ(document->models().size(), 1U);
    EXPECT_EQ(document->models()[0], model);
    EXPECT_EQ(document->model(0), model);
    EXPECT_EQ(document->model(1), nullptr);

    EXPECT_FALSE(document->addModel(model));
    EXPECT_TRUE(document->removeModel(model));

    EXPECT_FALSE(document->hasModels());
    EXPECT_EQ(document->modelCount(), 0U);
    EXPECT_EQ(document->models().size(), 0U);

    EXPECT_FALSE(document->removeModel(nullptr));
    EXPECT_FALSE(document->removeAllModels());

    EXPECT_TRUE(document->addModel(model));
    EXPECT_TRUE(document->removeAllModels());

    EXPECT_FALSE(model->hasChanges());
    EXPECT_EQ(model->changeCount(), 0U);
    EXPECT_EQ(model->changes().size(), 0U);
    EXPECT_FALSE(model->addChange(nullptr));
    EXPECT_FALSE(model->removeAllChanges());

    auto changeAttribute {libOpenCOR::SedChangeAttribute::create("component", "variable", "1.23")};

    EXPECT_TRUE(model->addChange(changeAttribute));

    EXPECT_TRUE(model->hasChanges());
    EXPECT_EQ(model->changeCount(), 1U);
    EXPECT_EQ(model->changes().size(), 1U);
    EXPECT_EQ(model->changes()[0], changeAttribute);
    EXPECT_EQ(model->change(0), changeAttribute);
    EXPECT_EQ(model->change(1), nullptr);

    EXPECT_FALSE(model->addChange(changeAttribute));
    EXPECT_TRUE(model->removeChange(changeAttribute));

    EXPECT_TRUE(model->addChange(changeAttribute));
    EXPECT_TRUE(model->removeAllChanges());

    EXPECT_FALSE(model->hasChanges());
    EXPECT_EQ(model->changeCount(), 0U);
    EXPECT_EQ(model->changes().size(), 0U);

    EXPECT_FALSE(model->removeChange(nullptr));
}

namespace {

std::string sedChangesExpectedSerialisation(const std::string &pSource, const std::string &pChanges)
{
    return std::string(R"(<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version3" xmlns:cellml="http://www.cellml.org/cellml/2.0#" level="1" version="3">
  <listOfModels>
    <model id="model" language="urn:sedml:language:cellml" source="file://)")
        .append(
#ifdef BUILDING_ON_WINDOWS
            std::string("/").append(libOpenCOR::forwardSlashPath(pSource))
#else
            pSource
#endif
                )
        .append(R"(">
      <listOfChanges>)")
        .append(pChanges)
        .append(R"(      </listOfChanges>
    </model>
  </listOfModels>
  <listOfSimulations>
    <uniformTimeCourse id="simulation1" initialTime="0" outputStartTime="0" outputEndTime="50" numberOfPoints="50000">
      <algorithm kisaoID="KISAO:0000019">
        <listOfAlgorithmParameters>
          <algorithmParameter kisaoID="KISAO:0000211" value="1e-07"/>
          <algorithmParameter kisaoID="KISAO:0000475" value="BDF"/>
          <algorithmParameter kisaoID="KISAO:0000481" value="true"/>
          <algorithmParameter kisaoID="KISAO:0000476" value="Newton"/>
          <algorithmParameter kisaoID="KISAO:0000477" value="Dense"/>
          <algorithmParameter kisaoID="KISAO:0000480" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000415" value="500"/>
          <algorithmParameter kisaoID="KISAO:0000467" value="0"/>
          <algorithmParameter kisaoID="KISAO:0000478" value="Banded"/>
          <algorithmParameter kisaoID="KISAO:0000209" value="1e-07"/>
          <algorithmParameter kisaoID="KISAO:0000479" value="0"/>
        </listOfAlgorithmParameters>
      </algorithm>
    </uniformTimeCourse>
  </listOfSimulations>
  <listOfTasks>
    <task id="task1" modelReference="model" simulationReference="simulation1"/>
  </listOfTasks>
</sedML>
)");
}

} // namespace

TEST(CoverageSedTest, changes)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/sed_changes.omex"))};
    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_FALSE(document->hasIssues());
    EXPECT_EQ(document->serialise(), sedChangesExpectedSerialisation(file->childFile(1)->path(), R"(
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;beta&apos;]" newValue="3.0"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;rho&apos;]" newValue="13.0"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;main&apos;]/cellml:variable[@name=&apos;sigma&apos;]" newValue="9.0"/>
)"));

    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES_1 {{
        {libOpenCOR::Issue::Type::ERROR, "SED-ML file: the component and variable names could not be retrieved for the change of type 'changeAttribute' and of target 'invalidTarget'."},
        {libOpenCOR::Issue::Type::ERROR, "SED-ML file: the new value 'invalidNewValue' for the change of type 'changeAttribute' is not a valid double value."},
        {libOpenCOR::Issue::Type::ERROR, "SED-ML file: the component and variable names could not be retrieved for the change of type 'changeAttribute' and of target '/cellml:model/cellml:component[@name=''."},
        {libOpenCOR::Issue::Type::ERROR, "SED-ML file: the component and variable names could not be retrieved for the change of type 'changeAttribute' and of target '/cellml:model/cellml:component[@name='componentName'."},
        {libOpenCOR::Issue::Type::ERROR, "SED-ML file: the component and variable names could not be retrieved for the change of type 'changeAttribute' and of target '/cellml:model/cellml:component[@name='componentName']/cellml:variable[@name=''."},
        {libOpenCOR::Issue::Type::ERROR, "SED-ML file: the component and variable names could not be retrieved for the change of type 'changeAttribute' and of target '/cellml:model/cellml:component[@name='componentName']/cellml:variable[@name='variableName'."},
        {libOpenCOR::Issue::Type::ERROR, "SED-ML file: the component and variable names could not be retrieved for the change of type 'changeAttribute' and of target '/cellml:model/cellml:component[@name='componentName']/cellml:variable[@name='variableName']Invalid'."},
    }};

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/invalid_sed_changes.omex"));
    document = libOpenCOR::SedDocument::create(file);

    EXPECT_EQ_ISSUES(document, EXPECTED_ISSUES_1);
    EXPECT_EQ(document->serialise(), sedChangesExpectedSerialisation(file->childFile(1)->path(), R"(
        <changeAttribute target="invalidTarget" newValue="invalidNewValue"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;" newValue="1.23"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;componentName" newValue="1.23"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;componentName&apos;]/cellml:variable[@name=&apos;" newValue="1.23"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;componentName&apos;]/cellml:variable[@name=&apos;variableName" newValue="1.23"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;componentName&apos;]/cellml:variable[@name=&apos;variableName&apos;]" newValue="1.23"/>
        <changeAttribute target="/cellml:model/cellml:component[@name=&apos;componentName&apos;]/cellml:variable[@name=&apos;variableName&apos;]Invalid" newValue="1.23"/>
)"));

    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES_2 {{
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: only changes of type 'changeAttribute' are currently supported. The change of type 'addXML' has been ignored."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: only changes of type 'changeAttribute' are currently supported. The change of type 'changeXML' has been ignored."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: only changes of type 'changeAttribute' are currently supported. The change of type 'removeXML' has been ignored."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: only changes of type 'changeAttribute' are currently supported. The change of type 'computeChange' has been ignored."},
    }};

    file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/unsupported_sed_changes.omex"));
    document = libOpenCOR::SedDocument::create(file);

    EXPECT_EQ_ISSUES(document, EXPECTED_ISSUES_2);
    EXPECT_EQ(document->serialise(), sedChangesExpectedSerialisation(file->childFile(1)->path(), R"(
        <addXML/>
        <changeXML/>
        <removeXML/>
        <computeChange/>
)"));
}

TEST(CoverageSedTest, simulations)
{
    auto document {libOpenCOR::SedDocument::create()};

    EXPECT_FALSE(document->hasSimulations());
    EXPECT_EQ(document->simulationCount(), 0U);
    EXPECT_EQ(document->simulations().size(), 0U);
    EXPECT_FALSE(document->addSimulation(nullptr));

    auto uniformTimeCourse {libOpenCOR::SedUniformTimeCourse::create(document)};
    auto oneStep {libOpenCOR::SedOneStep::create(document)};
    auto steadyState {libOpenCOR::SedSteadyState::create(document)};
    auto analysis {libOpenCOR::SedAnalysis::create(document)};

    EXPECT_TRUE(document->addSimulation(uniformTimeCourse));
    EXPECT_TRUE(document->addSimulation(oneStep));
    EXPECT_TRUE(document->addSimulation(steadyState));
    EXPECT_TRUE(document->addSimulation(analysis));

    EXPECT_TRUE(document->hasSimulations());
    EXPECT_EQ(document->simulationCount(), 4U);
    EXPECT_EQ(document->simulations().size(), 4U);
    EXPECT_EQ(document->simulations()[0], uniformTimeCourse);
    EXPECT_EQ(document->simulations()[1], oneStep);
    EXPECT_EQ(document->simulations()[2], steadyState);
    EXPECT_EQ(document->simulations()[3], analysis);
    EXPECT_EQ(document->simulation(0), uniformTimeCourse);
    EXPECT_EQ(document->simulation(1), oneStep);
    EXPECT_EQ(document->simulation(2), steadyState);
    EXPECT_EQ(document->simulation(3), analysis);
    EXPECT_EQ(document->simulation(4), nullptr);

    EXPECT_FALSE(document->addSimulation(uniformTimeCourse));
    EXPECT_TRUE(document->removeSimulation(uniformTimeCourse));

    EXPECT_FALSE(document->addSimulation(oneStep));
    EXPECT_TRUE(document->removeSimulation(oneStep));

    EXPECT_FALSE(document->addSimulation(steadyState));
    EXPECT_TRUE(document->removeSimulation(steadyState));

    EXPECT_FALSE(document->addSimulation(analysis));
    EXPECT_TRUE(document->removeSimulation(analysis));

    EXPECT_FALSE(document->hasSimulations());
    EXPECT_EQ(document->simulationCount(), 0U);
    EXPECT_EQ(document->simulations().size(), 0U);

    EXPECT_FALSE(document->removeSimulation(nullptr));
    EXPECT_FALSE(document->removeAllSimulations());

    EXPECT_TRUE(document->addSimulation(uniformTimeCourse));
    EXPECT_TRUE(document->removeAllSimulations());
}

namespace {

std::string sedTaskExpectedSerialisation(bool pWithProperties)
{
    return std::string(R"(<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfTasks>
    <task id="task1")")
        .append(pWithProperties ? R"( modelReference="model1" simulationReference="simulation1")" : "")
        .append(R"(/>
  </listOfTasks>
</sedML>
)");
}

} // namespace

TEST(CoverageSedTest, tasks)
{
    auto document {libOpenCOR::SedDocument::create()};

    EXPECT_FALSE(document->hasTasks());
    EXPECT_EQ(document->taskCount(), 0U);
    EXPECT_EQ(document->tasks().size(), 0U);
    EXPECT_FALSE(document->addTask(nullptr));

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto model {libOpenCOR::SedModel::create(document, file)};
    auto simulation {libOpenCOR::SedUniformTimeCourse::create(document)};
    auto task {libOpenCOR::SedTask::create(document, model, simulation)};

    EXPECT_EQ(task->model(), model);
    EXPECT_EQ(task->simulation(), simulation);

    EXPECT_TRUE(document->addTask(task));

    EXPECT_TRUE(document->hasTasks());
    EXPECT_EQ(document->taskCount(), 1U);
    EXPECT_EQ(document->tasks().size(), 1U);
    EXPECT_EQ(document->tasks()[0], task);
    EXPECT_EQ(document->task(0), task);
    EXPECT_EQ(document->task(1), nullptr);

    EXPECT_EQ(document->serialise(), sedTaskExpectedSerialisation(true));

    task->setModel(nullptr);
    task->setSimulation(nullptr);

    EXPECT_EQ(task->model(), nullptr);
    EXPECT_EQ(task->simulation(), nullptr);

    EXPECT_EQ(document->serialise(), sedTaskExpectedSerialisation(false));

    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES {{
        {libOpenCOR::Issue::Type::ERROR, "Task: task 'task1' requires a model."},
        {libOpenCOR::Issue::Type::ERROR, "Task: task 'task1' requires a simulation."},
    }};

    auto instance {document->instantiate()};

    EXPECT_EQ_ISSUES(instance, EXPECTED_ISSUES);

    EXPECT_FALSE(document->addTask(task));
    EXPECT_TRUE(document->removeTask(task));

    EXPECT_FALSE(document->hasTasks());
    EXPECT_EQ(document->taskCount(), 0U);
    EXPECT_EQ(document->tasks().size(), 0U);

    EXPECT_FALSE(document->removeTask(nullptr));
    EXPECT_FALSE(document->removeAllTasks());

    EXPECT_TRUE(document->addTask(task));
    EXPECT_TRUE(document->removeAllTasks());
}

TEST(CoverageSedTest, odeSolver)
{
    auto document {libOpenCOR::SedDocument::create()};
    auto simulation {libOpenCOR::SedUniformTimeCourse::create(document)};

    EXPECT_EQ(simulation->odeSolver(), nullptr);

    auto solver {libOpenCOR::SolverCvode::create()};

    simulation->setOdeSolver(solver);

    EXPECT_EQ(simulation->odeSolver(), solver);

    simulation->setOdeSolver(nullptr);

    EXPECT_EQ(simulation->odeSolver(), nullptr);
}

TEST(CoverageSedTest, nlaSolver)
{
    auto document {libOpenCOR::SedDocument::create()};
    auto simulation {libOpenCOR::SedUniformTimeCourse::create(document)};

    EXPECT_EQ(simulation->nlaSolver(), nullptr);

    auto solver {libOpenCOR::SolverKinsol::create()};

    simulation->setNlaSolver(solver);

    EXPECT_EQ(simulation->nlaSolver(), solver);

    simulation->setNlaSolver(nullptr);

    EXPECT_EQ(simulation->nlaSolver(), nullptr);
}

TEST(CoverageSedTest, sedBase)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    auto simulation {libOpenCOR::SedOneStep::create(document)};

    EXPECT_EQ(simulation->id(), "simulation2");

    EXPECT_TRUE(libOpenCOR::SedBase::isValidId("my_simulation"));
    EXPECT_TRUE(simulation->setId("my_simulation"));
    EXPECT_EQ(simulation->id(), "my_simulation");

    // An id that is not a valid SED-ML identifier is rejected, leaving the id unchanged.

    for (const auto &id : std::vector<std::string> {"", "my simulation", "1simulation", "simulation-1", "simulation\x01", "\xFF"}) {
        EXPECT_FALSE(libOpenCOR::SedBase::isValidId(id));
        EXPECT_FALSE(simulation->setId(id));
        EXPECT_EQ(simulation->id(), "my_simulation");
    }
}

TEST(CoverageSedTest, sedIds)
{
    // An id must be unique within the simulation experiment description for which an object was created.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    auto model {document->models()[0]};
    auto simulation {document->simulations()[0]};
    auto task {document->tasks()[0]};

    EXPECT_EQ(model->id(), "model1");
    EXPECT_EQ(simulation->id(), "simulation1");
    EXPECT_EQ(task->id(), "task1");

    // A new object is not given the id of an existing object, but it can be given an id that is not used anymore.

    EXPECT_TRUE(model->setId("model2"));

    auto otherModel {libOpenCOR::SedModel::create(document, file)};

    EXPECT_EQ(otherModel->id(), "model1");

    // An id that is already used by another object, whatever its type, is a duplicate and is therefore rejected,
    // leaving the id unchanged, even though it is a valid SED-ML identifier. The id of an object is, however, not a
    // duplicate, so an object can be given its own id.

    for (const auto &id : std::vector<std::string> {"model2", "simulation1", "task1"}) {
        EXPECT_TRUE(libOpenCOR::SedBase::isValidId(id));
        EXPECT_TRUE(otherModel->isDuplicateId(id));
        EXPECT_FALSE(otherModel->setId(id));
        EXPECT_EQ(otherModel->id(), "model1");
    }

    EXPECT_FALSE(otherModel->isDuplicateId("model1"));
    EXPECT_TRUE(otherModel->setId("model1"));
    EXPECT_FALSE(otherModel->isDuplicateId("my_model"));

    // A removed object releases its id, which can then be given to another object, in which case the id of the removed
    // object is a duplicate and the removed object can only be added back once it has been given another id.

    EXPECT_TRUE(document->removeModel(model));
    EXPECT_FALSE(model->isDuplicateId("model2"));
    EXPECT_TRUE(otherModel->setId("model2"));
    EXPECT_TRUE(model->isDuplicateId("model2"));
    EXPECT_FALSE(model->setId("model2"));
    EXPECT_FALSE(document->addModel(model));
    EXPECT_TRUE(model->setId("my_model"));
    EXPECT_TRUE(document->addModel(model));
    EXPECT_TRUE(otherModel->isDuplicateId("my_model"));
    EXPECT_FALSE(otherModel->setId("my_model"));
    EXPECT_EQ(document->models().size(), 1U);
    EXPECT_EQ(document->models()[0], model);

    // A destroyed object releases its id, even if it was never added to its simulation experiment description, so that
    // its id can then be given to another object.

    auto transientModel {libOpenCOR::SedModel::create(document, file)};

    EXPECT_EQ(transientModel->id(), "model1");
    EXPECT_TRUE(otherModel->isDuplicateId("model1"));

    transientModel.reset();

    EXPECT_FALSE(otherModel->isDuplicateId("model1"));
    EXPECT_TRUE(otherModel->setId("model1"));
    EXPECT_EQ(otherModel->id(), "model1");

    // An object can only be added to the simulation experiment description for which it was created.

    auto otherDocument {libOpenCOR::SedDocument::create()};

    EXPECT_FALSE(otherDocument->addModel(otherModel));
    EXPECT_FALSE(otherDocument->addSimulation(simulation));
    EXPECT_FALSE(otherDocument->addTask(task));
    EXPECT_FALSE(otherDocument->hasModels());
    EXPECT_FALSE(otherDocument->hasSimulations());
    EXPECT_FALSE(otherDocument->hasTasks());

    // An object which simulation experiment description doesn't exist anymore has no duplicate id, so it can be given
    // any valid id, but it cannot be added to another simulation experiment description.

    auto orphanSimulation {libOpenCOR::SedOneStep::create(otherDocument)};

    otherDocument.reset();

    EXPECT_EQ(orphanSimulation->id(), "simulation1");
    EXPECT_FALSE(orphanSimulation->isDuplicateId("my_simulation"));
    EXPECT_TRUE(orphanSimulation->setId("my_simulation"));
    EXPECT_EQ(orphanSimulation->id(), "my_simulation");
    EXPECT_FALSE(document->addSimulation(orphanSimulation));
}

TEST(CoverageSedTest, sedChangeAttribute)
{
    // A change attribute can only be created with component and variable names that are valid CellML identifiers and
    // with a new value that is a valid double value.

    EXPECT_EQ(libOpenCOR::SedChangeAttribute::create("my component", "variable", "1.23"), nullptr);
    EXPECT_EQ(libOpenCOR::SedChangeAttribute::create("component", "1variable", "1.23"), nullptr);
    EXPECT_EQ(libOpenCOR::SedChangeAttribute::create("component", "variable", "abc"), nullptr);

    auto changeAttribute {libOpenCOR::SedChangeAttribute::create("component", "variable", "1.23")};

    EXPECT_TRUE(changeAttribute->setComponentName("new_component"));
    EXPECT_TRUE(changeAttribute->setVariableName("new_variable"));

    // A new value can be any decimal number, which value must be finite once rounded to the nearest double value.

    for (const auto &newValue : std::vector<std::string> {"1.", ".5", "+1.5e-3", "-1E+3", "1e-400", "4.56"}) {
        EXPECT_TRUE(changeAttribute->setNewValue(newValue));
        EXPECT_EQ(changeAttribute->newValue(), newValue);
    }

    // A component name, variable name, or new value that is not valid is rejected, leaving it unchanged.

    for (const auto &name : std::vector<std::string> {"", "my component", "1component", "_1", "component\x01", "\xFF"}) {
        EXPECT_FALSE(changeAttribute->setComponentName(name));
        EXPECT_FALSE(changeAttribute->setVariableName(name));
    }

    for (const auto &newValue : std::vector<std::string> {"", "abc", "1.23abc", "1.23\x01", "\xFF", ".", "1e400", "inf", "nan", "0x1", " 1"}) {
        EXPECT_FALSE(changeAttribute->setNewValue(newValue));
    }

    EXPECT_EQ(changeAttribute->componentName(), "new_component");
    EXPECT_EQ(changeAttribute->variableName(), "new_variable");
    EXPECT_EQ(changeAttribute->newValue(), "4.56");
    EXPECT_EQ(changeAttribute->target(), "/cellml:model/cellml:component[@name='new_component']/cellml:variable[@name='new_variable']");
}

TEST(CoverageSedTest, sedOneStep)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    auto simulation {libOpenCOR::SedOneStep::create(document)};

    static const auto STEP {1.23};

    EXPECT_EQ(simulation->step(), 1.0);

    simulation->setStep(STEP);

    EXPECT_EQ(simulation->step(), STEP);
}

TEST(CoverageSedTest, sedUniformTimeCourse)
{
    static const auto INITIAL_TIME {1.23};
    static const auto OUTPUT_START_TIME {4.56};
    static const auto OUTPUT_END_TIME {7.89};
    static const auto NUMBER_OF_STEPS {10};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    auto simulation {libOpenCOR::SedUniformTimeCourse::create(document)};

    EXPECT_EQ(simulation->initialTime(), 0.0);
    EXPECT_EQ(simulation->outputStartTime(), 0.0);
    EXPECT_EQ(simulation->outputEndTime(), 1000.0);
    EXPECT_EQ(simulation->numberOfSteps(), 1000);

    simulation->setInitialTime(INITIAL_TIME);
    simulation->setOutputStartTime(OUTPUT_START_TIME);
    simulation->setOutputEndTime(OUTPUT_END_TIME);
    simulation->setNumberOfSteps(NUMBER_OF_STEPS);

    EXPECT_EQ(simulation->initialTime(), INITIAL_TIME);
    EXPECT_EQ(simulation->outputStartTime(), OUTPUT_START_TIME);
    EXPECT_EQ(simulation->outputEndTime(), OUTPUT_END_TIME);
    EXPECT_EQ(simulation->numberOfSteps(), NUMBER_OF_STEPS);
}

TEST(CoverageSedTest, sedInstanceAndSedInstanceTaskDifferentialModel)
{
    static const libOpenCOR::ExpectedIssues EXPECTED_INSTANTIATION_ISSUES {{
        {libOpenCOR::Issue::Type::ERROR, "Task instance | CVODE: the upper half-bandwidth cannot be equal to -1. It must be between 0 and 3."},
    }};
    static const libOpenCOR::ExpectedIssues EXPECTED_RUN_ISSUES {{
        {libOpenCOR::Issue::Type::ERROR, "Task | CVODE: the upper half-bandwidth cannot be equal to -1. It must be between 0 and 3."},
    }};
    static const auto UPPER_HALF_BANDWIDTH {-1};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/solver/ode.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &solver {std::dynamic_pointer_cast<libOpenCOR::SolverCvode>(document->simulations()[0]->odeSolver())};

    solver->setLinearSolver(libOpenCOR::SolverCvode::LinearSolver::BANDED);
    solver->setUpperHalfBandwidth(UPPER_HALF_BANDWIDTH);

    auto instance {document->instantiate()};
    const auto &instanceTask {instance->tasks()[0]};

    EXPECT_EQ_ISSUES(instance, EXPECTED_INSTANTIATION_ISSUES);

    EXPECT_EQ(instance->hasTasks(), true);
    EXPECT_EQ(instance->taskCount(), 1U);
    EXPECT_EQ(instance->task(0), instanceTask);
    EXPECT_EQ(instance->task(1), nullptr);

    EXPECT_EQ(instanceTask->voi().size(), 0U);
    EXPECT_EQ(instanceTask->voiName(), "environment/time");
    EXPECT_EQ(instanceTask->voiUnit(), "millisecond");

    EXPECT_EQ(instanceTask->stateCount(), 4U);
    EXPECT_EQ(instanceTask->state(0).size(), 0U);
    EXPECT_EQ(instanceTask->state(4).size(), 0U);
    EXPECT_EQ(instanceTask->stateName(0), "membrane/V");
    EXPECT_EQ(instanceTask->stateName(4), "");
    EXPECT_EQ(instanceTask->stateUnit(0), "millivolt");
    EXPECT_EQ(instanceTask->stateUnit(4), "");

    EXPECT_EQ(instanceTask->rateCount(), 4U);
    EXPECT_EQ(instanceTask->rate(0).size(), 0U);
    EXPECT_EQ(instanceTask->rate(4).size(), 0U);
    EXPECT_EQ(instanceTask->rateName(0), "membrane/V'");
    EXPECT_EQ(instanceTask->rateName(4), "");
    EXPECT_EQ(instanceTask->rateUnit(0), "millivolt/millisecond");
    EXPECT_EQ(instanceTask->rateUnit(4), "");

    EXPECT_EQ(instanceTask->constantCount(), 5U);
    EXPECT_EQ(instanceTask->constant(0).size(), 0U);
    EXPECT_EQ(instanceTask->constant(5).size(), 0U);
    EXPECT_EQ(instanceTask->constantName(0), "membrane/Cm");
    EXPECT_EQ(instanceTask->constantName(5), "");
    EXPECT_EQ(instanceTask->constantUnit(0), "microF_per_cm2");
    EXPECT_EQ(instanceTask->constantUnit(5), "");

    EXPECT_EQ(instanceTask->computedConstantCount(), 3U);
    EXPECT_EQ(instanceTask->computedConstant(0).size(), 0U);
    EXPECT_EQ(instanceTask->computedConstant(3).size(), 0U);
    EXPECT_EQ(instanceTask->computedConstantName(0), "leakage_current/E_L");
    EXPECT_EQ(instanceTask->computedConstantName(3), "");
    EXPECT_EQ(instanceTask->computedConstantUnit(0), "millivolt");
    EXPECT_EQ(instanceTask->computedConstantUnit(3), "");

    EXPECT_EQ(instanceTask->algebraicVariableCount(), 10U);
    EXPECT_EQ(instanceTask->algebraicVariable(0).size(), 0U);
    EXPECT_EQ(instanceTask->algebraicVariable(10).size(), 0U);
    EXPECT_EQ(instanceTask->algebraicVariableName(0), "membrane/i_Stim");
    EXPECT_EQ(instanceTask->algebraicVariableName(10), "");
    EXPECT_EQ(instanceTask->algebraicVariableUnit(0), "microA_per_cm2");
    EXPECT_EQ(instanceTask->algebraicVariableUnit(10), "");

    instance->run();

    EXPECT_EQ_ISSUES(instance, EXPECTED_RUN_ISSUES);
}

TEST(CoverageSedTest, sedInstanceAndSedInstanceTaskNonDifferentialModel)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/solver/nla1.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};

    auto instance {document->instantiate()};
    const auto &instanceTask {instance->tasks()[0]};

    EXPECT_EQ(instanceTask->voi().size(), 0U);
    EXPECT_EQ(instanceTask->voiName(), "");
    EXPECT_EQ(instanceTask->voiUnit(), "");

    EXPECT_EQ(instanceTask->stateCount(), 0U);
    EXPECT_EQ(instanceTask->state(0).size(), 0U);
    EXPECT_EQ(instanceTask->stateName(0), "");
    EXPECT_EQ(instanceTask->stateUnit(0), "");

    EXPECT_EQ(instanceTask->rateCount(), 0U);
    EXPECT_EQ(instanceTask->rate(0).size(), 0U);
    EXPECT_EQ(instanceTask->rateName(0), "");
    EXPECT_EQ(instanceTask->rateUnit(0), "");
}

TEST(CoverageSedTest, sedDocument)
{
    // Note: the three following URLs use http rather than https to help with coverage testing.

    auto file {libOpenCOR::File::create("http://raw.githubusercontent.com/opencor/libopencor/master/tests/res/cellml_2.cellml")};
    libOpenCOR::SedDocument::create(file);

    file = libOpenCOR::File::create("http://raw.githubusercontent.com/opencor/libopencor/master/tests/res/cellml_2.sedml");
    libOpenCOR::SedDocument::create(file);

    file = libOpenCOR::File::create("http://raw.githubusercontent.com/opencor/libopencor/master/tests/res/cellml_2.omex");
    libOpenCOR::SedDocument::create(file);
}

TEST(CoverageSedTest, solver)
{
    // Get the duplicate() method of different solvers to be covered.

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};

    document->simulations()[0]->setOdeSolver(libOpenCOR::SolverForwardEuler::create());

    auto instance {document->instantiate()};

    instance->run();

    EXPECT_FALSE(instance->hasIssues());

    document->simulations()[0]->setOdeSolver(libOpenCOR::SolverFourthOrderRungeKutta::create());

    instance = document->instantiate();

    instance->run();

    EXPECT_FALSE(instance->hasIssues());

    document->simulations()[0]->setOdeSolver(libOpenCOR::SolverHeun::create());

    instance = document->instantiate();

    instance->run();

    EXPECT_FALSE(instance->hasIssues());

    document->simulations()[0]->setOdeSolver(libOpenCOR::SolverSecondOrderRungeKutta::create());

    instance = document->instantiate();

    instance->run();

    EXPECT_FALSE(instance->hasIssues());
}

TEST(CoverageSedTest, math)
{
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/math.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    auto instance {document->instantiate()};
    const auto &instanceTask {instance->tasks()[0]};

    EXPECT_EQ(instanceTask->constantCount(), 0U);
    EXPECT_EQ(instanceTask->computedConstantCount(), 37U);
    EXPECT_EQ(instanceTask->algebraicVariableCount(), 0U);

    instance->run();

    static const auto COMPUTED_CONSTANT_VALUES {std::vector<double>({243.0, 3.0, 7.0, 20.085536923187668, 1.0986122886681098, 0.47712125471966244, 4.0, 3.0, 3.0, 5.0,
                                                                     3.0, 0.14112000805986721, -0.98999249660044542, -0.1425465430742778, -1.0101086659079939,
                                                                     7.0861673957371867, -7.0152525514345339, 10.017874927409903, 10.067661995777765,
                                                                     0.99505475368673046, 0.099327927419433207, 0.099821569668822732, 1.0049698233136892,
                                                                     0.30469265401539747, 1.266103672779499, 1.2490457723982544, 1.2309594173407747,
                                                                     0.33983690945412193, 0.32175055439664219, 1.8184464592320668, 1.7627471740390861,
                                                                     0.30951960420311175, 1.8738202425274144, 0.32745015023725843, 0.34657359027997264,
                                                                     std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()})};
    static const auto COMPUTED_CONSTANT_ABS_TOLS {std::vector<double>({0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001,
                                                                       0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001,
                                                                       0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001,
                                                                       0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001,
                                                                       0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001})};

    EXPECT_EQ_VALUES(instanceTask, 0, {}, {}, {}, {}, {}, {}, COMPUTED_CONSTANT_VALUES, COMPUTED_CONSTANT_ABS_TOLS, {}, {});
}

TEST(CoverageSedTest, mathWithVoi)
{
    // Note: unlike in the math test, our mathematical functions are evaluated at run time rather than possibly at
    //       compile time. Also, LLVM may optimise 2^t to exp2(t), in which case exp2() must be available to our model.

    static const auto OUTPUT_END_TIME {10.0};
    static const auto NUMBER_OF_STEPS {10};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/math_with_voi.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {std::dynamic_pointer_cast<libOpenCOR::SedUniformTimeCourse>(document->simulations()[0])};

    simulation->setOutputEndTime(OUTPUT_END_TIME);
    simulation->setNumberOfSteps(NUMBER_OF_STEPS);

    auto instance {document->instantiate()};
    const auto &instanceTask {instance->tasks()[0]};

    EXPECT_EQ(instanceTask->stateCount(), 1U);
    EXPECT_EQ(instanceTask->constantCount(), 0U);
    EXPECT_EQ(instanceTask->computedConstantCount(), 0U);
    EXPECT_EQ(instanceTask->algebraicVariableCount(), 35U);

    instance->run();

    EXPECT_FALSE(instance->hasIssues());

    // At t = 0, our algebraic variables have the same values as the computed constants of the math test.

    static const auto STATE_VALUES {std::vector<double>({0.0})};
    static const auto STATE_ABS_TOLS {std::vector<double>({0.0000001})};
    static const auto RATE_VALUES {std::vector<double>({1.0})};
    static const auto RATE_ABS_TOLS {std::vector<double>({0.0000001})};
    static const auto ALGEBRAIC_VALUES {std::vector<double>({243.0, 3.0, 7.0, 20.085536923187668, 1.0986122886681098,
                                                             0.47712125471966244, 4.0, 3.0, 3.0, 5.0, 3.0,
                                                             0.14112000805986721, -0.98999249660044542,
                                                             -0.1425465430742778, -1.0101086659079939,
                                                             7.0861673957371867, -7.0152525514345339,
                                                             10.017874927409903, 10.067661995777765,
                                                             0.99505475368673046, 0.099327927419433207,
                                                             0.099821569668822732, 1.0049698233136892,
                                                             0.30469265401539747, 1.266103672779499,
                                                             1.2490457723982544, 1.2309594173407747,
                                                             0.33983690945412193, 0.32175055439664219,
                                                             1.8184464592320668, 1.7627471740390861,
                                                             0.30951960420311175, 1.8738202425274144,
                                                             0.32745015023725843, 0.34657359027997264})};
    static const auto ALGEBRAIC_ABS_TOLS {std::vector<double>({0.0000001, 0.0000001, 0.0000001, 0.0000001, 0.0000001,
                                                               0.0000001, 0.0000001, 0.0000001, 0.0000001,
                                                               0.0000001, 0.0000001, 0.0000001, 0.0000001,
                                                               0.0000001, 0.0000001, 0.0000001, 0.0000001,
                                                               0.0000001, 0.0000001, 0.0000001, 0.0000001,
                                                               0.0000001, 0.0000001, 0.0000001, 0.0000001,
                                                               0.0000001, 0.0000001, 0.0000001, 0.0000001,
                                                               0.0000001, 0.0000001, 0.0000001, 0.0000001,
                                                               0.0000001, 0.0000001})};

    EXPECT_EQ_VALUES(instanceTask, 0, STATE_VALUES, STATE_ABS_TOLS, RATE_VALUES, RATE_ABS_TOLS, {}, {}, {}, {}, ALGEBRAIC_VALUES, ALGEBRAIC_ABS_TOLS);

    // At t = 10, x = (2^10-1)/ln(2).

    static const auto X_VALUE {1475.8770268294097};
    static const auto X_ABS_TOL {0.01};

    EXPECT_NEAR(instanceTask->state(0)[NUMBER_OF_STEPS], X_VALUE, X_ABS_TOL);
}

TEST(CoverageSedTest, KinsolWithInfAndOrNanValues)
{
    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES = {
        {libOpenCOR::Issue::Type::ERROR, "Task instance | KINSOL: the NLA system could not be solved (it contains some Inf and/or NaN values)."},
    };

    auto file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/kinsol_with_inf_and_or_nan_values.cellml"));
    auto document = libOpenCOR::SedDocument::create(file);
    auto instance = document->instantiate();

    EXPECT_EQ_ISSUES(instance, EXPECTED_ISSUES);
}

TEST(CoverageSedTest, KinsolWithNoSolution)
{
    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES = {
        {libOpenCOR::Issue::Type::ERROR, "Task instance | KINSOL: the linear solver's setup function failed in an unrecoverable manner."},
    };

    auto file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/kinsol_with_no_solution.cellml"));
    auto document = libOpenCOR::SedDocument::create(file);
    auto instance = document->instantiate();

    EXPECT_EQ_ISSUES(instance, EXPECTED_ISSUES);
}

TEST(CoverageSedTest, KinsolWithNoSolutionOverTime)
{
    // The first NLA system of our model only has a solution until t = ln(2) while its second NLA system always has a
    // solution, so our simulation should fail at t = ln(2), whether we use a fixed-step ODE solver or CVODE.
    // Note #1: we cannot check the full description of CVODE's error since it includes the step size, which may vary
    //          from one platform to another.
    // Note #2: KINSOL reuses the Jacobian of an NLA system from one solve to the next, which, with CVODE (which solves
    //          our NLA systems many times per step), results in KINSOL failing because of its line search rather than
    //          because of its maximum number of iterations.

    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES = {
        {libOpenCOR::Issue::Type::ERROR, "Task | KINSOL: the maximum number of iterations was reached before convergence."},
    };
    static const std::string CVODE_KINSOL_ERROR {"Task | KINSOL: the line search algorithm was unable to find an iterate sufficiently distinct from the current iterate."};
    static const std::string CVODE_ERROR_START {"Task | CVODE: at t = 0.6931"};
    static constexpr auto OUTPUT_END_TIME {2.0};
    static constexpr auto NUMBER_OF_STEPS {20};
    static constexpr auto STEP {0.01};
    static constexpr auto LAST_VALID_INDEX {6};

    auto file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/kinsol_with_no_solution_over_time.cellml"));
    auto document = libOpenCOR::SedDocument::create(file);
    const auto &simulation {std::dynamic_pointer_cast<libOpenCOR::SedUniformTimeCourse>(document->simulations()[0])};
    auto forwardEuler {libOpenCOR::SolverForwardEuler::create()};

    simulation->setOutputEndTime(OUTPUT_END_TIME);
    simulation->setNumberOfSteps(NUMBER_OF_STEPS);

    forwardEuler->setStep(STEP);

    simulation->setOdeSolver(forwardEuler);

    auto instance {document->instantiate()};

    EXPECT_FALSE(instance->hasIssues());

    instance->run();

    EXPECT_EQ_ISSUES(instance, EXPECTED_ISSUES);
    EXPECT_FALSE(std::isnan(instance->tasks()[0]->voi()[LAST_VALID_INDEX]));
    EXPECT_TRUE(std::isnan(instance->tasks()[0]->voi()[LAST_VALID_INDEX + 1]));

    simulation->setOdeSolver(libOpenCOR::SolverCvode::create());

    instance = document->instantiate();

    EXPECT_FALSE(instance->hasIssues());

    instance->run();

    GTEST_ASSERT_EQ(instance->issueCount(), 2U);
    EXPECT_EQ(instance->issue(0)->description(), CVODE_KINSOL_ERROR);
    EXPECT_EQ(instance->issue(1)->description().substr(0, CVODE_ERROR_START.size()), CVODE_ERROR_START);
    EXPECT_FALSE(std::isnan(instance->tasks()[0]->voi()[LAST_VALID_INDEX]));
    EXPECT_TRUE(std::isnan(instance->tasks()[0]->voi()[LAST_VALID_INDEX + 1]));
}

TEST(CoverageSedTest, KinsolWithNoSolutionWhenInitialising)
{
    // The first NLA system of our model (a^2+x = 1) has no solution for x > 1, so if the initial value of x gets set to
    // 2 after our instance has been created, then our model cannot be (re)initialised when running our instance,
    // whether we use a fixed-step ODE solver or CVODE. Our simulation should therefore stop there and we should have no
    // results to report.

    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES = {
        {libOpenCOR::Issue::Type::ERROR, "Task | KINSOL: the linear solver's setup function failed in an unrecoverable manner."},
    };
    static constexpr auto OUTPUT_END_TIME {2.0};
    static constexpr auto NUMBER_OF_STEPS {20};
    static constexpr auto STEP {0.01};

    auto file = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/kinsol_with_no_solution_over_time.cellml"));
    auto forwardEuler {libOpenCOR::SolverForwardEuler::create()};

    forwardEuler->setStep(STEP);

    auto isNan = [](double pValue) {
        return std::isnan(pValue);
    };

    for (const libOpenCOR::SolverOdePtr &odeSolver : {libOpenCOR::SolverOdePtr {forwardEuler}, libOpenCOR::SolverOdePtr {libOpenCOR::SolverCvode::create()}}) {
        auto document = libOpenCOR::SedDocument::create(file);
        const auto &simulation {std::dynamic_pointer_cast<libOpenCOR::SedUniformTimeCourse>(document->simulations()[0])};

        simulation->setOutputEndTime(OUTPUT_END_TIME);
        simulation->setNumberOfSteps(NUMBER_OF_STEPS);
        simulation->setOdeSolver(odeSolver);

        auto instance {document->instantiate()};

        EXPECT_FALSE(instance->hasIssues());

        document->models()[0]->addChange(libOpenCOR::SedChangeAttribute::create("my_component", "x", "2.0"));

        EXPECT_EQ(instance->run(), 0.0);
        EXPECT_EQ_ISSUES(instance, EXPECTED_ISSUES);
        EXPECT_EQ(instance->progress(), 0.0);

        const auto &instanceTask {instance->tasks()[0]};

        EXPECT_EQ(instanceTask->voi().size(), NUMBER_OF_STEPS + 1);
        EXPECT_TRUE(std::ranges::all_of(instanceTask->voi(), isNan));
        EXPECT_TRUE(std::ranges::all_of(instanceTask->state(0), isNan));
    }
}

TEST(CoverageSedTest, sedmlFileNlaAlgorithmAndNlaAlgorithm)
{
    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES = {
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: the NLA solver is already set for the simulation 'simulation1'. The one specified in the nlaAlgorithm element will be ignored."},
    };

    auto cellmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model.cellml"));
    auto sedmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model_nla_algorithm_and_nla_algorithm.sedml"));
    auto document = libOpenCOR::SedDocument::create(sedmlFile);

    EXPECT_EQ_ISSUES(document, EXPECTED_ISSUES);
}

TEST(CoverageSedTest, sedmlFileSeveralNlaAlgorithms)
{
    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES = {
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: multiple nlaAlgorithm elements have been found for the simulation 'simulation1'. The first one will be used."},
    };

    auto cellmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model.cellml"));
    auto sedmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model_several_nla_algorithms.sedml"));
    auto document = libOpenCOR::SedDocument::create(sedmlFile);

    EXPECT_EQ_ISSUES(document, EXPECTED_ISSUES);
}

TEST(CoverageSedTest, sedmlFileUnknownNlaAlgorithm)
{
    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES = {
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: the NLA solver 'KISAO:0000000' in simulation 'simulation1' is not recognised. The KINSOL solver will be used instead."},
    };

    auto cellmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model.cellml"));
    auto sedmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model_unknown_nla_algorithm.sedml"));
    auto document = libOpenCOR::SedDocument::create(sedmlFile);

    EXPECT_EQ_ISSUES(document, EXPECTED_ISSUES);
}

TEST(CoverageSedTest, sedmlFileBranchCoverage)
{
    auto cellmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model.cellml"));
    auto sedmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model_branch_coverage.sedml"));
    auto document = libOpenCOR::SedDocument::create(sedmlFile);
}

TEST(CoverageSedTest, sedmlFileNoNlaAlgorithm)
{
    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES = {
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: the NLA solver '' in simulation 'simulation1' is not recognised. The KINSOL solver will be used instead."},
    };

    auto cellmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model.cellml"));
    auto sedmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model_no_nla_algorithm.sedml"));
    auto document = libOpenCOR::SedDocument::create(sedmlFile);

    EXPECT_EQ_ISSUES(document, EXPECTED_ISSUES);
}

TEST(CoverageSedTest, legacySedmlFileNlaAlgorithmAndNlaSolver)
{
    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES = {
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: the NLA solver 'KINSOL' is specified in both the algorithm element and in the annotation of the simulation 'simulation1'. The one specified in the algorithm element will be used."},
    };

    auto cellmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model.cellml"));
    auto sedmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model_legacy_nla_algorithm_and_nla_solver.sedml"));
    auto document = libOpenCOR::SedDocument::create(sedmlFile);

    EXPECT_EQ_ISSUES(document, EXPECTED_ISSUES);
}

TEST(CoverageSedTest, legacySedmlFileSeveralNlaSolvers)
{
    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES = {
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: multiple NLA solvers have been found in the annotation of the simulation 'simulation1'. The first one will be used."},
    };

    auto cellmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model.cellml"));
    auto sedmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model_legacy_several_nla_solvers.sedml"));
    auto document = libOpenCOR::SedDocument::create(sedmlFile);

    EXPECT_EQ_ISSUES(document, EXPECTED_ISSUES);
}

TEST(CoverageSedTest, legacySedmlFileUnknownNamespace)
{
    auto cellmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model.cellml"));
    auto sedmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model_legacy_unknown_namespace.sedml"));
    auto document = libOpenCOR::SedDocument::create(sedmlFile);
}

TEST(CoverageSedTest, legacySedmlFileUnknownElement)
{
    auto cellmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model.cellml"));
    auto sedmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model_legacy_unknown_element.sedml"));
    auto document = libOpenCOR::SedDocument::create(sedmlFile);
}

TEST(CoverageSedTest, legacySedmlFileUnknownNlaSolver)
{
    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES = {
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: the NLA solver 'UNKNOWN' in simulation 'simulation1' is not recognised. The KINSOL solver will be used instead."},
    };

    auto cellmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model.cellml"));
    auto sedmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model_legacy_unknown_nla_solver.sedml"));
    auto document = libOpenCOR::SedDocument::create(sedmlFile);

    EXPECT_EQ_ISSUES(document, EXPECTED_ISSUES);
}

TEST(CoverageSedTest, legacySedmlFileUnknownPropertyNamespace)
{
    auto cellmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model.cellml"));
    auto sedmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model_legacy_unknown_property_namespace.sedml"));
    auto document = libOpenCOR::SedDocument::create(sedmlFile);
}

TEST(CoverageSedTest, legacySedmlFileUnknownPropertyElement)
{
    auto cellmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model.cellml"));
    auto sedmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model_legacy_unknown_property_element.sedml"));
    auto document = libOpenCOR::SedDocument::create(sedmlFile);
}

TEST(CoverageSedTest, legacySedmlFileUnknownProperty)
{
    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES = {
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: the NLA solver property 'Unknown' is not recognised. It will be ignored."},
    };

    auto cellmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model.cellml"));
    auto sedmlFile = libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model_legacy_unknown_property.sedml"));
    auto document = libOpenCOR::SedDocument::create(sedmlFile);

    EXPECT_EQ_ISSUES(document, EXPECTED_ISSUES);
}

TEST(CoverageSedTest, sedmlFileWithBareFilename)
{
    auto file {libOpenCOR::File::create("cellml_2.sedml")};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(libOpenCOR::textFileContents(libOpenCOR::resourcePath("cellml_2.sedml")).c_str()));
}

TEST(CoverageSedTest, sedmlFileWithInvalidIdsAndChangeNames)
{
    // libSEDML doesn't reject an id that is not a valid SED-ML identifier nor a change with component and/or variable
    // names that are not valid CellML identifiers, so such an id is replaced with the one generated by libOpenCOR and
    // such a change is ignored.

    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES {{
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: the id 'my model' of the model is not a valid SED-ML identifier. The id 'model1' has been used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: the component name 'my component' for the change of type 'changeAttribute' is not a valid CellML identifier. The change has been ignored."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: the variable name '1x' for the change of type 'changeAttribute' is not a valid CellML identifier. The change has been ignored."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: the id 'my simulation' of the simulation is not a valid SED-ML identifier. The id 'simulation1' has been used instead."},
    }};

    auto cellmlFile {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_model.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(R"(<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="my model" language="urn:sedml:language:cellml" source="cellml_2.cellml">
      <listOfChanges>
        <changeAttribute target="/cellml:model/cellml:component[@name='my component']/cellml:variable[@name='x']" newValue="1.23"/>
        <changeAttribute target="/cellml:model/cellml:component[@name='main']/cellml:variable[@name='1x']" newValue="4.56"/>
        <changeAttribute target="/cellml:model/cellml:component[@name='main']/cellml:variable[@name='x']" newValue="7.89"/>
      </listOfChanges>
    </model>
  </listOfModels>
  <listOfSimulations>
    <oneStep id="my simulation" step="1"/>
  </listOfSimulations>
</sedML>
)"));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ_ISSUES(document, EXPECTED_ISSUES);
    EXPECT_EQ(document->models().size(), 1U);
    EXPECT_EQ(document->models()[0]->file(), cellmlFile);
    EXPECT_EQ(document->models()[0]->id(), "model1");
    EXPECT_EQ(document->models()[0]->changeCount(), 1U);
    EXPECT_EQ(document->simulations().size(), 1U);
    EXPECT_EQ(document->simulations()[0]->id(), "simulation1");
}

TEST(CoverageSedTest, sedmlFileWithInvalidIdsAndClashingValidIds)
{
    // An id that is not a valid SED-ML identifier is replaced with the one generated by libOpenCOR, which must not be
    // the id of another model or simulation (e.g., "model1" and "simulation1" below).

    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES {{
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: the id 'my model' of the model is not a valid SED-ML identifier. The id 'model2' has been used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: the id 'my simulation' of the simulation is not a valid SED-ML identifier. The id 'simulation2' has been used instead."},
    }};

    auto cellmlFile {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_model.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(R"(<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="my model" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
    <model id="model1" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
  </listOfModels>
  <listOfSimulations>
    <oneStep id="my simulation" step="1"/>
    <oneStep id="simulation1" step="1"/>
  </listOfSimulations>
</sedML>
)"));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ_ISSUES(document, EXPECTED_ISSUES);
    EXPECT_EQ(document->models().size(), 2U);
    EXPECT_EQ(document->models()[0]->file(), cellmlFile);
    EXPECT_EQ(document->models()[0]->id(), "model2");
    EXPECT_EQ(document->models()[1]->file(), cellmlFile);
    EXPECT_EQ(document->models()[1]->id(), "model1");
    EXPECT_EQ(document->simulations().size(), 2U);
    EXPECT_EQ(document->simulations()[0]->id(), "simulation2");
    EXPECT_EQ(document->simulations()[1]->id(), "simulation1");
}

TEST(CoverageSedTest, sedmlFileWithDuplicateIds)
{
    // An id that is already used is replaced with the one generated by libOpenCOR. This includes a model and a
    // simulation with the same id since all the ids of a SED-ML file share the same namespace.

    static const libOpenCOR::ExpectedIssues EXPECTED_ISSUES {{
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: the id 'my_id' of the model is already used. The id 'model1' has been used instead."},
        {libOpenCOR::Issue::Type::WARNING, "SED-ML file: the id 'my_id' of the simulation is already used. The id 'simulation1' has been used instead."},
    }};

    auto cellmlFile {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("my_model.sedml"), false)};

    file->setContents(libOpenCOR::charArrayToUnsignedChars(R"(<?xml version="1.0" encoding="UTF-8"?>
<sedML xmlns="http://sed-ml.org/sed-ml/level1/version4" level="1" version="4">
  <listOfModels>
    <model id="my_id" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
    <model id="my_id" language="urn:sedml:language:cellml" source="cellml_2.cellml"/>
  </listOfModels>
  <listOfSimulations>
    <oneStep id="my_id" step="1"/>
    <oneStep id="my_simulation" step="1"/>
  </listOfSimulations>
</sedML>
)"));

    auto document {libOpenCOR::SedDocument::create(file)};

    EXPECT_EQ_ISSUES(document, EXPECTED_ISSUES);
    EXPECT_EQ(document->models().size(), 2U);
    EXPECT_EQ(document->models()[0]->id(), "my_id");
    EXPECT_EQ(document->models()[1]->id(), "model1");
    EXPECT_EQ(document->simulations().size(), 2U);
    EXPECT_EQ(document->simulations()[0]->id(), "simulation1");
    EXPECT_EQ(document->simulations()[1]->id(), "my_simulation");

    // The ids of the SED-ML file are only reserved while it is being imported.

    EXPECT_EQ(libOpenCOR::SedOneStep::create(document)->id(), "simulation2");
}
