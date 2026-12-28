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
#include "sedinstance_p.h"
#include "sedmodel_p.h"
#include "sedsimulation_p.h"
#include "sedtask_p.h"

#include "utils.h"

#include "sbml/xml/XMLOutputStream.h"

#include "sedml/SedTypes.h"
#include "sedml/SedWriter.h"

#include <algorithm>
#include <format>
#include <memory>
#include <sstream>
#include <tuple>
#include <unordered_map>
#include <vector>

namespace libOpenCOR {

bool SedDocument::Impl::isSedmlFileId(const std::string &pId, const SedBase::Impl *pSedBase) const
{
    // Determine whether the given id is used in our SED-ML file, if any, by something other than the given object, and
    // would therefore still be used once we are serialised (see serialiseSedmlFile()), i.e. whether it is the id of an
    // element that we don't model or the id of a libSEDML object to which one of our objects is linked and which id
    // differs from that of our object (e.g. because it is a duplicate), but gets serialised as is since the id of our
    // object hasn't changed.

    if (mUnmodelledIds.contains(pId)) {
        return true;
    }

    auto isUsedBy {[&pId, pSedBase](const auto &pObjects) {
        return std::ranges::any_of(pObjects, [&pId, pSedBase](const auto &pObject) {
            const auto *impl {pObject->pimpl()};

            return (impl != pSedBase) && (impl->mSedmlObject != nullptr) && (impl->mId == impl->mSedmlId)
                   && (impl->mSedmlObject->getId() == pId);
        });
    }};

    return isUsedBy(mModels) || isUsedBy(mSimulations) || isUsedBy(mTasks);
}

std::string SedDocument::Impl::uniqueId(const std::string &pPrefix)
{
    // Return an id that is neither used by an object of this document nor in our SED-ML file, if any, nor the id of an
    // element of the SED-ML file that is being imported, if any (see initialiseFromSedmlFile()).

    size_t counter {0};
    auto res {pPrefix + std::format("{}", ++counter)};

    while (mIds.contains(res) || mImportedIds.contains(res) || isSedmlFileId(res)) {
        res = pPrefix + std::format("{}", ++counter);
    }

    mIds.insert(res);

    return res;
}

bool SedDocument::Impl::reserveId(SedBase::Impl *pSedBase)
{
    // Make sure that the given object was created for this document and that its id is reserved, which may not be the
    // case if the object was removed from this document, in which case another object may have been given its id since.

    auto document {pSedBase->mDocument.lock()};

    if ((document == nullptr) || (document->pimpl() != this)) {
        return false;
    }

    if (!pSedBase->mHasReservedId) {
        if (mIds.contains(pSedBase->mId)) {
            return false;
        }

        mIds.insert(pSedBase->mId);

        pSedBase->mHasReservedId = true;
    }

    return true;
}

void SedDocument::Impl::releaseId(SedBase::Impl *pSedBase)
{
    mIds.erase(pSedBase->mId);

    pSedBase->mHasReservedId = false;
}

void SedDocument::Impl::initialise(const SedDocumentPtr &pOwner, const FilePtr &pFile)
{
    // Make sure that we were given a file.

    if (pFile == nullptr) {
        return;
    }

    // Make sure that the given file is supported.
    // Note: we would normally have a switch statement, but then code coverage doesn't cover the lines where we check
    //       for __EMSCRIPTEN__. Could it be an issue with llvm-cov not properly handling C++ directives within a switch
    //       statement?

    auto fileType {pFile->type()};

    if (fileType == File::Type::CELLML_FILE) {
        initialiseFromCellmlFile(pOwner, pFile);
    } else if (fileType == File::Type::SEDML_FILE) {
        initialiseFromSedmlFile(pOwner, pFile);
    } else if (fileType == File::Type::OMEX_FILE) {
        initialiseFromOmexFile(pOwner, pFile);
#ifndef __EMSCRIPTEN__
    } else if (fileType == File::Type::IRRETRIEVABLE_FILE) {
        addError("A simulation experiment description cannot be created using an irretrievable file.");
#endif
    } else { // File::Type::UNKNOWN_FILE.
        addError("A simulation experiment description cannot be created using an unknown file.");
    }
}

void SedDocument::Impl::initialiseFromCellmlFile(const SedDocumentPtr &pOwner, const FilePtr &pFile)
{
    pFile->pimpl()->mCellmlFile->populateDocument(pOwner);
}

void SedDocument::Impl::initialiseFromSedmlFile(const SedDocumentPtr &pOwner, const FilePtr &pFile)
{
    auto sedmlFile {pFile->pimpl()->mSedmlFile};

    // Keep track of the ids of all the elements of the SED-ML file, so that a model or simulation which id is missing,
    // not a valid SED-ML identifier, or already used doesn't get given the id of another element (e.g. a data generator
    // which id is "model1"). Those ids can, however, still be given to the models and simulations of the SED-ML file
    // (see SedBase::Impl::setId()).

    for (const auto &id : sedmlFile->ids()) {
        mImportedIds.insert(id);
    }

    Logger::Impl logger;

    sedmlFile->populateDocument(pOwner, logger);

    // Populate our task, but only once we don't keep track of those ids anymore since our task may be given the id of
    // the task to which it is linked (e.g. "task1"). If it is given the id of another element, then it gets given
    // another one (see keepTrackOfUnmodelledIds()).

    mImportedIds.clear();

    sedmlFile->populateTasks(pOwner);

    // Keep track of the SED-ML file, so that we can later serialise its libSEDML document with our changes rather than
    // lose everything that we don't model (e.g. data generators, outputs, notes, and annotations).
    // Note: we keep track of the SED-ML file itself rather than of its file since the SED-ML file of a file gets
    //       replaced when the contents of that file are set again, in which case its libSEDML document would no longer
    //       be the one that was used to populate this document.

    mSedmlFile = sedmlFile;

    keepTrackOfUnmodelledIds();
    keepTrackOfSedmlObjects();

    addIssues(logger, "SED-ML file");
}

void SedDocument::Impl::keepTrackOfUnmodelledIds()
{
    // Keep track of the ids of the elements of our SED-ML file that we don't model, i.e. those to which none of our
    // models, simulations, and tasks is linked.

    std::unordered_set<const libsedml::SedBase *> modelledElements;
    auto addModelledElements {[&modelledElements](const auto &pObjects) {
        for (const auto &object : pObjects) {
            modelledElements.insert(object->pimpl()->mSedmlObject);
        }
    }};

    addModelledElements(mModels);
    addModelledElements(mSimulations);
    addModelledElements(mTasks);

    for (const auto *element : mSedmlFile->elements()) {
        if (!modelledElements.contains(element)) {
            mUnmodelledIds.insert(element->getId());
        }
    }

    // Our task is not populated from a task of our SED-ML file (see SedmlFile::Impl::populateTasks()), so make sure
    // that the id that we gave it is not that of an element that we don't model (e.g. a repeated task).

    for (const auto &task : mTasks) {
        auto *taskImpl {task->pimpl()};

        if (mUnmodelledIds.contains(taskImpl->mId)) {
            releaseId(taskImpl);

            taskImpl->mId = uniqueId("task");
            taskImpl->mHasReservedId = true;
        }
    }
}

void SedDocument::Impl::keepTrackOfSedmlObjects()
{
    // Keep track of our models, simulations, and tasks, as well as of the id, model, and simulation of our tasks, so
    // that we can later tell what has changed since we were populated from our SED-ML file.
    // Note: our task may not be linked to a libSEDML task (see SedmlFile::Impl::populateTasks()), in which case its id
    //       wouldn't otherwise be kept track of.

    mSedmlModels = mModels;
    mSedmlSimulations = mSimulations;
    mSedmlTasks = mTasks;

    for (const auto &task : mTasks) {
        auto *taskImpl {static_cast<SedTask::Impl *>(task->pimpl())};

        taskImpl->mSedmlId = taskImpl->mId;
        taskImpl->mSedmlModel = taskImpl->mModel;
        taskImpl->mSedmlSimulation = taskImpl->mSimulation;
    }
}

void SedDocument::Impl::initialiseFromOmexFile(const SedDocumentPtr &pOwner, const FilePtr &pFile)
{
    const auto &omexFile {pFile->pimpl()->mOmexFile};
    auto masterFile {omexFile->masterFile()};

    mOmexFile = pFile;

    if (masterFile == nullptr) {
        if (omexFile->sedmlFileCount() > 1) {
            addError("A simulation experiment description cannot be created using an OMEX file with no master file and several SED-ML files.");
        } else if (omexFile->cellmlFileCount() > 1) {
            addError("A simulation experiment description cannot be created using an OMEX file with no master file, no SED-ML file, and several CellML files.");
        } else {
            addError("A simulation experiment description cannot be created using an OMEX file with no master file.");
        }
    } else {
        mDefaultBasePath = pathToString(stringToPath(masterFile->path()).parent_path());
        mOmexLocation = omexFile->location();

        auto masterFileType {masterFile->type()};

        if (masterFileType == File::Type::CELLML_FILE) {
            mMasterFileName = masterFile->fileName();

            initialiseFromCellmlFile(pOwner, masterFile);
        } else if (masterFileType == File::Type::SEDML_FILE) {
            mMasterFileName = masterFile->fileName();

            initialiseFromSedmlFile(pOwner, masterFile);
        } else {
            addError("A simulation experiment description cannot be created using an OMEX file with an unknown master file (only CellML and SED-ML master files are supported).");
        }
    }
}

void SedDocument::Impl::serialise(xmlNodePtr pNode) const
{
    xmlNewProp(pNode, toConstXmlCharPtr("xmlns"), toConstXmlCharPtr(mXmlns));
    xmlNewProp(pNode, toConstXmlCharPtr("level"), toConstXmlCharPtr(std::format("{}", mLevel)));
    xmlNewProp(pNode, toConstXmlCharPtr("version"), toConstXmlCharPtr(std::format("{}", mVersion)));
}

namespace {

template<typename TSedmlClass>
void renameSedmlReference(libsedml::SedBase *pSedmlObject, const std::string &(TSedmlClass::*pReference)() const,
                          int (TSedmlClass::*pSetReference)(const std::string &), const std::string &pOldReference,
                          const std::string &pNewReference)
{
    // Rename the given reference of the given libSEDML object, if that object is of the given libSEDML class and if its
    // reference is the given old one.

    auto *sedmlObject {dynamic_cast<TSedmlClass *>(pSedmlObject)};

    if ((sedmlObject != nullptr) && ((sedmlObject->*pReference)() == pOldReference)) {
        (sedmlObject->*pSetReference)(pNewReference);
    }
}

void renameSedmlModelReferences(libsedml::SedBase *pSedmlObject, const std::string &pOldId, const std::string &pNewId)
{
    // Rename the references to a model in the given libSEDML object, including the source of a model that is derived
    // from another model (e.g. "#model").

    renameSedmlReference(pSedmlObject, &libsedml::SedAdjustableParameter::getModelReference,
                         &libsedml::SedAdjustableParameter::setModelReference, pOldId, pNewId);
    renameSedmlReference(pSedmlObject, &libsedml::SedModel::getSource,
                         &libsedml::SedModel::setSource, "#" + pOldId, "#" + pNewId);
    renameSedmlReference(pSedmlObject, &libsedml::SedSetValue::getModelReference,
                         &libsedml::SedSetValue::setModelReference, pOldId, pNewId);
    renameSedmlReference(pSedmlObject, &libsedml::SedTask::getModelReference,
                         &libsedml::SedTask::setModelReference, pOldId, pNewId);
    renameSedmlReference(pSedmlObject, &libsedml::SedVariable::getModelReference,
                         &libsedml::SedVariable::setModelReference, pOldId, pNewId);
}

void renameSedmlSimulationReferences(libsedml::SedBase *pSedmlObject, const std::string &pOldId,
                                     const std::string &pNewId)
{
    // Rename the references to a simulation in the given libSEDML object.

    renameSedmlReference(pSedmlObject, &libsedml::SedTask::getSimulationReference,
                         &libsedml::SedTask::setSimulationReference, pOldId, pNewId);
}

void renameSedmlTaskReferences(libsedml::SedBase *pSedmlObject, const std::string &pOldId, const std::string &pNewId)
{
    // Rename the references to a task in the given libSEDML object.

    renameSedmlReference(pSedmlObject, &libsedml::SedAppliedDimension::getTarget,
                         &libsedml::SedAppliedDimension::setTarget, pOldId, pNewId);
    renameSedmlReference(pSedmlObject, &libsedml::SedParameterEstimationReport::getTaskReference,
                         &libsedml::SedParameterEstimationReport::setTaskReference, pOldId, pNewId);
    renameSedmlReference(pSedmlObject, &libsedml::SedParameterEstimationResultPlot::getTaskReference,
                         &libsedml::SedParameterEstimationResultPlot::setTaskReference, pOldId, pNewId);
    renameSedmlReference(pSedmlObject, &libsedml::SedSubTask::getTask,
                         &libsedml::SedSubTask::setTask, pOldId, pNewId);
    renameSedmlReference(pSedmlObject, &libsedml::SedVariable::getTaskReference,
                         &libsedml::SedVariable::setTaskReference, pOldId, pNewId);
    renameSedmlReference(pSedmlObject, &libsedml::SedWaterfallPlot::getTaskReference,
                         &libsedml::SedWaterfallPlot::setTaskReference, pOldId, pNewId);
}

bool isReferencedSedmlObject(libsedml::SedBase *pSedmlObject)
{
    // Determine whether the given libSEDML object is the one to which its id refers, i.e. whether it has an id and is
    // the first object in its libSEDML list to have that id.

    const auto &id {pSedmlObject->getId()};

    if (id.empty()) {
        return false;
    }

    auto *sedmlList {static_cast<libsedml::SedListOf *>(pSedmlObject->getParentSedObject())};
    unsigned int index {0};

    while (sedmlList->get(index)->getId() != id) {
        ++index;
    }

    return sedmlList->get(index) == pSedmlObject;
}

void renameSedmlIds(libsedml::SedDocument *pSedmlDocument,
                    const std::vector<std::tuple<libsedml::SedBase *, std::string>> &pNewIds)
{
    // Rename the given libSEDML models, simulations, and tasks using the given new ids, as well as the references to
    // them.
    // Note #1: we first rename the ids to temporary ids and only then to their new ids, so that swapping the ids of two
    //          objects works as expected.
    // Note #2: an id may be used by several objects even though this is not valid. A reference is to an object of a
    //          given type (e.g. a model) and it is the first object of that type with that id that is referenced, so we
    //          only rename the references of that type, and only if we are renaming that first object. This is why we
    //          don't use libSEDML's renameSIdRefs(), which renames anything that uses that id (e.g. a variable in some
    //          math).

    if (pNewIds.empty()) {
        return;
    }

    std::unique_ptr<List> sedmlObjects {pSedmlDocument->getAllElements()};
    auto renameId {[&sedmlObjects](libsedml::SedBase *pSedmlObject, const std::string &pNewId) {
        const auto oldId {pSedmlObject->getId()};
        const auto isReferenced {isReferencedSedmlObject(pSedmlObject)};

        pSedmlObject->setId(pNewId);

        if (!isReferenced) {
            return;
        }

        auto *renameReferences {(dynamic_cast<libsedml::SedModel *>(pSedmlObject) != nullptr) ?
                                    renameSedmlModelReferences :
                                (dynamic_cast<libsedml::SedSimulation *>(pSedmlObject) != nullptr) ?
                                    renameSedmlSimulationReferences :
                                    renameSedmlTaskReferences};

        for (unsigned int i {0}; i < sedmlObjects->getSize(); ++i) {
            renameReferences(static_cast<libsedml::SedBase *>(sedmlObjects->get(i)), oldId, pNewId);
        }
    }};

    for (size_t i {0}; i < pNewIds.size(); ++i) {
        renameId(std::get<0>(pNewIds[i]), "__libopencor_" + std::to_string(i));
    }

    for (const auto &[sedmlObject, newId] : pNewIds) {
        renameId(sedmlObject, newId);
    }
}

void removeSedmlObject(libsedml::SedListOf *pSedmlList, const libsedml::SedBase *pSedmlObject)
{
    // Remove the given libSEDML object from the given libSEDML list, if it is in it.

    for (unsigned int i {0}; i < pSedmlList->size(); ++i) {
        if (pSedmlList->get(i) == pSedmlObject) {
            delete pSedmlList->remove(i);

            break;
        }
    }
}

const std::string METAID_ATTRIBUTE {"metaid=\""}; // NOLINT
const std::string NAMESPACES_MARKER {"__libopencor_namespaces_"}; // NOLINT

Strings markNamespaces(const std::vector<const libsedml::SedBase *> &pSedmlElements,
                       libsedml::SedDocument *pSedmlDocument)
{
    // Return the (serialised) namespaces that are declared on the given libSEDML elements, and mark the corresponding
    // elements in the given libSEDML document, which must be an unmodified copy of the one that contains the given
    // libSEDML elements, so that those namespaces can be restored once that document has been serialised (see
    // restoredNamespaces()). Indeed, libSEDML only serialises the namespaces that are declared on the root element
    // while others may be needed (e.g. by the target of a variable).
    // Note #1: we mark an element by prefixing its metaid, which any element may have, with a marker that contains the
    //          index of its namespaces.
    // Note #2: those namespaces always have a prefix since libSEDML doesn't support a default namespace being declared
    //          on an element other than the root element, in which case we don't have a SED-ML file.

    Strings res;
    std::unique_ptr<List> sedmlElements {pSedmlDocument->getAllElements()};

    for (size_t i {0}; i < pSedmlElements.size(); ++i) {
        const auto *elementNamespaces {pSedmlElements[i]->getElementNamespaces()};

        if (elementNamespaces == nullptr) {
            continue;
        }

        std::ostringstream serialisedNamespaces;
        libsbml::XMLOutputStream stream {serialisedNamespaces, "UTF-8", false};

        elementNamespaces->write(stream);

        auto *sedmlElement {static_cast<libsedml::SedBase *>(sedmlElements->get(static_cast<unsigned int>(i)))};

        sedmlElement->setMetaId(NAMESPACES_MARKER + std::to_string(res.size()) + "_" + sedmlElement->getMetaId());

        res.push_back(serialisedNamespaces.str());
    }

    return res;
}

std::string restoredNamespaces(const std::string &pSerialisation, const Strings &pNamespaces)
{
    // Return the given serialisation with its markers (see markNamespaces()) replaced with the given namespaces, which
    // we declare straight after the name of an element.
    // Note: the metaid attribute may have a prefix (e.g. sed:metaid="...") and must be removed altogether if the
    //       element didn't originally have one.

    static const auto MARKER {METAID_ATTRIBUTE + NAMESPACES_MARKER};

    std::string res;
    size_t pos {0};

    for (auto markerPos {pSerialisation.find(MARKER)}; markerPos != std::string::npos; markerPos = pSerialisation.find(MARKER, pos)) {
        auto indexPos {markerPos + MARKER.size()};
        auto metaIdPos {pSerialisation.find('_', indexPos) + 1};
        auto elementNameEndPos {pSerialisation.find(' ', pSerialisation.rfind('<', markerPos))};

        res.append(pSerialisation, pos, elementNameEndPos - pos);
        res += pNamespaces[std::stoul(pSerialisation.substr(indexPos, metaIdPos - indexPos - 1))];

        if (pSerialisation[metaIdPos] == '"') {
            res.append(pSerialisation, elementNameEndPos, pSerialisation.rfind(' ', markerPos) - elementNameEndPos);

            pos = metaIdPos + 1;
        } else {
            res.append(pSerialisation, elementNameEndPos, markerPos + METAID_ATTRIBUTE.size() - elementNameEndPos);

            pos = metaIdPos;
        }
    }

    res.append(pSerialisation, pos);

    return res;
}

} // namespace

std::string SedDocument::Impl::serialiseSedmlFile(const std::string &pBasePath, const std::string &pOmexLocation) const
{
    // Serialise a copy of the libSEDML document of our SED-ML file, updated with our models, simulations, and tasks, so
    // that we don't lose anything that we don't model (e.g. data generators, outputs, notes, and annotations).
    // Note #1: a model, a simulation, or a task may be linked to a libSEDML object of our SED-ML file (see
    //          SedmlFile::Impl::populateDocument() and SedmlFile::Impl::populateTasks()), which we map to the libSEDML
    //          object of our copy using its index.
    // Note #2: the libSEDML objects that reference a libSEDML object that we remove (e.g. a data generator that
    //          references a task) are kept as is.

    const auto *sedmlDocument {mSedmlFile->document()};
    std::unique_ptr<libsedml::SedDocument> document {sedmlDocument->clone()};
    std::unordered_map<const libsedml::SedBase *, libsedml::SedBase *> sedmlObjectCopies;

    for (unsigned int i {0}; i < sedmlDocument->getNumModels(); ++i) {
        sedmlObjectCopies.emplace(sedmlDocument->getModel(i), document->getModel(i));
    }

    for (unsigned int i {0}; i < sedmlDocument->getNumSimulations(); ++i) {
        sedmlObjectCopies.emplace(sedmlDocument->getSimulation(i), document->getSimulation(i));
    }

    for (unsigned int i {0}; i < sedmlDocument->getNumTasks(); ++i) {
        sedmlObjectCopies.emplace(sedmlDocument->getTask(i), document->getTask(i));
    }

    auto linkedSedmlObject {[&sedmlObjectCopies](const SedBase::Impl *pImpl) -> libsedml::SedBase * {
        auto sedmlObjectCopy {sedmlObjectCopies.find(pImpl->mSedmlObject)};

        return (sedmlObjectCopy != sedmlObjectCopies.end()) ? sedmlObjectCopy->second : nullptr;
    }};

    // Mark the libSEDML objects that have some namespaces declared on them, so that we can restore those namespaces
    // once our copy has been serialised.
    // Note: this must be done before modifying our copy, so that its elements are those of our SED-ML file.

    const auto namespaces {markNamespaces(mSedmlFile->elements(), document.get())};

    // Update the source of the data descriptions, which we don't model, so that they still refer to the same file.

    mSedmlFile->updateDataDescriptionSources(document.get(), pBasePath);

    // Use the "#model" form for the source of a model that is derived from another model using its bare id (e.g.
    // "model"), which is what SED-ML L1V1 to L1V3 use, so that it gets renamed with that id and is otherwise kept as
    // is, rather than being mistaken for a file name. The bare form is restored once our models have been updated.
    // Note: a source that is the id of its own model is a file name since a model cannot be derived from itself.

    std::vector<libsedml::SedModel *> bareDerivedModels;

    for (unsigned int i {0}; i < document->getNumModels(); ++i) {
        auto *sedmlModel {document->getModel(i)};
        const auto source {sedmlModel->getSource()};

        if (isSedmlId(source) && (sedmlModel->getId() != source) && (document->getModel(source) != nullptr)) {
            sedmlModel->setSource("#" + source);

            bareDerivedModels.push_back(sedmlModel);
        }
    }

    // Update the id of the libSEDML objects to which our models, simulations, and tasks are linked, but only if our id
    // has changed since we were linked, so that an id that we couldn't use (e.g. because it is not a valid SED-ML
    // identifier) is otherwise kept as is.
    // Note: this must be done before adding any libSEDML object, so that the references of an added libSEDML object
    //       don't get renamed.

    std::vector<std::tuple<libsedml::SedBase *, std::string>> newIds;
    auto addNewId {[&newIds, &linkedSedmlObject](const SedBase::Impl *pImpl) {
        auto *sedmlObject {linkedSedmlObject(pImpl)};

        if ((sedmlObject != nullptr) && (pImpl->mId != pImpl->mSedmlId)) {
            newIds.emplace_back(sedmlObject, pImpl->mId);
        }
    }};

    for (const auto &model : mModels) {
        addNewId(model->pimpl());
    }

    for (const auto &simulation : mSimulations) {
        addNewId(simulation->pimpl());
    }

    for (const auto &task : mTasks) {
        addNewId(task->pimpl());
    }

    renameSedmlIds(document.get(), newIds);

    // Make sure that the models and simulations that are referenced by the task references that we are about to add or
    // modify have an id that can be used to reference them, i.e. replace an id that is missing or that is not a valid
    // SED-ML identifier with our id, and do the same with the id of the libSEDML objects that would otherwise be
    // mistaken for the first libSEDML object that has that id (see renameSedmlIds()).
    // Note #1: the ids of our objects are both valid and unique.
    // Note #2: a task with which we were populated, but which is not linked to a libSEDML task (i.e. a task that we
    //          created ourselves), is only added if it or our list of models, simulations, or tasks has changed since
    //          then, so that serialising an unchanged document doesn't add a task to it, but that no task is lost when,
    //          for example, adding a simulation and a task to it.

    const auto hasSameObjects {(mModels == mSedmlModels) && (mSimulations == mSedmlSimulations) && (mTasks == mSedmlTasks)};
    auto isUnchangedImplicitTask {[hasSameObjects, &linkedSedmlObject](const SedAbstractTaskPtr &pTask) {
        const auto *taskImpl {static_cast<const SedTask::Impl *>(pTask->pimpl())};

        return hasSameObjects && (linkedSedmlObject(taskImpl) == nullptr)
               && (taskImpl->mId == taskImpl->mSedmlId) && (taskImpl->mModel == taskImpl->mSedmlModel)
               && (taskImpl->mSimulation == taskImpl->mSedmlSimulation);
    }};
    std::vector<std::tuple<libsedml::SedBase *, std::string>> referenceableIds;
    auto addReferenceableIds {[&referenceableIds, &linkedSedmlObject](const auto &pObject, const auto &pSedmlObjects) {
        auto *sedmlObject {(pObject != nullptr) ? linkedSedmlObject(pObject->pimpl()) : nullptr};

        if (sedmlObject == nullptr) {
            return;
        }

        const auto &id {sedmlObject->getId()};

        if (!isSedmlId(id)) {
            referenceableIds.emplace_back(sedmlObject, pObject->pimpl()->mId);

            return;
        }

        for (const auto &object : pSedmlObjects) {
            auto *otherSedmlObject {linkedSedmlObject(object->pimpl())};

            if ((otherSedmlObject->getId() == id) && !isReferencedSedmlObject(otherSedmlObject)) {
                referenceableIds.emplace_back(otherSedmlObject, object->pimpl()->mId);
            }
        }
    }};

    for (const auto &task : mTasks) {
        if (isUnchangedImplicitTask(task)) {
            continue;
        }

        const auto *taskImpl {static_cast<const SedTask::Impl *>(task->pimpl())};
        const auto isNewTask {linkedSedmlObject(taskImpl) == nullptr};

        if (isNewTask || (taskImpl->mModel != taskImpl->mSedmlModel)) {
            addReferenceableIds(taskImpl->mModel, mSedmlModels);
        }

        if (isNewTask || (taskImpl->mSimulation != taskImpl->mSedmlSimulation)) {
            addReferenceableIds(taskImpl->mSimulation, mSedmlSimulations);
        }
    }

    // Do the same for the models and simulations that have a duplicate id if the first libSEDML object that has that id
    // is not going to be the first one anymore, be it because our objects have been reordered or because some of them
    // have been removed, since the existing references to that id would otherwise refer to another object.

    auto addReorderedIds {[&linkedSedmlObject, &addReferenceableIds](const auto &pObjects, const auto &pSedmlObjects) {
        for (const auto &object : pSedmlObjects) {
            auto *sedmlObject {linkedSedmlObject(object->pimpl())};

            if (!isReferencedSedmlObject(sedmlObject)) {
                continue;
            }

            auto firstObject {std::ranges::find_if(pObjects, [&linkedSedmlObject, sedmlObject](const auto &pObject) {
                const auto *otherSedmlObject {linkedSedmlObject(pObject->pimpl())};

                return (otherSedmlObject != nullptr) && (otherSedmlObject->getId() == sedmlObject->getId());
            })};

            if ((firstObject != pObjects.end()) && (*firstObject != object)) {
                addReferenceableIds(object, pSedmlObjects);
            }
        }
    }};

    addReorderedIds(mModels, mSedmlModels);
    addReorderedIds(mSimulations, mSedmlSimulations);

    renameSedmlIds(document.get(), referenceableIds);

    // Update or add the libSEDML models and simulations for our models and simulations, keeping track of the libSEDML
    // object for each of them.

    std::unordered_map<const SedBase::Impl *, libsedml::SedBase *> sedmlObjects;

    for (const auto &model : mModels) {
        auto *modelImpl {model->pimpl()};
        auto *sedmlModel {static_cast<libsedml::SedModel *>(linkedSedmlObject(modelImpl))};

        if (sedmlModel == nullptr) {
            sedmlModel = document->createModel();

            sedmlModel->setId(modelImpl->mId);
            sedmlModel->setLanguage("urn:sedml:language:cellml");
            sedmlModel->setSource(modelImpl->source(pBasePath, pOmexLocation));
        }

        modelImpl->updateSedmlModel(sedmlModel, pBasePath);

        sedmlObjects.emplace(modelImpl, sedmlModel);
    }

    for (auto *bareDerivedModel : bareDerivedModels) {
        bareDerivedModel->setSource(bareDerivedModel->getSource().substr(1));
    }

    std::vector<std::tuple<const libsedml::SedBase *, std::string>> nlaAlgorithms;

    for (const auto &simulation : mSimulations) {
        auto *simulationImpl {simulation->pimpl()};
        auto *sedmlSimulation {static_cast<libsedml::SedSimulation *>(linkedSedmlObject(simulationImpl))};

        if (sedmlSimulation == nullptr) {
            sedmlSimulation = simulationImpl->createSedmlSimulation(document.get());

            sedmlSimulation->setId(simulationImpl->mId);
        }

        simulationImpl->updateSedmlSimulation(sedmlSimulation);

        auto nlaAlgorithm {simulationImpl->sedmlNlaAlgorithm()};

        if (!nlaAlgorithm.empty()) {
            nlaAlgorithms.emplace_back(sedmlSimulation, nlaAlgorithm);
        }

        sedmlObjects.emplace(simulationImpl, sedmlSimulation);
    }

    // Update or add the libSEDML tasks for our tasks.
    // Note #1: all our tasks are SedTask objects since we don't support repeated tasks yet (see
    //          SedRepeatedTask::create()).
    // Note #2: the model or simulation of a task may not be in our document anymore, in which case we reference it
    //          using the id of the libSEDML object to which it is linked, if any, or using its own id, otherwise.

    auto sedmlId {[&sedmlObjects, &linkedSedmlObject](const SedBasePtr &pSedBase) -> std::string {
        const auto *sedBaseImpl {pSedBase->pimpl()};
        auto sedmlObject {sedmlObjects.find(sedBaseImpl)};

        if (sedmlObject != sedmlObjects.end()) {
            return sedmlObject->second->getId();
        }

        const auto *linkedObject {linkedSedmlObject(sedBaseImpl)};

        return (linkedObject != nullptr) ? linkedObject->getId() : sedBaseImpl->mId;
    }};

    for (const auto &abstractTask : mTasks) {
        if (isUnchangedImplicitTask(abstractTask)) {
            continue;
        }

        auto *taskImpl {static_cast<SedTask::Impl *>(abstractTask->pimpl())};
        auto *sedmlTask {static_cast<libsedml::SedTask *>(linkedSedmlObject(taskImpl))};

        if (sedmlTask == nullptr) {
            sedmlTask = document->createTask();

            sedmlTask->setId(taskImpl->mId);
        }

        const auto modelReference {(taskImpl->mModel != nullptr) ? sedmlId(taskImpl->mModel) : std::string {}};
        const auto simulationReference {(taskImpl->mSimulation != nullptr) ? sedmlId(taskImpl->mSimulation) : std::string {}};

        if (sedmlTask->getModelReference() != modelReference) {
            sedmlTask->setModelReference(modelReference);
        }

        if (sedmlTask->getSimulationReference() != simulationReference) {
            sedmlTask->setSimulationReference(simulationReference);
        }

        sedmlObjects.emplace(taskImpl, sedmlTask);
    }

    // Remove the libSEDML models, simulations, and tasks to which our removed models, simulations, and tasks are
    // linked.
    // Note: a model or a simulation with which we were populated is always linked to a libSEDML object, unlike a task,
    //       in which case there is no libSEDML task to remove.

    for (const auto &model : mSedmlModels) {
        if (std::ranges::find(mModels, model) == mModels.end()) {
            removeSedmlObject(document->getListOfModels(), linkedSedmlObject(model->pimpl()));
        }
    }

    for (const auto &simulation : mSedmlSimulations) {
        if (std::ranges::find(mSimulations, simulation) == mSimulations.end()) {
            removeSedmlObject(document->getListOfSimulations(), linkedSedmlObject(simulation->pimpl()));
        }
    }

    for (const auto &task : mSedmlTasks) {
        if (std::ranges::find(mTasks, task) == mTasks.end()) {
            removeSedmlObject(document->getListOfTasks(), linkedSedmlObject(task->pimpl()));
        }
    }

    // Make sure that the libSEDML models, simulations, and tasks are in the same order as our models, simulations, and
    // tasks.
    // Note: one of our tasks may have no libSEDML task (see above).

    auto reorder {[&sedmlObjects](libsedml::SedListOf *pSedmlList, const auto &pObjects) {
        std::vector<libsedml::SedBase *> orderedSedmlObjects;

        for (const auto &object : pObjects) {
            auto sedmlObject {sedmlObjects.find(object->pimpl())};

            if (sedmlObject != sedmlObjects.end()) {
                orderedSedmlObjects.push_back(sedmlObject->second);
            }
        }

        SedBase::Impl::reorderSedmlObjects(pSedmlList, orderedSedmlObjects);
    }};

    reorder(document->getListOfModels(), mModels);
    reorder(document->getListOfSimulations(), mSimulations);
    reorder(document->getListOfTasks(), mTasks);

    // Add the nlaAlgorithm elements, which libSEDML doesn't know about, to the serialised libSEDML document. To do so,
    // we insert a marker (i.e. a temporary simulation) after each simulation that needs an nlaAlgorithm element, so
    // that we can then locate the end tag of that simulation, before removing the marker.
    // Note #1: we cannot rely on the id of a simulation to locate it since that id may be missing, not be unique, or
    //          contain characters that get escaped by libSEDML (e.g. "&").
    // Note #2: we only add an nlaAlgorithm element to a simulation that has both an ODE solver and an NLA solver (an
    //          NLA solver on its own is serialised as the algorithm element), so the ODE solver is serialised as the
    //          algorithm element, which means that the simulation has both a start tag and an end tag (rather than
    //          being an empty element), with its end tag being on its own line.
    // Note #3: a marker has no children, so it is serialised as an empty element, on its own line.
    // Note #4: we locate a marker using only its id attribute since libSEDML serialises a marker with a prefix (e.g.
    //          <sed:steadyState sed:id="..."/>) if the SED-ML namespace is first declared with that prefix.

    static const std::string MARKER_ID_PREFIX {"__libopencor_"};

    auto *sedmlSimulations {document->getListOfSimulations()};

    for (size_t i {0}; i < nlaAlgorithms.size(); ++i) {
        auto marker {std::make_unique<libsedml::SedSteadyState>(document->getLevel(), document->getVersion())};
        unsigned int location {0};

        while (sedmlSimulations->get(location) != std::get<0>(nlaAlgorithms[i])) {
            ++location;
        }

        marker->setId(MARKER_ID_PREFIX + std::to_string(i));

        sedmlSimulations->insertAndOwn(static_cast<int>(location) + 1, marker.release());
    }

    auto res {libsedml::writeSedMLToStdString(document.get())};

    for (size_t i {0}; i < nlaAlgorithms.size(); ++i) {
        auto markerPos {res.find("id=\"" + MARKER_ID_PREFIX + std::to_string(i) + "\"")};
        auto markerLinePos {res.rfind('\n', markerPos) + 1};
        auto endTagLinePos {res.rfind('\n', markerLinePos - 2) + 1};

        res.erase(markerLinePos, res.find('\n', markerPos) + 1 - markerLinePos);
        res.insert(endTagLinePos, std::get<1>(nlaAlgorithms[i]));
    }

    return restoredNamespaces(res, namespaces);
}

std::string SedDocument::Impl::serialise(const std::string &pBasePath, const std::string &pOmexLocation) const
{
    // Serialise the libSEDML document of our SED-ML file, if we have one.

    if (mSedmlFile != nullptr) {
        return serialiseSedmlFile(pBasePath, pOmexLocation);
    }

    // Serialise our SED-ML document.

    auto *doc {xmlNewDoc(toConstXmlCharPtr("1.0"))};
    auto *node {xmlNewNode(nullptr, toConstXmlCharPtr("sedML"))};

    serialise(node);

    xmlDocSetRootElement(doc, node);

    // Add the data descriptions, if any, to our SED-ML document.

    /*---GRY---
    if (!mDataDescriptions.empty()) {
        auto *sedListOfDataDescriptions {xmlNewNode(nullptr, toConstXmlCharPtr("listOfDataDescriptions"))};

        xmlAddChild(node, sedListOfDataDescriptions);

        for (const auto &dataDescription : mDataDescriptions) {
            (void)dataDescription;
        }
    }
    */

    // Add the models, if any, to our SED-ML document.

    if (!mModels.empty()) {
        auto *sedListOfModels {xmlNewNode(nullptr, toConstXmlCharPtr("listOfModels"))};

        xmlAddChild(node, sedListOfModels);

        for (const auto &model : mModels) {
            model->pimpl()->serialiseModel(sedListOfModels, pBasePath, pOmexLocation);
        }
    }

    // Add the simulations, if any, to our SED-ML document.

    if (!mSimulations.empty()) {
        auto *sedListOfSimulations {xmlNewNode(nullptr, toConstXmlCharPtr("listOfSimulations"))};

        for (const auto &simulation : mSimulations) {
            simulation->pimpl()->serialise(sedListOfSimulations);
        }

        xmlAddChild(node, sedListOfSimulations);
    }

    // Add the tasks, if any, to our SED-ML document.

    if (!mTasks.empty()) {
        auto *sedListOfTasks {xmlNewNode(nullptr, toConstXmlCharPtr("listOfTasks"))};

        for (const auto &task : mTasks) {
            task->pimpl()->serialise(sedListOfTasks);
        }

        xmlAddChild(node, sedListOfTasks);
    }

    // Add the data generators, if any, to our SED-ML document.

    /*---GRY---
    if (!mDataGenerators.empty()) {
        auto *sedListOfDataGenerators {xmlNewNode(nullptr, toConstXmlCharPtr("listOfDataGenerators"))};

        for (const auto &dataGenerator : mDataGenerators) {
            dataGenerator->pimpl()->serialise(sedListOfDataGenerators);
        }

        xmlAddChild(node, sedListOfDataGenerators);
    }
    */

    // Add the outputs, if any, to our SED-ML document.

    /*---GRY---
    if (!mOutputs.empty()) {
        auto *sedListOfOutputs {xmlNewNode(nullptr, toConstXmlCharPtr("listOfOutputs"))};

        for (const auto &output : mOutputs) {
            output->pimpl()->serialise(sedListOfOutputs);
        }

        xmlAddChild(node, sedListOfOutputs);
    }
    */

    // Add the styles, if any, to our SED-ML document.

    /*---GRY---
    if (!mStyles.empty()) {
        auto *sedListOfStyles {xmlNewNode(nullptr, toConstXmlCharPtr("listOfStyles"))};

        for (const auto &style : mStyles) {
            style->pimpl()->serialise(sedListOfStyles);
        }

        xmlAddChild(node, sedListOfStyles);
    }
    */

    // Convert our SED-ML document to a string and return it.

    xmlChar *buffer {nullptr};
    int size {0};

    xmlDocDumpFormatMemoryEnc(doc, &buffer, &size, "UTF-8", 1);

    std::stringstream res;

    res << buffer;

    xmlFree(buffer);
    xmlFreeDoc(doc);

    return res.str();
}

bool SedDocument::Impl::hasModels() const
{
    return !mModels.empty();
}

size_t SedDocument::Impl::modelCount() const
{
    return mModels.size();
}

const SedModelPtrs &SedDocument::Impl::models() const
{
    return mModels;
}

const SedModelPtr &SedDocument::Impl::model(size_t pIndex) const
{
    static const SedModelPtr NO_SED_MODEL_PTR;

    if (pIndex >= mModels.size()) {
        return NO_SED_MODEL_PTR;
    }

    return mModels[pIndex];
}

bool SedDocument::Impl::addModel(const SedModelPtr &pModel)
{
    if (pModel == nullptr) {
        return false;
    }

    auto model {std::ranges::find_if(mModels, [&pModel](const auto &pExistingModel) {
        return pExistingModel == pModel;
    })};

    if ((model != mModels.end()) || !reserveId(pModel->pimpl())) {
        return false;
    }

    mModels.push_back(pModel);

    return true;
}

bool SedDocument::Impl::removeModel(const SedModelPtr &pModel)
{
    auto model {std::ranges::find_if(mModels, [&pModel](const auto &pExistingModel) {
        return pExistingModel == pModel;
    })};

    if (model != mModels.end()) {
        releaseId((*model)->pimpl());
        mModels.erase(model);

        return true;
    }

    return false;
}

bool SedDocument::Impl::removeAllModels()
{
    if (!hasModels()) {
        return false;
    }

    while (!mModels.empty()) {
        removeModel(mModels.front());
    }

    return true;
}

bool SedDocument::Impl::hasSimulations() const
{
    return !mSimulations.empty();
}

size_t SedDocument::Impl::simulationCount() const
{
    return mSimulations.size();
}

const SedSimulationPtrs &SedDocument::Impl::simulations() const
{
    return mSimulations;
}

const SedSimulationPtr &SedDocument::Impl::simulation(size_t pIndex) const
{
    static const SedSimulationPtr NO_SED_SIMULATION_PTR;

    if (pIndex >= mSimulations.size()) {
        return NO_SED_SIMULATION_PTR;
    }

    return mSimulations[pIndex];
}

bool SedDocument::Impl::addSimulation(const SedSimulationPtr &pSimulation)
{
    if (pSimulation == nullptr) {
        return false;
    }

    auto simulation {std::ranges::find_if(mSimulations, [&pSimulation](const auto &pExistingSimulation) {
        return pExistingSimulation == pSimulation;
    })};

    if ((simulation != mSimulations.end()) || !reserveId(pSimulation->pimpl())) {
        return false;
    }

    mSimulations.push_back(pSimulation);

    return true;
}

bool SedDocument::Impl::removeSimulation(const SedSimulationPtr &pSimulation)
{
    auto simulation {std::ranges::find_if(mSimulations, [&pSimulation](const auto &pExistingSimulation) {
        return pExistingSimulation == pSimulation;
    })};

    if (simulation != mSimulations.end()) {
        releaseId((*simulation)->pimpl());
        mSimulations.erase(simulation);

        return true;
    }

    return false;
}

bool SedDocument::Impl::removeAllSimulations()
{
    if (!hasSimulations()) {
        return false;
    }

    while (!mSimulations.empty()) {
        removeSimulation(mSimulations.front());
    }

    return true;
}

bool SedDocument::Impl::hasTasks() const
{
    return !mTasks.empty();
}

size_t SedDocument::Impl::taskCount() const
{
    return mTasks.size();
}

const SedAbstractTaskPtrs &SedDocument::Impl::tasks() const
{
    return mTasks;
}

const SedAbstractTaskPtr &SedDocument::Impl::task(size_t pIndex) const
{
    static const SedAbstractTaskPtr NO_SED_ABSTRACT_TASK_PTR;

    if (pIndex >= mTasks.size()) {
        return NO_SED_ABSTRACT_TASK_PTR;
    }

    return mTasks[pIndex];
}

bool SedDocument::Impl::addTask(const SedAbstractTaskPtr &pTask)
{
    if (pTask == nullptr) {
        return false;
    }

    auto task {std::ranges::find_if(mTasks, [&pTask](const auto &pExistingTask) {
        return pExistingTask == pTask;
    })};

    if ((task != mTasks.end()) || !reserveId(pTask->pimpl())) {
        return false;
    }

    mTasks.push_back(pTask);

    return true;
}

bool SedDocument::Impl::removeTask(const SedAbstractTaskPtr &pTask)
{
    auto task {std::ranges::find_if(mTasks, [&pTask](const auto &pExistingTask) {
        return pExistingTask == pTask;
    })};

    if (task != mTasks.end()) {
        releaseId((*task)->pimpl());
        mTasks.erase(task);

        return true;
    }

    return false;
}

bool SedDocument::Impl::removeAllTasks()
{
    if (!hasTasks()) {
        return false;
    }

    while (!mTasks.empty()) {
        removeTask(mTasks.front());
    }

    return true;
}

SedDocument::SedDocument()
    : Logger(std::make_unique<Impl>())
{
}

SedDocument::~SedDocument() = default;

SedDocument::Impl *SedDocument::pimpl()
{
    return static_cast<Impl *>(Logger::mPimpl.get());
}

const SedDocument::Impl *SedDocument::pimpl() const
{
    return static_cast<const Impl *>(Logger::mPimpl.get());
}

SedDocumentPtr SedDocument::create(const FilePtr &pFile)
{
    auto res {SedDocumentPtr {new SedDocument {}}};

    res->pimpl()->initialise(res, pFile);

    return res;
}

#ifdef __EMSCRIPTEN__
SedDocumentPtr SedDocument::defaultCreate()
{
    return create({});
}
#endif

std::string SedDocument::serialise() const
{
    return pimpl()->serialise(pimpl()->mDefaultBasePath, pimpl()->mOmexLocation);
}

std::string SedDocument::serialise(const std::string &pBasePath) const
{
    return pimpl()->serialise(pBasePath);
}

bool SedDocument::hasModels() const
{
    return pimpl()->hasModels();
}

size_t SedDocument::modelCount() const
{
    return pimpl()->modelCount();
}

const SedModelPtrs &SedDocument::models() const
{
    return pimpl()->models();
}

const SedModelPtr &SedDocument::model(size_t pIndex) const
{
    return pimpl()->model(pIndex);
}

bool SedDocument::addModel(const SedModelPtr &pModel)
{
    return pimpl()->addModel(pModel);
}

bool SedDocument::removeModel(const SedModelPtr &pModel)
{
    return pimpl()->removeModel(pModel);
}

bool SedDocument::removeAllModels()
{
    return pimpl()->removeAllModels();
}

bool SedDocument::hasSimulations() const
{
    return pimpl()->hasSimulations();
}

size_t SedDocument::simulationCount() const
{
    return pimpl()->simulationCount();
}

const SedSimulationPtrs &SedDocument::simulations() const
{
    return pimpl()->simulations();
}

const SedSimulationPtr &SedDocument::simulation(size_t pIndex) const
{
    return pimpl()->simulation(pIndex);
}

bool SedDocument::addSimulation(const SedSimulationPtr &pSimulation)
{
    return pimpl()->addSimulation(pSimulation);
}

bool SedDocument::removeSimulation(const SedSimulationPtr &pSimulation)
{
    return pimpl()->removeSimulation(pSimulation);
}

bool SedDocument::removeAllSimulations()
{
    return pimpl()->removeAllSimulations();
}

bool SedDocument::hasTasks() const
{
    return pimpl()->hasTasks();
}

size_t SedDocument::taskCount() const
{
    return pimpl()->taskCount();
}

const SedAbstractTaskPtrs &SedDocument::tasks() const
{
    return pimpl()->tasks();
}

const SedAbstractTaskPtr &SedDocument::task(size_t pIndex) const
{
    return pimpl()->task(pIndex);
}

bool SedDocument::addTask(const SedAbstractTaskPtr &pTask)
{
    return pimpl()->addTask(pTask);
}

bool SedDocument::removeTask(const SedAbstractTaskPtr &pTask)
{
    return pimpl()->removeTask(pTask);
}

bool SedDocument::removeAllTasks()
{
    return pimpl()->removeAllTasks();
}

SedInstancePtr SedDocument::instantiate()
{
    return SedInstance::Impl::create(shared_from_this());
}

} // namespace libOpenCOR
