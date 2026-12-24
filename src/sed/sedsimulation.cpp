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
#include "seddocument_p.h"
#include "sedmodel_p.h"
#include "sedsimulation_p.h"
#include "seduniformtimecourse_p.h"
#include "solvernla_p.h"
#include "solverode_p.h"

#include "sedml/SedAlgorithm.h"
#include "sedml/SedAlgorithmParameter.h"
#include "sedml/SedSimulation.h"

#include "libxml/tree.h"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <tuple>
#include <vector>

namespace libOpenCOR {

static constexpr auto ID_PREFIX {"simulation"};

SedSimulation::Impl::Impl(const SedDocumentPtr &pDocument)
    : SedBase::Impl(pDocument, ID_PREFIX)
{
}

bool SedSimulation::Impl::isValid(const SedModelPtr &pModel, const SedUniformTimeCoursePtr &pUniformTimeCourse)
{
    auto modelType {pModel->pimpl()->mFile->pimpl()->mCellmlFile->type()};
    const auto &modelId {pModel->pimpl()->mId};

    auto addMissingSolverError {[this, &modelId](const char *pSolverType) {
        std::string error;

        error.reserve(mId.size() + modelId.size() + 96); // NOLINT

        error += "Simulation '";
        error += mId;
        error += "' is to be used with model '";
        error += modelId;
        error += "' which requires an ";
        error += pSolverType;
        error += " solver but none is provided.";

        addError(error);
    }};

    // Reset our issues so that they are not reported again should we be validated again.

    removeAllIssues();

    // Make sure that we are a valid uniform time course simulation if our model is an ODE/DAE model.
    //---GRY--- WE DON'T CURRENTLY SUPPORT OTHER TYPES OF SIMULATION FOR ODE/DAE MODELS.

    if ((modelType == libcellml::AnalyserModel::Type::ODE)
        || (modelType == libcellml::AnalyserModel::Type::DAE)) {
        if (pUniformTimeCourse == nullptr) {
            std::string error;

            error.reserve(mId.size() + modelId.size() + 96); // NOLINT

            error += "Simulation '";
            error += mId;
            error += "' is to be used with model '";
            error += modelId;
            error += "' which (currently) requires a uniform time course simulation.";

            addError(error);
        } else {
            for (const auto &error : pUniformTimeCourse->pimpl()->validationErrors(pModel)) {
                addError(error);
            }
        }
    }

    // Make sure that we have the solver(s) required by our model.

    if ((modelType == libcellml::AnalyserModel::Type::ODE) && (mOdeSolver == nullptr)) {
        addMissingSolverError("ODE");
    } else if ((modelType == libcellml::AnalyserModel::Type::NLA) && (mNlaSolver == nullptr)) {
        addMissingSolverError("NLA");
    } else if (modelType == libcellml::AnalyserModel::Type::DAE) {
        if (mOdeSolver == nullptr) {
            addMissingSolverError("ODE");
        }

        if (mNlaSolver == nullptr) {
            addMissingSolverError("NLA");
        }
    }

    return !hasErrors();
}

const SolverOdePtr &SedSimulation::Impl::odeSolver() const
{
    return mOdeSolver;
}

void SedSimulation::Impl::setOdeSolver(const SolverOdePtr &pOdeSolver)
{
    mOdeSolver = pOdeSolver;
}

const SolverNlaPtr &SedSimulation::Impl::nlaSolver() const
{
    return mNlaSolver;
}

void SedSimulation::Impl::setNlaSolver(const SolverNlaPtr &pNlaSolver)
{
    mNlaSolver = pNlaSolver;
}

void SedSimulation::Impl::serialise(xmlNodePtr pNode) const
{
    SedBase::Impl::serialise(pNode);

    if ((mOdeSolver != nullptr) || (mNlaSolver != nullptr)) {
        if (mOdeSolver != nullptr) {
            mOdeSolver->pimpl()->serialise(pNode);
        }

        if (mNlaSolver != nullptr) {
            mNlaSolver->pimpl()->serialise(pNode, mOdeSolver != nullptr);
        }
    }
}

bool SedSimulation::Impl::isDifferent(double pValue, double pSedmlValue)
{
    // Determine whether our value is different from the libSEDML one, considering two NaN values as being the same.
    // Note #1: libSEDML returns NaN for an unset double attribute, which we therefore don't set unless our value
    //          differs.
    // Note #2: std::islessgreater() compares two values exactly, without raising a floating-point exception if one of
    //          them is NaN, in which case it returns false, hence we also check whether only one of them is NaN.

    return std::islessgreater(pValue, pSedmlValue) || (std::isnan(pValue) != std::isnan(pSedmlValue));
}

std::tuple<SolverPtr, StringStringMap> SedSimulation::Impl::algorithmSolver() const
{
    // Return the solver that is to be serialised as our algorithm (i.e. our ODE solver, if any, or our NLA solver,
    // otherwise) and its properties.

    if (mOdeSolver != nullptr) {
        return {mOdeSolver, mOdeSolver->pimpl()->properties()};
    }

    if (mNlaSolver != nullptr) {
        return {mNlaSolver, mNlaSolver->pimpl()->properties()};
    }

    return {};
}

void SedSimulation::Impl::keepTrackOfSedmlAlgorithm()
{
    std::tie(mSedmlAlgorithmSolver, mSedmlAlgorithmProperties) = algorithmSolver();
}

void SedSimulation::Impl::keepTrackOfSedmlLegacyNlaSolver()
{
    mSedmlLegacyNlaSolver = mNlaSolver;
    mSedmlLegacyNlaSolverProperties = mNlaSolver->pimpl()->properties();
}

bool SedSimulation::Impl::hasUnchangedSedmlLegacyNlaSolver() const
{
    return (mSedmlLegacyNlaSolver != nullptr) && (mNlaSolver == mSedmlLegacyNlaSolver)
           && (mNlaSolver->pimpl()->properties() == mSedmlLegacyNlaSolverProperties);
}

std::string SedSimulation::Impl::sedmlNlaAlgorithm() const
{
    // Return our NLA solver as an nlaAlgorithm element, indented as it would be by libSEDML, if we have both an ODE
    // solver and an NLA solver, unless our NLA solver is the unchanged one from our legacy annotation, which libSEDML
    // serialises for us.
    // Note: libSEDML doesn't know about our nlaAlgorithm element, so it doesn't serialise it, hence we need to do it
    //       ourselves (see SedDocument::Impl::serialiseSedmlFile()).

    if ((mOdeSolver == nullptr) || (mNlaSolver == nullptr) || hasUnchangedSedmlLegacyNlaSolver()) {
        return {};
    }

    static constexpr auto INDENT {"      "};

    auto *doc {xmlNewDoc(toConstXmlCharPtr("1.0"))};
    auto *rootNode {xmlNewNode(nullptr, toConstXmlCharPtr("root"))};

    xmlDocSetRootElement(doc, rootNode);

    mNlaSolver->pimpl()->serialise(rootNode, true);

    auto *buffer {xmlBufferCreate()};

    xmlNodeDump(buffer, doc, rootNode->children, 0, 1);

    std::istringstream nlaAlgorithm {reinterpret_cast<const char *>(xmlBufferContent(buffer))};
    std::string res;

    for (std::string line; std::getline(nlaAlgorithm, line);) {
        res += INDENT;
        res += line;
        res += "\n";
    }

    xmlBufferFree(buffer);
    xmlFreeDoc(doc);

    return res;
}

void SedSimulation::Impl::updateSedmlAlgorithm(libsedml::SedSimulation *pSedmlSimulation) const
{
    // Update the algorithm of the given libSEDML simulation, but only if our solver or its properties have changed
    // since we were populated from it, so that the original algorithm is otherwise kept as is.
    // Note #1: this means that an invalid or unrecognised value is kept, unless it gets changed, which is fine since it
    //          will be dealt with in the same way when the SED-ML file is loaded again.
    // Note #2: if our solver has changed, we replace the algorithm, but if only some of its properties have changed, we
    //          update (or add) the corresponding algorithm parameters.
    // Note #3: if some properties of our solver have changed, but the algorithm is not that of our solver (i.e. it was
    //          not recognised and CVODE is used instead), we also replace the algorithm since those properties are not
    //          meant for it.
    // Note #4: libSEDML sets the name of an algorithm or of an algorithm parameter when setting its KiSAO id, but we
    //          unset it to be consistent with SedDocument::Impl::serialise().

    const auto [solver, properties] {algorithmSolver()};

    if (solver == nullptr) {
        if (mSedmlAlgorithmSolver != nullptr) {
            pSedmlSimulation->unsetAlgorithm();
        }

        return;
    }

    std::vector<std::pair<std::string, std::string>> sortedProperties(properties.begin(), properties.end());

    std::ranges::sort(sortedProperties);

    if ((solver != mSedmlAlgorithmSolver)
        || ((properties != mSedmlAlgorithmProperties) && (pSedmlSimulation->getAlgorithm()->getKisaoID() != solver->id()))) {
        auto *sedmlAlgorithm {pSedmlSimulation->createAlgorithm()};

        sedmlAlgorithm->setKisaoID(solver->id());
        sedmlAlgorithm->unsetName();

        for (const auto &[kisaoId, value] : sortedProperties) {
            auto *sedmlAlgorithmParameter {sedmlAlgorithm->createAlgorithmParameter()};

            sedmlAlgorithmParameter->setKisaoID(kisaoId);
            sedmlAlgorithmParameter->unsetName();
            sedmlAlgorithmParameter->setValue(value);
        }

        return;
    }

    auto *sedmlAlgorithm {pSedmlSimulation->getAlgorithm()};

    for (const auto &[kisaoId, value] : sortedProperties) {
        if (mSedmlAlgorithmProperties.at(kisaoId) == value) {
            continue;
        }

        auto hasAlgorithmParameter {false};

        for (unsigned int i {0}; i < sedmlAlgorithm->getNumAlgorithmParameters(); ++i) {
            auto *sedmlAlgorithmParameter {sedmlAlgorithm->getAlgorithmParameter(i)};

            if (sedmlAlgorithmParameter->getKisaoID() == kisaoId) {
                sedmlAlgorithmParameter->setValue(value);

                hasAlgorithmParameter = true;
            }
        }

        if (!hasAlgorithmParameter) {
            auto *sedmlAlgorithmParameter {sedmlAlgorithm->createAlgorithmParameter()};

            sedmlAlgorithmParameter->setKisaoID(kisaoId);
            sedmlAlgorithmParameter->unsetName();
            sedmlAlgorithmParameter->setValue(value);
        }
    }
}

void SedSimulation::Impl::updateSedmlLegacyNlaSolver(libsedml::SedSimulation *pSedmlSimulation) const
{
    // Remove the legacy NLA solver from the annotation of the given libSEDML simulation, if it would otherwise result
    // in the wrong NLA solver being used when the SED-ML file is loaded again, i.e. if:
    //  - our NLA solver was populated from it and has since changed; or
    //  - it was ignored when the SED-ML file was loaded (because the NLA solver was specified elsewhere or because
    //    there was no algorithm), but it wouldn't be anymore since we have an ODE solver, but no NLA solver.
    // Note #1: our NLA solver, if any, gets serialised as an nlaAlgorithm element (see sedmlNlaAlgorithm()) or as the
    //          algorithm (see updateSedmlAlgorithm()).
    // Note #2: an annotation that was already empty is kept as is.

    const auto needsRemoving {(mSedmlLegacyNlaSolver != nullptr) ?
                                  !hasUnchangedSedmlLegacyNlaSolver() :
                                  (mOdeSolver != nullptr) && (mNlaSolver == nullptr)};
    auto *annotation {pSedmlSimulation->getAnnotation()};

    if (!needsRemoving || (annotation == nullptr)) {
        return;
    }

    auto hasRemovedLegacyNlaSolver {false};

    for (auto i {annotation->getNumChildren()}; i-- > 0;) {
        const auto &child {annotation->getChild(i)};

        if ((child.getURI() == OPENCOR_NAMESPACE) && (child.getName() == "nlaSolver")) {
            delete annotation->removeChild(i);

            hasRemovedLegacyNlaSolver = true;
        }
    }

    if (hasRemovedLegacyNlaSolver && (annotation->getNumChildren() == 0)) {
        pSedmlSimulation->unsetAnnotation();
    }
}

void SedSimulation::Impl::updateSedmlSimulation(libsedml::SedSimulation *pSedmlSimulation) const
{
    updateSedmlAlgorithm(pSedmlSimulation);
    updateSedmlLegacyNlaSolver(pSedmlSimulation);
}

SedSimulation::SedSimulation(std::unique_ptr<Impl> pPimpl)
    : SedBase(std::move(pPimpl))
{
}

SedSimulation::Impl *SedSimulation::pimpl()
{
    return static_cast<Impl *>(SedBase::pimpl());
}

const SedSimulation::Impl *SedSimulation::pimpl() const
{
    return static_cast<const Impl *>(SedBase::pimpl());
}

const SolverOdePtr &SedSimulation::odeSolver() const
{
    return pimpl()->odeSolver();
}

void SedSimulation::setOdeSolver(const SolverOdePtr &pOdeSolver)
{
    pimpl()->setOdeSolver(pOdeSolver);
}

const SolverNlaPtr &SedSimulation::nlaSolver() const
{
    return pimpl()->nlaSolver();
}

void SedSimulation::setNlaSolver(const SolverNlaPtr &pNlaSolver)
{
    pimpl()->setNlaSolver(pNlaSolver);
}

} // namespace libOpenCOR
