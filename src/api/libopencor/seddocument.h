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

#include "libopencor/logger.h"

namespace libOpenCOR {

/**
 * @brief The SedDocument class.
 *
 * The SedDocument class is used to describe a simulation experiment that adheres to the SED-ML specification.
 */

class LIBOPENCOR_EXPORT SedDocument: public Logger
    , public std::enable_shared_from_this<SedDocument>
{
    friend class OmexFile;
    friend class SedAbstractTask;
    friend class SedBase;
    friend class SedInstanceTask;
    friend class SedModel;
    friend class SedSimulation;

public:
    /**
     * Constructors, destructor, and assignment operators.
     */

    ~SedDocument() override; /**< Destructor, @private. */

    SedDocument(const SedDocument &pOther) = delete; /**< No copy constructor allowed, @private. */
    SedDocument(SedDocument &&pOther) noexcept = delete; /**< No move constructor allowed, @private. */

    SedDocument &operator=(const SedDocument &pRhs) = delete; /**< No copy assignment operator allowed, @private. */
    SedDocument &operator=(SedDocument &&pRhs) noexcept = delete; /**< No move assignment operator allowed, @private. */

    /**
     * @brief Create a @ref SedDocument object.
     *
     * Factory method to create a @ref SedDocument object:
     *
     * ```
     * auto document {libOpenCOR::SedDocument::create()};
     * ```
     *
     * If an OMEX file is given, then it is kept alive for as long as the @ref SedDocument object, so that the latter
     * can be written to it (see @ref File::omexContents()).
     *
     * @param pFile The @ref File, if any, used to initialise this @ref SedDocument object.
     *
     * @return A smart pointer to a @ref SedDocument object.
     */

    static SedDocumentPtr create(const FilePtr &pFile = {});

#ifdef __EMSCRIPTEN__
    /**
     * @brief Create a @ref SedDocument object with no file.
     *
     * Factory method to create a @ref SedDocument object with no file, i.e. the same as calling @ref create() with no
     * argument. It is only meant for our JavaScript bindings, which ignore default arguments, so that a document can be
     * created there without passing a file.
     *
     * @return A smart pointer to a @ref SedDocument object.
     */

    static SedDocumentPtr defaultCreate();
#endif

    /**
     * @brief Return the serialised version of this simulation experiment description.
     *
     * Return the @c std::string serialised version of this simulation experiment description. If this simulation
     * experiment description was created from an OMEX file, then the location of its master file is used as the base
     * path, so that the source of a model or data description in that OMEX file is relative to that master file. The
     * source of a model that is added to this simulation experiment description, but that is not in that OMEX file, is
     * absolute, so that it remains valid if that OMEX file is saved or moved somewhere else.
     *
     * @return The @c std::string serialised version of this simulation experiment description.
     */

    std::string serialise() const;

    /**
     * @brief Return the serialised version of this simulation experiment description with the given base path.
     *
     * Return the @c std::string serialised version of this simulation experiment description with the given base path.
     *
     * @param pBasePath The @c std::string base path to use to determine the relative path, if possible, of the source
     * of a model or data description.
     *
     * @return The @c std::string serialised version of this simulation experiment description.
     */

    std::string serialise(const std::string &pBasePath) const;

    /**
     * @brief Return whether there are some models.
     *
     * Return whether there are some models.
     *
     * @return @c true if there are some models, @c false otherwise.
     */

    bool hasModels() const;

    /**
     * @brief Return the number of models.
     *
     * Return the number of models.
     *
     * @return The number of models.
     */

    size_t modelCount() const;

    /**
     * @brief Return the models.
     *
     * Return the models.
     *
     * @return The models, as a @ref SedModelPtrs.
     */

    const SedModelPtrs &models() const;

    /**
     * @brief Return the model at the given index.
     *
     * Return the model at the given index.
     *
     * @param pIndex The index of the model to return.
     *
     * @return The model, as a @ref SedModelPtr, if the index is valid, @c nullptr otherwise.
     */

    const SedModelPtr &model(size_t pIndex) const;

    /**
     * @brief Add the given model.
     *
     * Add the given model, if it was created for this simulation experiment description and if its id is not already
     * used by another object of this simulation experiment description (e.g. because the model was removed and another
     * object was then given its id).
     *
     * @param pModel The @ref SedModel object to be added.
     *
     * @return @c true if the given model was added, @c false otherwise.
     */

    bool addModel(const SedModelPtr &pModel);

    /**
     * @brief Remove the given model.
     *
     * Remove the given model.
     *
     * @param pModel The @ref SedModel object to be removed.
     *
     * @return @c true if the given model was removed, @c false otherwise.
     */

    bool removeModel(const SedModelPtr &pModel);

    /**
     * @brief Remove all the models.
     *
     * Remove all the models.
     *
     * @return @c true if all the models were removed, @c false otherwise.
     */
    bool removeAllModels();

    /**
     * @brief Return whether there are some simulations.
     *
     * Return whether there are some simulations.
     *
     * @return @c true if there are some simulations, @c false otherwise.
     */

    bool hasSimulations() const;

    /**
     * @brief Return the number of simulations.
     *
     * Return the number of simulations.
     *
     * @return The number of simulations.
     */

    size_t simulationCount() const;

    /**
     * @brief Return the simulations.
     *
     * Return the simulations.
     *
     * @return The simulations, as a @ref SedSimulationPtrs.
     */

    const SedSimulationPtrs &simulations() const;

    /**
     * @brief Return the simulation at the given index.
     *
     * Return the simulation at the given index.
     *
     * @param pIndex The index of the simulation to return.
     *
     * @return The simulation, as a @ref SedSimulationPtr, if the index is valid, @c nullptr otherwise.
     */

    const SedSimulationPtr &simulation(size_t pIndex) const;

    /**
     * @brief Add the given simulation.
     *
     * Add the given simulation, if it was created for this simulation experiment description and if its id is not
     * already used by another object of this simulation experiment description (e.g. because the simulation was removed
     * and another object was then given its id).
     *
     * @param pSimulation The @ref SedSimulation object to be added.
     *
     * @return @c true if the given simulation was added, @c false otherwise.
     */

    bool addSimulation(const SedSimulationPtr &pSimulation);

    /**
     * @brief Remove the given simulation.
     *
     * Remove the given simulation.
     *
     * @param pSimulation The @ref SedSimulation object to be removed.
     *
     * @return @c true if the given simulation was removed, @c false otherwise.
     */

    bool removeSimulation(const SedSimulationPtr &pSimulation);

    /**
     * @brief Remove all the simulations.
     *
     * Remove all the simulations.
     *
     * @return @c true if all the simulations were removed, @c false otherwise.
     */
    bool removeAllSimulations();

    /**
     * @brief Return whether there are some tasks.
     *
     * Return whether there are some tasks.
     *
     * @return @c true if there are some tasks, @c false otherwise.
     */

    bool hasTasks() const;

    /**
     * @brief Return the number of tasks.
     *
     * Return the number of tasks.
     *
     * @return The number of tasks.
     */

    size_t taskCount() const;

    /**
     * @brief Return the tasks.
     *
     * Return the tasks.
     *
     * @return The tasks, as a @ref SedAbstractTaskPtrs.
     */

    const SedAbstractTaskPtrs &tasks() const;

    /**
     * @brief Return the task at the given index.
     *
     * Return the task at the given index.
     *
     * @param pIndex The index of the task to return.
     *
     * @return The task as a @ref SedAbstractTaskPtr, if the index is valid, @c nullptr otherwise.
     */

    const SedAbstractTaskPtr &task(size_t pIndex) const;

    /**
     * @brief Add the given task.
     *
     * Add the given task, if it was created for this simulation experiment description and if its id is not already
     * used by another object of this simulation experiment description (e.g. because the task was removed and another
     * object was then given its id).
     *
     * @param pTask The @ref SedAbstractTask object to be added.
     *
     * @return @c true if the given task was added, @c false otherwise.
     */

    bool addTask(const SedAbstractTaskPtr &pTask);

    /**
     * @brief Remove the given task.
     *
     * Remove the given task.
     *
     * @param pTask The @ref SedAbstractTask object to be removed.
     *
     * @return @c true if the given task was removed, @c false otherwise.
     */

    bool removeTask(const SedAbstractTaskPtr &pTask);

    /**
     * @brief Remove all the tasks.
     *
     * Remove all the tasks.
     *
     * @return @c true if all the tasks were removed, @c false otherwise.
     */
    bool removeAllTasks();

    /**
     * @brief Create an instance of this simulation experiment description.
     *
     * Create an instance of this simulation experiment description.
     *
     * @return A smart pointer to a @ref SedInstance object.
     */

    SedInstancePtr instantiate();

private:
    class Impl; /**< Forward declaration of the implementation class, @private. */

    explicit SedDocument(); /**< Constructor @private. */

    Impl *pimpl(); /**< Private implementation pointer, @private. */
    const Impl *pimpl() const; /**< Constant private implementation pointer, @private. */
};

} // namespace libOpenCOR
