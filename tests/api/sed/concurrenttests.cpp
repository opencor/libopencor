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

#include <atomic>
#include <thread>
#include <vector>

TEST(ConcurrentSedTest, parallelIndependentInstances)
{
    // Note: in JavaScript, we run our instances using startRun() and waitForRun() rather than from several threads
    //       since JavaScript code cannot call libOpenCOR from several threads at once.

    static const auto INSTANCE_COUNT {3U};
    static const auto SIMULATION_PROPERTY {10000};

    std::vector<libOpenCOR::SedInstancePtr> instances;

    for (size_t i {0}; i < INSTANCE_COUNT; ++i) {
        auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
        auto document {libOpenCOR::SedDocument::create(file)};
        const auto &simulation {std::dynamic_pointer_cast<libOpenCOR::SedUniformTimeCourse>(document->simulations()[0])};

        simulation->setNumberOfSteps(SIMULATION_PROPERTY);
        simulation->setOutputEndTime(static_cast<double>(SIMULATION_PROPERTY));

        instances.push_back(document->instantiate());
    }

    std::vector<std::thread> threads;
    std::atomic<size_t> completedCount {0};

    threads.reserve(instances.size());

    for (auto &instance : instances) {
        threads.emplace_back([&instance, &completedCount]() {
            instance->run();

            ++completedCount;
        });
    }

    for (auto &thread : threads) {
        thread.join();
    }

    EXPECT_EQ(completedCount.load(), INSTANCE_COUNT);

    for (const auto &instance : instances) {
        EXPECT_DOUBLE_EQ(instance->progress(), 1.0);
        EXPECT_FALSE(instance->hasIssues());
    }
}

TEST(ConcurrentSedTest, parallelSharedDocument)
{
    // Note: in JavaScript, we run our instances using startRun() and waitForRun() rather than from several threads
    //       since JavaScript code cannot call libOpenCOR from several threads at once.

    static const auto SIMULATION_PROPERTY {10000};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
    auto document {libOpenCOR::SedDocument::create(file)};
    const auto &simulation {std::dynamic_pointer_cast<libOpenCOR::SedUniformTimeCourse>(document->simulations()[0])};

    simulation->setNumberOfSteps(SIMULATION_PROPERTY);
    simulation->setOutputEndTime(static_cast<double>(SIMULATION_PROPERTY));

    auto instance1 {document->instantiate()};
    auto instance2 {document->instantiate()};
    auto instance3 {document->instantiate()};

    std::atomic<bool> instance1Done {false};
    std::atomic<bool> instance2Done {false};
    std::atomic<bool> instance3Done {false};

    std::thread thread1 {[&instance1, &instance1Done]() {
        instance1->run();

        instance1Done.store(true);
    }};

    std::thread thread2 {[&instance2, &instance2Done]() {
        instance2->run();

        instance2Done.store(true);
    }};

    std::thread thread3 {[&instance3, &instance3Done]() {
        instance3->run();

        instance3Done.store(true);
    }};

    thread1.join();
    thread2.join();
    thread3.join();

    EXPECT_TRUE(instance1Done.load());
    EXPECT_TRUE(instance2Done.load());
    EXPECT_TRUE(instance3Done.load());

    EXPECT_DOUBLE_EQ(instance1->progress(), 1.0);
    EXPECT_DOUBLE_EQ(instance2->progress(), 1.0);
    EXPECT_DOUBLE_EQ(instance3->progress(), 1.0);

    EXPECT_FALSE(instance1->hasIssues());
    EXPECT_FALSE(instance2->hasIssues());
    EXPECT_FALSE(instance3->hasIssues());
}

TEST(ConcurrentSedTest, parallelAsyncLifecycle)
{
    static const auto INSTANCE_COUNT {3U};
    static const auto SIMULATION_PROPERTY {10000};

    std::vector<libOpenCOR::SedInstancePtr> instances;

    for (size_t i {0}; i < INSTANCE_COUNT; ++i) {
        auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("cellml_2.cellml"))};
        auto document {libOpenCOR::SedDocument::create(file)};
        const auto &simulation {std::dynamic_pointer_cast<libOpenCOR::SedUniformTimeCourse>(document->simulations()[0])};

        simulation->setNumberOfSteps(SIMULATION_PROPERTY);
        simulation->setOutputEndTime(static_cast<double>(SIMULATION_PROPERTY));

        instances.push_back(document->instantiate());
    }

    for (auto &instance : instances) {
        EXPECT_TRUE(instance->startRun());
    }

    for (auto &instance : instances) {
        EXPECT_GT(instance->waitForRun(), 0.0);
    }

    for (const auto &instance : instances) {
        EXPECT_EQ(instance->status(), libOpenCOR::SedInstance::Status::IDLE);
        EXPECT_FALSE(instance->hasIssues());
    }
}

TEST(ConcurrentSedTest, parallelInstancesWithNlaSystems)
{
    // Make sure that simulations of a model with NLA systems don't interfere with one another when run in parallel,
    // i.e. that they give the same results as when run sequentially.

    static const auto INSTANCE_COUNT {3U};

    auto cellmlFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model.cellml"))};
    auto sedmlFile {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/dae/model.sedml"))};
    auto document {libOpenCOR::SedDocument::create(sedmlFile)};
    auto results {[](const libOpenCOR::SedInstancePtr &pInstance) {
        const auto &instanceTask {pInstance->tasks()[0]};
        const auto state {instanceTask->state(0)};
        const auto algebraicVariable {instanceTask->algebraicVariable(0)};

        return std::vector<std::vector<double>> {{state.begin(), state.end()}, {algebraicVariable.begin(), algebraicVariable.end()}};
    }};
    auto sequentialInstance {document->instantiate()};

    sequentialInstance->run();

    EXPECT_FALSE(sequentialInstance->hasIssues());

    const auto expectedResults {results(sequentialInstance)};
    std::vector<libOpenCOR::SedInstancePtr> instances;

    for (size_t i {0}; i < INSTANCE_COUNT; ++i) {
        instances.push_back(document->instantiate());
    }

    for (auto &instance : instances) {
        EXPECT_TRUE(instance->startRun());
    }

    for (auto &instance : instances) {
        EXPECT_GT(instance->waitForRun(), 0.0);
    }

    for (const auto &instance : instances) {
        EXPECT_DOUBLE_EQ(instance->progress(), 1.0);
        EXPECT_FALSE(instance->hasIssues());
        EXPECT_EQ(results(instance), expectedResults);
    }
}

TEST(ConcurrentSedTest, parallelDocumentsFromSharedFile)
{
    // Make sure that documents that are created from the same SED-ML file at the same time only get their own issues.
    // Note: this has no JavaScript equivalent since JavaScript code cannot share a file between threads.

    static constexpr size_t THREAD_COUNT {8};
    static constexpr size_t DOCUMENT_COUNT {50};

    auto file {libOpenCOR::File::create(libOpenCOR::resourcePath("api/sed/unsupported_sed_changes.omex"))};
    auto issueDescriptions {[](const libOpenCOR::SedDocumentPtr &pDocument) {
        libOpenCOR::Strings res;

        for (const auto &issue : pDocument->issues()) {
            res.push_back(issue->description());
        }

        return res;
    }};
    const auto expectedIssueDescriptions {issueDescriptions(libOpenCOR::SedDocument::create(file))};

    EXPECT_EQ(expectedIssueDescriptions.size(), 4U);

    std::vector<size_t> validDocumentCounts(THREAD_COUNT);
    std::vector<std::thread> threads;

    threads.reserve(THREAD_COUNT);

    for (size_t i {0}; i < THREAD_COUNT; ++i) {
        threads.emplace_back([&, i] {
            for (size_t j {0}; j < DOCUMENT_COUNT; ++j) {
                if (issueDescriptions(libOpenCOR::SedDocument::create(file)) == expectedIssueDescriptions) {
                    ++validDocumentCounts[i];
                }
            }
        });
    }

    for (auto &thread : threads) {
        thread.join();
    }

    EXPECT_EQ(validDocumentCounts, std::vector<size_t>(THREAD_COUNT, DOCUMENT_COUNT));
}

TEST(ConcurrentSedTest, parallelSerialisationsOfSharedDocument)
{
    // Make sure that serialising the same document from several threads at the same time, using different base paths,
    // always uses the correct base path, be it for a document created from a CellML file or from a SED-ML file.
    // Note: this has no JavaScript equivalent since JavaScript code cannot share a document between threads.

    static constexpr size_t THREAD_COUNT {8};
    static constexpr size_t SERIALISATION_COUNT {50};

    for (const auto &fileName : {"cellml_2.cellml", "api/sed/dae/model.sedml"}) {
        auto file {libOpenCOR::File::create(libOpenCOR::resourcePath(fileName))};
        auto document {libOpenCOR::SedDocument::create(file)};
        const libOpenCOR::Strings basePaths {libOpenCOR::RESOURCE_LOCATION, libOpenCOR::resourcePath("api/sed")};
        const libOpenCOR::Strings expectedSerialisations {document->serialise(basePaths[0]), document->serialise(basePaths[1])};

        EXPECT_NE(expectedSerialisations[0], expectedSerialisations[1]);

        std::vector<size_t> validSerialisationCounts(THREAD_COUNT);
        std::vector<std::thread> threads;

        threads.reserve(THREAD_COUNT);

        for (size_t i {0}; i < THREAD_COUNT; ++i) {
            threads.emplace_back([&, i] {
                const auto index {i % basePaths.size()};

                for (size_t j {0}; j < SERIALISATION_COUNT; ++j) {
                    if (document->serialise(basePaths[index]) == expectedSerialisations[index]) {
                        ++validSerialisationCounts[i];
                    }
                }
            });
        }

        for (auto &thread : threads) {
            thread.join();
        }

        EXPECT_EQ(validSerialisationCounts, std::vector<size_t>(THREAD_COUNT, SERIALISATION_COUNT));
    }
}
