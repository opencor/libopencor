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

#include "file_p.h"
#include "sedbase_p.h"
#include "sedmlfile_p.h"
#include "sedmodel_p.h"
#include "sedsimulation_p.h"
#include "solvernla_p.h"
#include "solverode_p.h"

#include "cellmlfile.h"
#include "utils.h"

#include "libopencor/filemanager.h"
#include "libopencor/sedanalysis.h"
#include "libopencor/sedchangeattribute.h"
#include "libopencor/seddocument.h"
#include "libopencor/sedmodel.h"
#include "libopencor/sedonestep.h"
#include "libopencor/sedsteadystate.h"
#include "libopencor/sedtask.h"
#include "libopencor/seduniformtimecourse.h"
#include "libopencor/solvercvode.h"
#include "libopencor/solverforwardeuler.h"
#include "libopencor/solverfourthorderrungekutta.h"
#include "libopencor/solverheun.h"
#include "libopencor/solverkinsol.h"
#include "libopencor/solversecondorderrungekutta.h"

#include "libxml/parser.h"
#include "libxml/tree.h"

#include "sedml/SedChangeAttribute.h"
#include "sedml/SedDocument.h"
#include "sedml/SedReader.h"
#include "sedml/SedTask.h"
#include "sedml/SedOneStep.h"
#include "sedml/SedUniformTimeCourse.h"

#include <algorithm>
#include <array>
#include <ranges>
#include <string_view>
#include <vector>

namespace libOpenCOR {

SedmlFile::Impl::Impl(const FilePtr &pFile, libsedml::SedDocument *pDocument)
    : mLocation(fileLocation(pFile->url().empty(), pFile->url().empty() ? pFile->fileName() : pFile->url()))
    , mDocument(pDocument)
    , mContents(expandedXmlEntities(toString(pFile->contents())))
{
    // Have the model sources that are managed CellML files with unresolved references resolve their imports again.
    // Note: setting the contents of a SED-ML file (again) is how a caller asks for its references to be resolved after
    //       having supplied some of them (see File::unresolvedReferences()). The imports of a CellML file are, however,
    //       only resolved when its contents are set, so we need to set them again for its newly supplied imports to be
    //       used.

    auto &fileManager {FileManager::instance()};

    for (const auto &modelSource : modelSources()) {
#ifdef __EMSCRIPTEN__
        auto file {fileManager.fileFromFileNameOrUrl(modelSource)};
#else
        auto file {fileManager.file(modelSource)};
#endif

        if ((file != nullptr) && (file->type() == File::Type::CELLML_FILE) && !file->unresolvedReferences().empty()) {
            file->setContents(file->contents());
        }
    }
}

SedmlFile::Impl::~Impl()
{
    delete mDocument;
}

namespace {

bool isLibopencorElement(xmlNodePtr pNode, const char *pName)
{
    // Determine whether the given node is a libOpenCOR element with the given name.
    // Note: an element may have no namespace (e.g. because of xmlns="").

    return (pNode->type == XML_ELEMENT_NODE)
           && (xmlStrEqual(pNode->name, toConstXmlCharPtr(pName)) != 0)
           && (pNode->ns != nullptr)
           && (xmlStrEqual(pNode->ns->href, toConstXmlCharPtr(LIBOPENCOR_NAMESPACE)) != 0);
}

std::vector<xmlNodePtr> nlaAlgorithmNodes(xmlNodePtr pRootNode, unsigned int pSimulationIndex)
{
    // Return the nlaAlgorithm elements, if any, of the simulation at the given index.
    // Note #1: we cannot rely on the id of a simulation to locate it since that id may be missing or not be unique.
    // Note #2: libSEDML creates a simulation from any of the elements below, whatever their namespace, and ignores any
    //          other element, so we must do the same for our index to match that of libSEDML.

    static const std::array<std::string_view, 6> SIMULATION_NAMES {"analysis", "nonUniformTimeCourse", "oneStep", "specificTimeCourse", "steadyState", "uniformTimeCourse"};

    std::vector<xmlNodePtr> res;
    unsigned int simulationIndex {0};

    for (auto *listNode {pRootNode->children}; listNode != nullptr; listNode = listNode->next) {
        if (xmlStrEqual(listNode->name, toConstXmlCharPtr("listOfSimulations")) == 0) {
            continue;
        }

        for (auto *node {listNode->children}; node != nullptr; node = node->next) {
            if ((node->type != XML_ELEMENT_NODE)
                || (std::ranges::find(SIMULATION_NAMES, std::string_view {reinterpret_cast<const char *>(node->name)}) == SIMULATION_NAMES.end())
                || (simulationIndex++ != pSimulationIndex)) {
                continue;
            }

            for (auto *child {node->children}; child != nullptr; child = child->next) {
                if (isLibopencorElement(child, "nlaAlgorithm")) {
                    res.push_back(child);
                }
            }
        }
    }

    return res;
}

} // namespace

NlaSolverInfo SedmlFile::Impl::nlaSolver(const libsedml::SedSimulation *pSedSimulation, unsigned int pIndex,
                                         bool pHasNlaSolver) const
{
    SolverNlaPtr nlaSolver {nullptr};
    std::vector<std::string> warnings;
    auto *doc {xmlReadMemory(mContents.c_str(), static_cast<int>(mContents.size()), nullptr, nullptr, XML_PARSE_NONET)};
    auto hasLocalNlaAlgorithm {false};
    const auto &sedSimulationId {pSedSimulation->getId()};

    for (auto *child : nlaAlgorithmNodes(xmlDocGetRootElement(doc), pIndex)) {
        if (pHasNlaSolver) {
            std::string warning;

            warning.reserve(sedSimulationId.size() + 108); // NOLINT

            warning += "The NLA solver is already set for the simulation '";
            warning += sedSimulationId;
            warning += "'. The one specified in the nlaAlgorithm element will be ignored.";

            warnings.push_back(warning);

            break;
        }

        if (hasLocalNlaAlgorithm) {
            std::string warning;

            warning.reserve(sedSimulationId.size() + 84); // NOLINT

            warning += "Multiple nlaAlgorithm elements have been found for the simulation '";
            warning += sedSimulationId;
            warning += "'. The first one will be used.";

            warnings.push_back(warning);

            break;
        }

        hasLocalNlaAlgorithm = true;

        auto *kisaoId {xmlGetProp(child, toConstXmlCharPtr("kisaoID"))};
        const std::string kisaoIdValue {(kisaoId != nullptr) ? reinterpret_cast<const char *>(kisaoId) : ""};

        if (kisaoId != nullptr) {
            xmlFree(kisaoId);
        }

        if (kisaoIdValue != "KISAO:0000282") {
            std::string warning;

            warning.reserve(kisaoIdValue.size() + sedSimulationId.size() + 63); // NOLINT

            warning += "The NLA solver '";
            warning += kisaoIdValue;
            warning += "' in simulation '";
            warning += sedSimulationId;
            warning += "' is not recognised. The KINSOL solver will be used instead.";

            warnings.push_back(warning);
        }

        auto *algorithm {new libsedml::SedAlgorithm()};

        for (auto *nlaAlgorithmChild {child->children}; nlaAlgorithmChild != nullptr; nlaAlgorithmChild = nlaAlgorithmChild->next) {
            if (isLibopencorElement(nlaAlgorithmChild, "listOfAlgorithmParameters")) {
                for (auto *algorithmParameterNode {nlaAlgorithmChild->children}; algorithmParameterNode != nullptr;
                     algorithmParameterNode = algorithmParameterNode->next) {
                    if (isLibopencorElement(algorithmParameterNode, "algorithmParameter")) {
                        auto *algorithmParameterKisaoId {xmlGetProp(algorithmParameterNode, toConstXmlCharPtr("kisaoID"))};
                        auto *algorithmParameterValue {xmlGetProp(algorithmParameterNode, toConstXmlCharPtr("value"))};

                        if ((algorithmParameterKisaoId != nullptr) && (algorithmParameterValue != nullptr)) {
                            auto *algorithmParameter {algorithm->createAlgorithmParameter()};

                            algorithmParameter->setKisaoID(reinterpret_cast<const char *>(algorithmParameterKisaoId));
                            algorithmParameter->setValue(reinterpret_cast<const char *>(algorithmParameterValue));
                        }

                        if (algorithmParameterKisaoId != nullptr) {
                            xmlFree(algorithmParameterKisaoId);
                        }

                        if (algorithmParameterValue != nullptr) {
                            xmlFree(algorithmParameterValue);
                        }
                    }
                }
            }
        }

        nlaSolver = SolverKinsol::create();

        nlaSolver->pimpl()->populate(algorithm);

        delete algorithm;
    }

    xmlFreeDoc(doc);

    return {nlaSolver, warnings};
}

NlaSolverInfo SedmlFile::Impl::legacyNlaSolver(const libsedml::SedSimulation *pSedSimulation, bool pHasNlaSolver) const // NOLINT
{
    SolverNlaPtr nlaSolver {nullptr};
    std::vector<std::string> warnings;
    const auto *annotation {pSedSimulation->getAnnotation()};

    if (annotation != nullptr) {
        auto hasLocalNlaSolver {false};
        const auto &sedSimulationId {pSedSimulation->getId()};

        for (unsigned int i {0}; i < annotation->getNumChildren(); ++i) {
            const auto &nlaSolverNode {annotation->getChild(i)};

            if ((nlaSolverNode.getURI() == OPENCOR_NAMESPACE)
                && (nlaSolverNode.getName() == "nlaSolver")) {
                const auto &nlaSolverName {nlaSolverNode.getAttrValue("name")};

                if (pHasNlaSolver) {
                    std::string warning;

                    warning.reserve(nlaSolverName.size() + sedSimulationId.size() + 80); // NOLINT

                    warning += "The NLA solver '";
                    warning += nlaSolverName;
                    warning += "' is specified in both the algorithm element and in the annotation of the simulation '";
                    warning += sedSimulationId;
                    warning += "'. The one specified in the algorithm element will be used.";

                    warnings.push_back(warning);

                    break;
                }

                if (hasLocalNlaSolver) {
                    std::string warning;

                    warning.reserve(sedSimulationId.size() + 80); // NOLINT

                    warning += "Multiple NLA solvers have been found in the annotation of the simulation '";
                    warning += sedSimulationId;
                    warning += "'. The first one will be used.";

                    warnings.push_back(warning);

                    break;
                }

                hasLocalNlaSolver = true;

                if (nlaSolverName != "KINSOL") {
                    std::string warning;

                    warning.reserve(nlaSolverName.size() + sedSimulationId.size() + 63); // NOLINT

                    warning += "The NLA solver '";
                    warning += nlaSolverName;
                    warning += "' in simulation '";
                    warning += sedSimulationId;
                    warning += "' is not recognised. The KINSOL solver will be used instead.";

                    warnings.push_back(warning);
                }

                auto *algorithm {new libsedml::SedAlgorithm()};

                for (unsigned int j {0}; j < nlaSolverNode.getNumChildren(); ++j) {
                    const auto &nlaSolverPropertyNode {nlaSolverNode.getChild(j)};

                    // Convert the properties to a pointer to libsedml::SedAlgorithm so that we can then call
                    // SolverKinsol::Impl::populate() on it.

                    if ((nlaSolverPropertyNode.getURI() == OPENCOR_NAMESPACE)
                        && (nlaSolverPropertyNode.getName() == "solverProperty")) {
                        const auto &id {nlaSolverPropertyNode.getAttrValue("id")};
                        const auto &value {nlaSolverPropertyNode.getAttrValue("value")};
                        std::string algorithmParameterKisaoId;
                        std::string algorithmParameterValue;

                        if ((id == "MaximumNumberOfIterations")) {
                            algorithmParameterKisaoId = "KISAO:0000486";
                            algorithmParameterValue = value;
                        } else if (id == "LinearSolver") {
                            algorithmParameterKisaoId = "KISAO:0000477";
                            algorithmParameterValue = value;
                        } else if (id == "UpperHalfBandwidth") {
                            algorithmParameterKisaoId = "KISAO:0000479";
                            algorithmParameterValue = value;
                        } else if (id == "LowerHalfBandwidth") {
                            algorithmParameterKisaoId = "KISAO:0000480";
                            algorithmParameterValue = value;
                        } else {
                            std::string warning;

                            warning.reserve(id.size() + 63); // NOLINT

                            warning += "The NLA solver property '";
                            warning += id;
                            warning += "' is not recognised. It will be ignored.";

                            warnings.push_back(warning);
                        }

                        if (!algorithmParameterKisaoId.empty()) {
                            auto *algorithmParameter {algorithm->createAlgorithmParameter()};

                            algorithmParameter->setKisaoID(algorithmParameterKisaoId);
                            algorithmParameter->setValue(algorithmParameterValue);
                        }
                    } else {
                        std::string warning;

                        warning.reserve(nlaSolverPropertyNode.getName().size() + 63); // NOLINT

                        warning += "Only NLA solver properties with name 'solverProperty' are currently supported. The element '";
                        warning += nlaSolverPropertyNode.getName();
                        warning += "' will be ignored.";

                        warnings.push_back(warning);
                    }
                }

                nlaSolver = SolverKinsol::create();

                nlaSolver->pimpl()->populate(algorithm);

                delete algorithm;
            }
        }
    }

    return {nlaSolver, warnings};
}

void SedmlFile::Impl::populateDocument(const SedDocumentPtr &pDocument, Logger::Impl &pLogger) const
{
    // Populate the models.
    // Note: we add our issues to the given logger rather than to ourselves since several documents may be populated at
    //       the same time (from different threads), in which case they would get each other's issues.

    auto &fileManager {FileManager::instance()};

    for (unsigned int i {0}; i < mDocument->getNumModels(); ++i) {
        auto *sedModel {mDocument->getModel(i)};
        auto source {sedModel->getSource()};

        // Note: a model source is a URI reference that is relative to the SED-ML file (see resolveUriReference()). A
        //       model source with a scheme other than "http", "https", or "file" (e.g.
        //       "urn:miriam:biomodels.db:BIOMD0000000012") cannot be retrieved, so we ignore it.

        auto resolvedSource {resolveUriReference(mLocation, source)};

        if (!resolvedSource.has_value()) {
            std::string warning;

            warning.reserve(source.size() + 64); // NOLINT

            warning += "The model '";
            warning += source;
            warning += "' has an unsupported scheme. It has been ignored.";

            pLogger.addWarning(warning);

            continue;
        }

        const auto &modelSource {*resolvedSource};

#ifdef __EMSCRIPTEN__
        const auto &file {fileManager.fileFromFileNameOrUrl(modelSource)};
#else
        const auto &file {fileManager.file(modelSource)};
#endif
        SedModelPtr model;

        if (file != nullptr) {
            model = SedModel::create(pDocument, file);
        } else {
            std::string warning;

            warning.reserve(source.size() + 80); // NOLINT

            warning += "The model '";
            warning += source;
            warning += "' could not be found in the file manager. It has been automatically added to it.";

            pLogger.addWarning(warning);

            model = SedModel::create(pDocument, File::create(modelSource));
        }

        setId(model, sedModel->getId(), "model", pLogger);
        setSedmlObject(model, sedModel);

        for (unsigned int j {0}; j < sedModel->getNumChanges(); ++j) {
            auto *change {sedModel->getChange(j)};

            if (change->isSedChangeAttribute()) {
                static const std::string TARGET_START {"/cellml:model/cellml:component[@name='"};
                static const std::string TARGET_MIDDLE {"']/cellml:variable[@name='"};
                static const std::string TARGET_END {"']"};

                auto *changeAttribute {reinterpret_cast<libsedml::SedChangeAttribute *>(change)};
                auto target {changeAttribute->getTarget()};
                std::string componentName;
                std::string variableName;
                auto newValue {changeAttribute->getNewValue()};

                if (target.starts_with(TARGET_START)) {
                    target.erase(0, TARGET_START.length());

                    auto targetMiddlePos {target.find(TARGET_MIDDLE)};

                    if (targetMiddlePos != std::string::npos) {
                        componentName = target.substr(0, targetMiddlePos);

                        target.erase(0, targetMiddlePos + TARGET_MIDDLE.length());

                        auto targetEndPos {target.find(TARGET_END)};

                        if (targetEndPos != std::string::npos) {
                            variableName = target.substr(0, targetEndPos);
                        }

                        target.erase(0, targetEndPos + TARGET_END.length());

                        if (!target.empty()) {
                            componentName.clear();
                            variableName.clear();
                        }
                    }
                }

                auto canAddChange {true};

                if (componentName.empty() || variableName.empty()) {
                    canAddChange = false;

                    const std::string targetString {changeAttribute->getTarget()};
                    std::string error;

                    error.reserve(targetString.size() + 111); // NOLINT

                    error += "The component and variable names could not be retrieved for the change of type 'changeAttribute' and of target '";
                    error += targetString;
                    error += "'.";

                    pLogger.addError(error);
                } else {
                    // Make sure that the component and variable names are valid CellML identifiers, since the change
                    // couldn't otherwise be applied to a CellML model (and SedChangeAttribute::create() would reject
                    // them).

                    auto checkName {[&canAddChange, &pLogger](const char *pNameType, const std::string &pName) {
                        if (!isCellmlIdentifier(pName)) {
                            canAddChange = false;

                            std::string warning;

                            warning.reserve(pName.size() + 120); // NOLINT

                            warning += "The ";
                            warning += pNameType;
                            warning += " name '";
                            warning += pName;
                            warning += "' for the change of type 'changeAttribute' is not a valid CellML identifier. The change has been ignored.";

                            pLogger.addWarning(warning);
                        }
                    }};

                    checkName("component", componentName);
                    checkName("variable", variableName);
                }

                if (!isDouble(newValue)) {
                    canAddChange = false;

                    std::string error;

                    error.reserve(newValue.size() + 70); // NOLINT

                    error += "The new value '";
                    error += newValue;
                    error += "' for the change of type 'changeAttribute' is not a valid double value.";

                    pLogger.addError(error);
                }

                if (canAddChange) {
                    auto sedChangeAttribute {SedChangeAttribute::create(componentName, variableName,
                                                                        changeAttribute->getNewValue())};

                    setSedmlObject(sedChangeAttribute, changeAttribute);

                    model->addChange(sedChangeAttribute);
                }
            } else {
                const std::string changeElementName {change->getElementName()};
                std::string warning;

                warning.reserve(changeElementName.size() + 92); // NOLINT

                warning += "Only changes of type 'changeAttribute' are currently supported. The change of type '";
                warning += changeElementName;
                warning += "' has been ignored.";

                pLogger.addWarning(warning);
            }
        }

        model->pimpl()->keepTrackOfSedmlChanges();

        pDocument->addModel(model);
    }

    // Populate the simulations.

    for (unsigned int i {0}; i < mDocument->getNumSimulations(); ++i) {
        auto *sedSimulation {mDocument->getSimulation(i)};
        SedSimulationPtr simulation;

        if (sedSimulation->isSedUniformTimeCourse()) {
            auto *sedUniformTimeCourse {reinterpret_cast<libsedml::SedUniformTimeCourse *>(sedSimulation)};
            auto uniformTimeCourse {SedUniformTimeCourse::create(pDocument)};

            uniformTimeCourse->setInitialTime(sedUniformTimeCourse->getInitialTime());
            uniformTimeCourse->setOutputStartTime(sedUniformTimeCourse->getOutputStartTime());
            uniformTimeCourse->setOutputEndTime(sedUniformTimeCourse->getOutputEndTime());
            uniformTimeCourse->setNumberOfSteps(sedUniformTimeCourse->getNumberOfSteps());

            simulation = uniformTimeCourse;
        } else if (sedSimulation->isSedOneStep()) {
            auto *sedOneStep {reinterpret_cast<libsedml::SedOneStep *>(sedSimulation)};
            auto oneStep {SedOneStep::create(pDocument)};

            oneStep->setStep(sedOneStep->getStep());

            simulation = oneStep;
        } else if (sedSimulation->isSedSteadyState()) {
            simulation = SedSteadyState::create(pDocument);
        } else { // SedAnalysis.
            simulation = SedAnalysis::create(pDocument);
        }

        setId(simulation, sedSimulation->getId(), "simulation", pLogger);
        setSedmlObject(simulation, sedSimulation);

        pDocument->addSimulation(simulation);

        // Populate the simulation's algorithm.

        auto *sedAlgorithm {sedSimulation->getAlgorithm()};

        if (sedAlgorithm != nullptr) {
            const auto &kisaoId {sedAlgorithm->getKisaoID()};
            SolverOdePtr odeSolver {nullptr};
            SolverNlaPtr nlaSolver {nullptr};

            if (kisaoId == "KISAO:0000019") {
                odeSolver = SolverCvode::create();
            } else if (kisaoId == "KISAO:0000030") {
                odeSolver = SolverForwardEuler::create();
            } else if (kisaoId == "KISAO:0000032") {
                odeSolver = SolverFourthOrderRungeKutta::create();
            } else if (kisaoId == "KISAO:0000301") {
                odeSolver = SolverHeun::create();
            } else if (kisaoId == "KISAO:0000282") {
                nlaSolver = SolverKinsol::create();
            } else if (kisaoId == "KISAO:0000381") {
                odeSolver = SolverSecondOrderRungeKutta::create();
            } else {
                std::string warning;

                warning.reserve(kisaoId.size() + 63); // NOLINT

                warning += "The solver '";
                warning += kisaoId;
                warning += "' is not recognised. The CVODE solver will be used instead.";

                pLogger.addWarning(warning);

                odeSolver = SolverCvode::create();
            }

            if (odeSolver != nullptr) {
                odeSolver->pimpl()->populate(sedAlgorithm);

                pLogger.addIssues(odeSolver, odeSolver->name());

                simulation->setOdeSolver(odeSolver);
            }

            if (nlaSolver != nullptr) {
                nlaSolver->pimpl()->populate(sedAlgorithm);

                pLogger.addIssues(nlaSolver, nlaSolver->name());

                simulation->setNlaSolver(nlaSolver);
            }

            simulation->pimpl()->keepTrackOfSedmlAlgorithm();
        }

        // Populate the NLA solver, if any, using our new approach (i.e. using libOpenCOR's nlaAlgorithm element) and
        // then using our legacy approach (i.e. using a SED-ML annotation).
        // Note: an nlaAlgorithm element is used even if there is no algorithm element while a legacy NLA solver is only
        //       used if there is one.

        auto applyNlaSolverInfo {[&simulation, &pLogger](const auto &pNlaSolverInfo) {
            for (const auto &nlaSolverWarning : pNlaSolverInfo.warnings) {
                pLogger.addWarning(nlaSolverWarning);
            }

            if (pNlaSolverInfo.nlaSolver != nullptr) {
                pLogger.addIssues(pNlaSolverInfo.nlaSolver, pNlaSolverInfo.nlaSolver->name());

                simulation->setNlaSolver(pNlaSolverInfo.nlaSolver);
            }
        }};

        applyNlaSolverInfo(Impl::nlaSolver(sedSimulation, i, simulation->nlaSolver() != nullptr));

        if (sedAlgorithm != nullptr) {
            auto legacyNlaSolverInfo {legacyNlaSolver(sedSimulation, simulation->nlaSolver() != nullptr)};

            applyNlaSolverInfo(legacyNlaSolverInfo);

            if (legacyNlaSolverInfo.nlaSolver != nullptr) {
                simulation->pimpl()->keepTrackOfSedmlLegacyNlaSolver();
            }
        }
    }
}

void SedmlFile::Impl::populateTasks(const SedDocumentPtr &pDocument) const
{
    // Populate the tasks.
    //---GRY--- FOR NOW, WE ONLY CREATE A TASK IF WE HAVE ONE MODEL AND ONE SIMULATION.
    // Note: the model may have been ignored (e.g. because its source has an unsupported scheme), in which case we don't
    //       create a task since it would have no model.

#ifdef CODE_COVERAGE_ENABLED
    if ((mDocument->getNumModels() == 1) && pDocument->hasModels()) {
#else
    if ((mDocument->getNumModels() == 1) && (mDocument->getNumSimulations() == 1) && pDocument->hasModels()) {
#endif
        auto task {SedTask::create(pDocument, pDocument->model(0), pDocument->simulation(0))};

        // Link our task to the task of the SED-ML file, if any, that references our model and simulation.
        // Note: our task is not populated from a task of the SED-ML file, so the SED-ML file may have no such task or
        //       several of them, in which case we link our task to the first one.

        if (mDocument->getNumSimulations() >= 1) {
            const auto &modelId {mDocument->getModel(0)->getId()};
            const auto &simulationId {mDocument->getSimulation(0)->getId()};

            for (unsigned int i {0}; i < mDocument->getNumTasks(); ++i) {
                const auto *sedAbstractTask {mDocument->getTask(i)};

                if (sedAbstractTask->isSedTask()) {
                    const auto *sedTask {static_cast<const libsedml::SedTask *>(sedAbstractTask)};

                    if ((sedTask->getModelReference() == modelId) && (sedTask->getSimulationReference() == simulationId)) {
                        setSedmlObject(task, sedTask);

                        break;
                    }
                }
            }
        }

        pDocument->addTask(task);
    }
}

const libsedml::SedDocument *SedmlFile::Impl::document() const
{
    return mDocument;
}

Strings SedmlFile::Impl::ids() const
{
    // Return the ids of all our elements that are valid SED-ML identifiers.

    Strings res;

    for (const auto *element : elements()) {
        if (const auto &id {element->getId()}; isSedmlId(id)) {
            res.push_back(id);
        }
    }

    return res;
}

std::vector<const libsedml::SedBase *> SedmlFile::Impl::elements() const
{
    // Return all the elements of our libSEDML document.

    std::vector<const libsedml::SedBase *> res;
    std::unique_ptr<List> elements {mDocument->getAllElements()};

    res.reserve(elements->getSize());

    for (unsigned int i {0}; i < elements->getSize(); ++i) {
        res.push_back(static_cast<const libsedml::SedBase *>(elements->get(i)));
    }

    return res;
}

Strings SedmlFile::Impl::modelSources() const
{
    // Return the file name or URL of the model sources, except those with an unsupported scheme since they cannot be
    // retrieved by anyone.
    // Note: several models may have the same source, but we only return it once, so that our callers don't retrieve
    //       (e.g. download) and parse it several times.

    Strings res;

    for (unsigned int i {0}; i < mDocument->getNumModels(); ++i) {
        auto resolvedSource {resolveUriReference(mLocation, mDocument->getModel(i)->getSource())};

        if (resolvedSource.has_value()) {
            auto fileNameOrUrl {std::get<1>(retrieveFileInfo(*resolvedSource))};

            if (std::ranges::find(res, fileNameOrUrl) == res.end()) {
                res.push_back(std::move(fileNameOrUrl));
            }
        }
    }

    return res;
}

void SedmlFile::Impl::updateDataDescriptionSources(libsedml::SedDocument *pDocument, const std::string &pBasePath) const
{
    // Update the source of the data descriptions of the given libSEDML document, which is a copy of ours, but only if
    // it doesn't refer to the same file anymore when resolved against the given base path rather than against our
    // location (see updatedUriReference()).
    // Note: a source with an unsupported scheme (e.g. a URN) doesn't depend on a base path, so it is kept as is.

    for (unsigned int i {0}; i < pDocument->getNumDataDescriptions(); ++i) {
        auto *dataDescription {pDocument->getDataDescription(i)};
        const auto source {dataDescription->getSource()};
        auto resolvedSource {resolveUriReference(mLocation, source)};

        if (resolvedSource.has_value()) {
            dataDescription->setSource(updatedUriReference(source, std::get<1>(retrieveFileInfo(*resolvedSource)), pBasePath));
        }
    }
}

Strings SedmlFile::Impl::unresolvedReferences() const
{
    // Return the model sources that cannot be retrieved, as well as the unresolved references of the model sources that
    // are CellML files.
    // Note #1: in the WebAssembly build, a model source can only be retrieved through the file manager, so we just look
    //          it up. Otherwise, we create a file for a model source that is not managed, as populateDocument() would
    //          do, so that its contents get read or downloaded.
    // Note #2: we only consider the references of a model source that is a CellML file, so that we don't end up in an
    //          infinite loop if a model source is, for instance, the SED-ML file itself.

    Strings res;
    auto addReference {[&res](const std::string &pReference) {
        if (std::ranges::find(res, pReference) == res.end()) {
            res.push_back(pReference);
        }
    }};
    auto &fileManager {FileManager::instance()};

    for (const auto &fileNameOrUrl : modelSources()) {
#ifdef __EMSCRIPTEN__
        auto file {fileManager.fileFromFileNameOrUrl(fileNameOrUrl)};

        if ((file == nullptr) || file->contents().empty()) {
#else
        auto file {fileManager.file(fileNameOrUrl)};

        if (file == nullptr) {
            file = File::create(fileNameOrUrl);
        }

        if (file->contents().empty()) {
#endif
            addReference(fileNameOrUrl);

            continue;
        }

        if (file->type() == File::Type::CELLML_FILE) {
            for (const auto &reference : file->unresolvedReferences()) {
                addReference(reference);
            }
        }
    }

    return res;
}

void SedmlFile::Impl::setId(const SedBasePtr &pSedBase, const std::string &pId, const char *pType, Logger::Impl &pLogger)
{
    // Set the id of the given SED-ML object, unless it is not a valid SED-ML identifier (e.g. "my model") or it is
    // already used by another SED-ML object (e.g. two models with the same id), in which case the object keeps the id
    // that it was given when it was created (e.g. "model1").
    // Note: libSEDML doesn't reject an id that is not a valid SED-ML identifier or that is already used when it loads a
    //       SED-ML file.

    if (!pSedBase->setId(pId)) {
        std::string warning;

        warning.reserve(pId.size() + pSedBase->id().size() + 100); // NOLINT

        warning += "The id '";
        warning += pId;
        warning += "' of the ";
        warning += pType;
        warning += isSedmlId(pId) ? " is already used" : " is not a valid SED-ML identifier";
        warning += ". The id '";
        warning += pSedBase->id();
        warning += "' has been used instead.";

        pLogger.addWarning(warning);
    }
}

void SedmlFile::Impl::setSedmlObject(const SedBasePtr &pSedBase, const libsedml::SedBase *pSedmlObject)
{
    auto *sedBaseImpl {pSedBase->pimpl()};

    sedBaseImpl->mSedmlObject = pSedmlObject;
    sedBaseImpl->mSedmlId = sedBaseImpl->mId;
}

SedmlFile::SedmlFile(const FilePtr &pFile, libsedml::SedDocument *pDocument)
    : Logger(std::make_unique<Impl>(pFile, pDocument))
{
#ifdef CODE_COVERAGE_ENABLED
    (void)static_cast<const SedmlFile *>(this)->pimpl();
#endif
}

SedmlFile::~SedmlFile() = default;

SedmlFile::Impl *SedmlFile::pimpl()
{
    return static_cast<Impl *>(Logger::mPimpl.get());
}

const SedmlFile::Impl *SedmlFile::pimpl() const
{
    return static_cast<const Impl *>(Logger::mPimpl.get());
}

SedmlFilePtr SedmlFile::create(const FilePtr &pFile)
{
    static const SedmlFilePtr NO_SEDML_FILE_PTR;

    // Check whether the file is a SED-ML file and if so then return its SedmlFile object.

    if (pFile->pimpl()->type() == File::Type::SEDML_FILE) {
        return pFile->pimpl()->mSedmlFile;
    }

    // Check whether the type of the file is already known and if so then return since there is no need to parse the
    // file contents again.

    if (pFile->pimpl()->mTypeChecked) {
        return NO_SEDML_FILE_PTR;
    }

    // Try to retrieve a SED-ML document.

    auto *document {libsedml::readSedMLFromString(expandedXmlEntities(toString(pFile->contents())).c_str())};

    // A non-SED-ML file results in our SED-ML document having at least one error. That error may be the result of a
    // malformed XML file (e.g. an HTML file is an XML-like file but not actually an XML file or an OMEX file which is
    // just not an XML file) or a valid XML file but not a SED-ML file (e.g. a CellML file is an XML file but not a
    // SED-ML file). So, we use these facts to determine whether our current SED-ML document is indeed a SED-ML file.

    if ((document->getNumErrors() == 0)
        || ((document->getError(0)->getErrorId() > libsbml::XMLErrorCodesUpperBound)
            && (document->getError(0)->getErrorId() != libsedml::SedNotSchemaConformant))) {
        return SedmlFilePtr {new SedmlFile {pFile, document}};
    }

    delete document;

    return NO_SEDML_FILE_PTR;
}

const libsedml::SedDocument *SedmlFile::document() const
{
    return pimpl()->document();
}

void SedmlFile::populateDocument(const SedDocumentPtr &pDocument, Logger::Impl &pLogger)
{
    pimpl()->populateDocument(pDocument, pLogger);
}

void SedmlFile::populateTasks(const SedDocumentPtr &pDocument)
{
    pimpl()->populateTasks(pDocument);
}

Strings SedmlFile::ids() const
{
    return pimpl()->ids();
}

std::vector<const libsedml::SedBase *> SedmlFile::elements() const
{
    return pimpl()->elements();
}

Strings SedmlFile::unresolvedReferences() const
{
    return pimpl()->unresolvedReferences();
}

void SedmlFile::updateDataDescriptionSources(libsedml::SedDocument *pDocument, const std::string &pBasePath) const
{
    pimpl()->updateDataDescriptionSources(pDocument, pBasePath);
}

} // namespace libOpenCOR
