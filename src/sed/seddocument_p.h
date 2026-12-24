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

#pragma once

#include "sedbase_p.h"

#include "sedmlfile.h"

#include "libopencor/seddocument.h"

#include <mutex>
#include <unordered_set>

namespace libOpenCOR {

class SedDocument::Impl: public Logger::Impl
{
public:
    std::string mXmlns {"http://sed-ml.org/sed-ml/level1/version4"};
    size_t mLevel {1};
    size_t mVersion {4};

    SedmlFilePtr mSedmlFile;

    // Note #1: the OMEX file from which we were created, if any, so that we can be written to it (see
    //          OmexFile::contents()). We keep track of its file rather than of its OmexFile object since the latter gets
    //          replaced when the contents of that file are set again (e.g. after we have been written to it).
    // Note #2: we keep that file alive, so that we can still be written to it if it gets released and then retrieved
    //          again, in which case File::create() returns that same file. There is no circular reference since a file
    //          doesn't keep track of the documents that were created from it.

    FilePtr mOmexFile;

    // Note: the file name of the master file of the OMEX file from which we were created, if any and if it was a CellML
    //       file or a SED-ML file, at the time we were created since that OMEX file may have another master file since
    //       then. We keep track of its file name rather than of the file itself for the same reason as above.

    std::string mMasterFileName;

    // Note: the file name of the new SED-ML file to which we were last written, if any, i.e. if our master file was a
    //       CellML file, so that we get written to that same file once it is in the OMEX file from which we were
    //       created. It is protected by a mutex since we may be written from several threads at the same time.

    std::string mNewSedmlFileName;
    std::mutex mNewSedmlFileNameMutex;

    // Note: the base path to use when we are serialised without one, i.e. the location of the master file of the OMEX
    //       file from which we were created, if any, so that the source of a model in that OMEX file is relative to
    //       that master file.

    std::string mDefaultBasePath;

    // Note: the location of the OMEX file from which we were created, if any, so that the source of a model that is not
    //       located within that OMEX file is absolute when we are serialised without a base path.

    std::string mOmexLocation;

    std::unordered_set<std::string> mIds;
    std::unordered_set<std::string> mImportedIds;

    // Note: the ids of the elements of our SED-ML file, if any, that we don't model (e.g. data generators and outputs),
    //       so that we don't give them to our objects since those elements are kept when we are serialised.

    std::unordered_set<std::string> mUnmodelledIds;

    SedDataDescriptionPtrs mDataDescriptions;
    SedModelPtrs mModels;
    SedSimulationPtrs mSimulations;
    SedAbstractTaskPtrs mTasks;
    SedDataGeneratorPtrs mDataGenerators;
    SedOutputPtrs mOutputs;
    SedStylePtrs mStyles;

    // Note: the models, simulations, and tasks with which we were populated from our SED-ML file, if any, so that we
    //       can tell which of them have been added or removed since then.

    SedModelPtrs mSedmlModels;
    SedSimulationPtrs mSedmlSimulations;
    SedAbstractTaskPtrs mSedmlTasks;

    bool isSedmlFileId(const std::string &pId, const SedBase::Impl *pSedBase = nullptr) const;
    std::string uniqueId(const std::string &pPrefix);
    bool reserveId(SedBase::Impl *pSedBase);
    void releaseId(SedBase::Impl *pSedBase);

    void initialise(const SedDocumentPtr &pOwner, const FilePtr &pFile);
    static void initialiseFromCellmlFile(const SedDocumentPtr &pOwner, const FilePtr &pFile);
    void initialiseFromSedmlFile(const SedDocumentPtr &pOwner, const FilePtr &pFile);
    void initialiseFromOmexFile(const SedDocumentPtr &pOwner, const FilePtr &pFile);

    void serialise(xmlNodePtr pNode) const;

    void keepTrackOfUnmodelledIds();
    void keepTrackOfSedmlObjects();

    std::string serialiseSedmlFile(const std::string &pBasePath, const std::string &pOmexLocation) const;
    std::string serialise(const std::string &pBasePath, const std::string &pOmexLocation = {}) const;

    bool hasModels() const;
    size_t modelCount() const;
    const SedModelPtrs &models() const;
    const SedModelPtr &model(size_t pIndex) const;
    bool addModel(const SedModelPtr &pModel);
    bool removeModel(const SedModelPtr &pModel);
    bool removeAllModels();

    bool hasSimulations() const;
    size_t simulationCount() const;
    const SedSimulationPtrs &simulations() const;
    const SedSimulationPtr &simulation(size_t pIndex) const;
    bool addSimulation(const SedSimulationPtr &pSimulation);
    bool removeSimulation(const SedSimulationPtr &pSimulation);
    bool removeAllSimulations();

    bool hasTasks() const;
    size_t taskCount() const;
    const SedAbstractTaskPtrs &tasks() const;
    const SedAbstractTaskPtr &task(size_t pIndex) const;
    bool addTask(const SedAbstractTaskPtr &pTask);
    bool removeTask(const SedAbstractTaskPtr &pTask);
    bool removeAllTasks();
};

} // namespace libOpenCOR
