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

#include "logger_p.h"

#include "sedmlfile.h"
#include "utils.h"

namespace libsedml {
class SedBase;
class SedSimulation;
} // namespace libsedml

namespace libOpenCOR {

struct NlaSolverInfo
{
    SolverNlaPtr nlaSolver;
    std::vector<std::string> warnings;
};

class SedmlFile::Impl: public Logger::Impl
{
public:
    FileLocation mLocation;
    libsedml::SedDocument *mDocument;
    std::string mContents;

    explicit Impl(const FilePtr &pFile, libsedml::SedDocument *pDocument);
    ~Impl() override;

    NlaSolverInfo nlaSolver(const libsedml::SedSimulation *pSedSimulation, unsigned int pIndex, bool pHasNlaSolver) const;
    NlaSolverInfo legacyNlaSolver(const libsedml::SedSimulation *pSedSimulation, bool pHasNlaSolver) const;

    const libsedml::SedDocument *document() const;

    void populateDocument(const SedDocumentPtr &pDocument, Logger::Impl &pLogger) const;
    void populateTasks(const SedDocumentPtr &pDocument) const;

    Strings ids() const;
    std::vector<const libsedml::SedBase *> elements() const;

    Strings modelSources() const;

    Strings unresolvedReferences() const;

    void updateDataDescriptionSources(libsedml::SedDocument *pDocument, const std::string &pBasePath) const;

    static void setId(const SedBasePtr &pSedBase, const std::string &pId, const char *pType, Logger::Impl &pLogger);
    static void setSedmlObject(const SedBasePtr &pSedBase, const libsedml::SedBase *pSedmlObject);
};

} // namespace libOpenCOR
