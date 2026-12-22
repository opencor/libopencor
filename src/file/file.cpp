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
#include "filemanager_p.h"

#include "utils.h"

#include <algorithm>
#include <ranges>
#include <stack>

namespace libOpenCOR {

File::Impl::Impl(const std::string &pFileNameOrUrl, bool pRetrieveContents)
    : Logger::Impl()
    , mRetrieveContents(pRetrieveContents)
{
    // Check whether we are dealing with a local file or a URL.

    auto [isLocalFile, fileNameOrUrl] {retrieveFileInfo(pFileNameOrUrl)};

    if (isLocalFile) {
        mFilePath = stringToPath(fileNameOrUrl);
    } else {
        mUrl = fileNameOrUrl;
    }

#ifndef __EMSCRIPTEN__
    // Download a local copy of the remote file, if requested.
    // Note: a remote file that is not downloaded (or that cannot be downloaded) has no local copy and therefore no file
    //       path.

    if (!mUrl.empty()) {
        if (pRetrieveContents) {
            auto [res, filePath] {downloadFile(mUrl)};

            if (res) {
                mFilePath = filePath;
                mDownloaded = true;
            } else {
                mType = Type::IRRETRIEVABLE_FILE;

                addError("The file could not be downloaded.");
            }
        }
    } else if (pRetrieveContents) {
        // Note #1: we use the std::error_code version of std::filesystem::exists() so that nothing gets thrown (e.g. if
        //          the file name is too long), in which case we consider that the file doesn't exist.
        // Note #2: a file name with a null character (e.g. "/some/path/file.txt\0.cellml") cannot exist, but
        //          std::filesystem::exists() would only consider the file name up to that null character (i.e.
        //          "/some/path/file.txt").

        std::error_code errorCode;

        if ((fileNameOrUrl.find('\0') != std::string::npos) || !std::filesystem::exists(mFilePath, errorCode)) {
            mType = Type::IRRETRIEVABLE_FILE;

            addError("The file does not exist.");
        }
    }
#endif

    mFileName = pathToString(mFilePath);
}

File::Impl::~Impl()
{
    // Delete the local copy of a remote file, if we downloaded it.
    // Note #1: we must only ever delete a file that we downloaded ourselves, never a file that just happens to have the
    //          same file path.
    // Note #2: we use the std::error_code version of std::filesystem::remove() so that nothing gets thrown since we are
    //          in a destructor.

    if (mDownloaded) {
        std::error_code errorCode;

        std::filesystem::remove(mFilePath, errorCode);
    }
}

void File::Impl::checkType(const FilePtr &pOwner, bool pResetType)
{
    // Reset the type of the file, if needed.
    // Note: we also release our previous CellML file, SED-ML file, or OMEX file, if any, so that we don't keep using it
    //       (and, for an OMEX file, keep its child files managed) if our new contents are of a different type or are
    //       not recognised.

    if (pResetType) {
        removeAllIssues();

        mType = Type::UNKNOWN_FILE;
        mTypeChecked = false;

        mCellmlFile = nullptr;
        mSedmlFile = nullptr;
        mOmexFile = nullptr;
#ifndef __EMSCRIPTEN__
    } else if (mType == Type::IRRETRIEVABLE_FILE) {
        return;
#endif
    }

    // Try to get a CellML file, a SED-ML file, or an OMEX file, but only if we have some contents.

    if (!contents().empty()) {
        mCellmlFile = CellmlFile::create(pOwner);

        if (mCellmlFile != nullptr) {
            mType = Type::CELLML_FILE;

            addIssues(mCellmlFile, "CellML file");
        } else {
            mSedmlFile = SedmlFile::create(pOwner);

            if (mSedmlFile != nullptr) {
                mType = Type::SEDML_FILE;

                addIssues(mSedmlFile, "SED-ML file");
            } else {
                mOmexFile = OmexFile::create(pOwner);

                if (mOmexFile != nullptr) {
                    mType = Type::OMEX_FILE;

                    addIssues(mOmexFile, "OMEX file");
                } else {
                    addError("The file is not a CellML file, a SED-ML file, or an OMEX file.");
                }
            }
        }
    }

    // Keep track of the fact that we have checked the type of the file.

    mTypeChecked = true;
}

File::Type File::Impl::type() const
{
    return mType;
}

const std::string &File::Impl::fileName() const
{
    return mFileName;
}

const std::string &File::Impl::url() const
{
    return mUrl;
}

const std::string &File::Impl::path() const
{
    return mUrl.empty() ? mFileName : mUrl;
}

const UnsignedChars &File::Impl::contents()
{
#ifndef __EMSCRIPTEN__
    // Retrieve the contents of the file, if needed.

    if (mRetrieveContents && !mContentsRetrieved) {
        setContents(fileContents(mFilePath));
    }
#endif

    return mContents;
}

void File::Impl::setContents(const UnsignedChars &pContents)
{
    mContents = pContents;

    ++mContentsVersion;

    mTypeChecked = false;
    mContentsRetrieved = true;
}

Strings File::Impl::unresolvedReferences() const
{
    // Return our unresolved references or, if we are an OMEX file, those of our child files.
    // Note #1: an OMEX file may contain another OMEX file, so we go through our child files iteratively rather than
    //          recursively.
    // Note #2: a SED-ML file reports the unresolved references of its model sources, which may also be some of our
    //          child files, so we make sure that we only report an unresolved reference once.

    Strings res;
    std::stack<const Impl *> impls;

    impls.push(this);

    while (!impls.empty()) {
        const auto *impl {impls.top()};

        impls.pop();

        if (impl->mType == Type::OMEX_FILE) {
            const auto &files {impl->mOmexFile->files()};

            for (const auto &file : std::ranges::reverse_view(files)) {
                impls.push(file->pimpl());
            }

            continue;
        }

        Strings references;

        if (impl->mType == Type::CELLML_FILE) {
            references = impl->mCellmlFile->unresolvedReferences();
        } else if (impl->mType == Type::SEDML_FILE) {
            references = impl->mSedmlFile->unresolvedReferences();
        }

        for (const auto &reference : references) {
            if (std::ranges::find(res, reference) == res.end()) {
                res.push_back(reference);
            }
        }
    }

    return res;
}

const FilePtr &File::Impl::masterFile() const
{
    static const FilePtr NO_FILE_PTR;

    if (mType == Type::OMEX_FILE) {
        return mOmexFile->masterFile();
    }

    return NO_FILE_PTR;
}

bool File::Impl::hasChildFiles() const
{
    if (mType == Type::OMEX_FILE) {
        return mOmexFile->hasFiles();
    }

    return false;
}

size_t File::Impl::childFileCount() const
{
    if (mType == Type::OMEX_FILE) {
        return mOmexFile->fileCount();
    }

    return 0;
}

const Strings &File::Impl::childFileNames() const
{
    static const Strings NO_STRINGS;

    if (mType == Type::OMEX_FILE) {
        return mOmexFile->fileNames();
    }

    return NO_STRINGS;
}

const FilePtrs &File::Impl::childFiles() const
{
    static const FilePtrs NO_FILE_PTRS;

    if (mType == Type::OMEX_FILE) {
        return mOmexFile->files();
    }

    return NO_FILE_PTRS;
}

const FilePtr &File::Impl::childFile(size_t pIndex) const
{
    static const FilePtr NO_FILE_PTR;

    if (mType == Type::OMEX_FILE) {
        if (pIndex >= mOmexFile->fileCount()) {
            return NO_FILE_PTR;
        }

        return mOmexFile->file(pIndex);
    }

    return NO_FILE_PTR;
}

#ifdef __EMSCRIPTEN__
const FilePtr &File::Impl::childFileFromFileName(const std::string &pFileName) const
#else
const FilePtr &File::Impl::childFile(const std::string &pFileName) const
#endif
{
    static const FilePtr NO_FILE_PTR;

    if (mType == Type::OMEX_FILE) {
        return mOmexFile->file(pFileName);
    }

    return NO_FILE_PTR;
}

FilePtr File::Impl::setChildFileContents(const std::string &pFileName, const UnsignedChars &pContents) const
{
    if (mType == Type::OMEX_FILE) {
        return mOmexFile->setFileContents(pFileName, pContents);
    }

    return {};
}

UnsignedChars File::Impl::omexContents(const SedDocumentPtr &pDocument) const
{
    if (mType == Type::OMEX_FILE) {
        return mOmexFile->contents(pDocument);
    }

    return {};
}

File::File(const std::string &pFileNameOrUrl, bool pRetrieveContents)
    : Logger(std::make_unique<Impl>(pFileNameOrUrl, pRetrieveContents))
{
}

File::~File()
{
    // Have ourselves unmanaged.

    FileManager::instance().mPimpl.unmanage(this);
}

File::Impl *File::pimpl()
{
    return static_cast<Impl *>(Logger::mPimpl.get());
}

const File::Impl *File::pimpl() const
{
    return static_cast<const Impl *>(Logger::mPimpl.get());
}

#ifdef __EMSCRIPTEN__
FilePtr File::create(const std::string &pFileNameOrUrl)
#else
FilePtr File::create(const std::string &pFileNameOrUrl, bool pRetrieveContents)
#endif
{
    // Check whether the given file name or URL is already managed and if so then return it otherwise create, manage,
    // and return a new file object.

    auto &fileManager {FileManager::instance()};

    // Fast-path check whether the file is already managed. This is just an optimisation under a shared lock (the
    // authoritative check happens under the exclusive lock in manage()).

#ifdef __EMSCRIPTEN__
    {
        const auto &file {fileManager.fileFromFileNameOrUrl(pFileNameOrUrl)};

        if (file != nullptr) {
            return file;
        }
    }
#else
    {
        const auto &file {fileManager.file(pFileNameOrUrl)};

        if (file != nullptr) {
            return file;
        }
    }
#endif

#ifdef __EMSCRIPTEN__
    auto res {FilePtr {new File {pFileNameOrUrl, false}}};
#else
    auto res {FilePtr {new File {pFileNameOrUrl, pRetrieveContents}}};
#endif

    res->pimpl()->checkType(res);

    // Atomically register the new file.
    // Note: if another thread managed a file with the same name/URL between our fast-path check and this call, then
    //       manage() will return the existing file and our copy is discarded.

    return fileManager.mPimpl.manage(res);
}

File::Type File::type() const noexcept
{
    return pimpl()->type();
}

const std::string &File::fileName() const noexcept
{
    return pimpl()->fileName();
}

const std::string &File::url() const noexcept
{
    return pimpl()->url();
}

const std::string &File::path() const noexcept
{
    return pimpl()->path();
}

const UnsignedChars &File::contents()
{
    return pimpl()->contents();
}

void File::setContents(const UnsignedChars &pContents)
{
    pimpl()->setContents(pContents);

    pimpl()->checkType(shared_from_this(), true);
}

Strings File::unresolvedReferences() const
{
    return pimpl()->unresolvedReferences();
}

const FilePtr &File::masterFile() const noexcept
{
    return pimpl()->masterFile();
}

bool File::hasChildFiles() const noexcept
{
    return pimpl()->hasChildFiles();
}

size_t File::childFileCount() const noexcept
{
    return pimpl()->childFileCount();
}

const Strings &File::childFileNames() const noexcept
{
    return pimpl()->childFileNames();
}

const FilePtrs &File::childFiles() const noexcept
{
    return pimpl()->childFiles();
}

const FilePtr &File::childFile(size_t pIndex) const noexcept
{
    return pimpl()->childFile(pIndex);
}

#ifdef __EMSCRIPTEN__
const FilePtr &File::childFileFromFileName(const std::string &pFileName) const noexcept
#else
const FilePtr &File::childFile(const std::string &pFileName) const noexcept
#endif
{
#ifdef __EMSCRIPTEN__
    return pimpl()->childFileFromFileName(pFileName);
#else
    return pimpl()->childFile(pFileName);
#endif
}

FilePtr File::setChildFileContents(const std::string &pFileName, const UnsignedChars &pContents)
{
    return pimpl()->setChildFileContents(pFileName, pContents);
}

UnsignedChars File::omexContents(const SedDocumentPtr &pDocument) const
{
    return pimpl()->omexContents(pDocument);
}

} // namespace libOpenCOR
