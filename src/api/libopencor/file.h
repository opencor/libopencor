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

#include <string>

namespace libOpenCOR {

/**
 * @brief The File class.
 *
 * The File class is used to represent a local or a remote file, either on disk or in memory.
 */

class LIBOPENCOR_EXPORT File: public Logger
    , public std::enable_shared_from_this<File>
{
    friend class CellmlFile;
    friend class OmexFile;
    friend class SedDocument;
    friend class SedInstanceTask;
    friend class SedmlFile;
    friend class SedModel;
    friend class SedSimulation;

public:
    /**
     * @brief The type of a file.
     *
     * The type of a file, i.e. whether it is unknown, a CellML file, a SED-ML file, an OMEX file, or irretrievable.
     */

    enum class Type
    {
        UNKNOWN_FILE, /**< The type of the file is unknown. */
        CELLML_FILE, /**< The file is a CellML file. */
        SEDML_FILE, /**< The file is a SED-ML file. */
#ifdef __EMSCRIPTEN__
        OMEX_FILE /**< The file is an OMEX file. */
#else
        OMEX_FILE, /**< The file is an OMEX file. */
        IRRETRIEVABLE_FILE /**< The file is irretrievable. */
#endif
    };

    /**
     * Constructors, destructor, and assignment operators.
     */

    File() = delete; /**< No default constructor allowed, @private. */
    ~File() override; /**< Destructor, @private. */

    File(const File &pOther) = delete; /**< No copy constructor allowed, @private. */
    File(File &&pOther) noexcept = delete; /**< No move constructor allowed, @private. */

    File &operator=(const File &pRhs) = delete; /**< No copy assignment operator allowed, @private. */
    File &operator=(File &&pRhs) noexcept = delete; /**< No move assignment operator allowed, @private. */

    /**
     * @brief Create a @ref File object.
     *
     * Factory method to create a @ref File object:
     *
     * ```
     * auto localFile {libOpenCOR::File::create("/some/path/file.txt")};
     * auto remoteFile {libOpenCOR::File::create("https://some.domain.com/file.txt")};
     * ```
     *
     * Note #1: if there is already a @ref File object for the given file name or URL then we return it after having
     *          reset its contents and type.
     * Note #2: a file name is used as is (e.g. "/some/path/my%20file.txt" and "/some/path/my file.txt" are two
     *          different files) while a URL is percent-decoded (e.g. "https://some.domain.com/my%20file.txt" and
     *          "https://some.domain.com/my file.txt" are the same file), except for the characters that have a meaning
     *          in a URL (e.g. "https://some.domain.com/a%2Fb.txt" and "https://some.domain.com/a/b.txt" are two
     *          different files). The path of a "file" URL is fully percent-decoded (e.g.
     *          "file:///some/path/my%20file.txt" and "/some/path/my file.txt" are the same file).
     * Note #3: the scheme and host of a URL are case-insensitive (e.g. "HTTPS://SOME.domain.com/file.txt" and
     *          "https://some.domain.com/file.txt" are the same file) while its path is case-sensitive (e.g.
     *          "https://some.domain.com/FILE.txt" and "https://some.domain.com/file.txt" are two different files).
     * Note #4: a file is only downloaded over HTTPS if the certificate of the server is valid, i.e. if it was issued by
     *          a certificate authority that is trusted by the system (incl. the Keychain on macOS) or by Mozilla (on
     *          Linux, only if the system has no list of trusted certificate authorities). To trust other certificate
     *          authorities instead, set the @c SSL_CERT_FILE environment variable to the name of a PEM file that
     *          contains the certificates of all the certificate authorities to trust. This doesn't apply to JavaScript,
     *          where a file is never downloaded.
     *
     * @param pFileNameOrUrl The @c std::string file name or URL.
     * @param pRetrieveContents Whether the contents of the file should be retrieved.
     *
     * @return A smart pointer to a @ref File object.
     */

#ifdef __EMSCRIPTEN__
    static FilePtr create(const std::string &pFileNameOrUrl);
#else
    static FilePtr create(const std::string &pFileNameOrUrl, bool pRetrieveContents = true);
#endif

    /**
     * @brief Return the type.
     *
     * Return the type.
     *
     * @return The type, as a @ref Type.
     */

    Type type() const noexcept;

    /**
     * @brief Return the file name.
     *
     * Return the file name. If the file is remote then we return the file name of its local copy or an empty string if
     * it has no local copy (i.e. its contents were not retrieved or could not be downloaded).
     *
     * @sa url()
     * @sa path()
     *
     * @return The file name, as a @c std::string.
     */

    const std::string &fileName() const noexcept;

    /**
     * @brief Return the URL.
     *
     * Return the URL. If the file is local then we return an empty string.
     *
     * @sa fileName()
     * @sa path()
     *
     * @return The URL, as a @c std::string.
     */

    const std::string &url() const noexcept;

    /**
     * @brief Return the path.
     *
     * Return the path. If the file is local then we return its file name otherwise its URL.
     *
     * @sa fileName()
     * @sa url()
     *
     * @return The path, as a @c std::string.
     */

    const std::string &path() const noexcept;

    /**
     * @brief Return the contents.
     *
     * Return the contents.
     *
     * @return The contents, as an @ref UnsignedChars.
     */

    const UnsignedChars &contents();

    /**
     * @brief Set the contents.
     *
     * Set the contents.
     *
     * @param pContents The contents, as an @ref UnsignedChars.
     */

    void setContents(const UnsignedChars &pContents);

    /**
     * @brief Return the unresolved references.
     *
     * Return the unresolved references, i.e. the paths of the files that are referenced by the file (e.g. the imports
     * of a CellML file, the model sources of a SED-ML file, or the references of the child files of an OMEX file),
     * directly or through a referenced file, and that could not be retrieved, be it because they are not managed by the
     * file manager (or are managed but have no contents) or because they could be neither read nor downloaded. Those
     * files can then be supplied (e.g. from JavaScript, by creating a @ref File object for each of them and setting its
     * contents) before setting the contents of the file again, so that its references get resolved.
     *
     * @return The unresolved references, as a @ref Strings.
     */

    Strings unresolvedReferences() const;

    /**
     * @brief Return the master file.
     *
     * Return the master file, i.e. the child file that is flagged as such in the manifest or, if no child file is
     * flagged as such, the only SED-ML child file or, if there is no SED-ML child file, the only CellML child file. If
     * setting the contents of a child file (see @ref setChildFileContents() and @ref setContents()) results in several
     * such child files, then the master file is the one that the OMEX file had when it was loaded, if it is one of
     * them. This method is only relevant for OMEX files.
     *
     * @return The master file, as a @ref FilePtr, if there is one, @c nullptr otherwise.
     */

    FilePtr masterFile() const noexcept;

    /**
     * @brief Return whether there are some child files.
     *
     * Return whether there are some child files. This method is only relevant for OMEX files.
     *
     * @return @c true if there are some child files, @c false otherwise.
     */

    bool hasChildFiles() const noexcept;

    /**
     * @brief Return the number of child files.
     *
     * Return the number of child files. This method is only relevant for OMEX files.
     *
     * @return The number of child files.
     */

    size_t childFileCount() const noexcept;

    /**
     * @brief Return the child file names.
     *
     * Return the child file names. This method is only relevant for OMEX files.
     *
     * @return The child file names, as a @ref Strings.
     */

    const Strings &childFileNames() const noexcept;

    /**
     * @brief Return the child files.
     *
     * Return the child files. This method is only relevant for OMEX files.
     *
     * @return The child files, as a @ref FilePtrs.
     */

    const FilePtrs &childFiles() const noexcept;

    /**
     * @brief Return the child file at the given index.
     *
     * Return the child file at the given index. This method is only relevant for OMEX files.
     *
     * @param pIndex The index of the child file.
     *
     * @return The file, as a @ref FilePtr, if it is a child file, @c nullptr otherwise.
     */

    const FilePtr &childFile(size_t pIndex) const noexcept;

    /**
     * @brief Return the child file with the given file name.
     *
     * Return the child file with the given file name. This method is only relevant for OMEX files.
     *
     * @param pFileName The name of the child file.
     *
     * @return The file, as a @ref FilePtr, if it is a child file, @c nullptr otherwise.
     */

#ifdef __EMSCRIPTEN__
    const FilePtr &childFileFromFileName(const std::string &pFileName) const noexcept;
#else
    const FilePtr &childFile(const std::string &pFileName) const noexcept;
#endif

    /**
     * @brief Set the contents of the child file with the given file name.
     *
     * Set the contents of the child file with the given file name or, if there is no such child file, add a child file
     * with the given file name and contents. The file name is a location within the OMEX file (e.g. "simulation.json"
     * or "./my%20file.txt"), which cannot refer to a file outside of the OMEX file (e.g. "../file.txt"), to the OMEX
     * file itself (e.g. "."), or to its manifest. To add a child file, the file name must also not refer to a directory
     * (e.g. "folder/") and it must be normalised (e.g. "file.txt" rather than "folder/../file.txt"). The CellML child
     * files that import the child file, be it directly or through another file, get their imports resolved again, so
     * that they use its new contents, which is not the case when setting the contents of the child file itself (see
     * @ref setContents()). This method is only relevant for OMEX files.
     *
     * @sa omexContents()
     *
     * @param pFileName The name of the child file.
     * @param pContents The contents, as an @ref UnsignedChars.
     *
     * @return The child file, as a @ref FilePtr, if its contents could be set, @c nullptr otherwise.
     */

    FilePtr setChildFileContents(const std::string &pFileName, const UnsignedChars &pContents);

    /**
     * @brief Return the OMEX contents.
     *
     * Return the contents of the OMEX file, rebuilt using the current contents of its child files. A child file that is
     * itself an OMEX file is also rebuilt, if some of its own child files were added or had their contents set. If a
     * simulation experiment description is given, then it must have been created from the OMEX file and its
     * serialisation is written to the file that was the master file when it was created, which becomes the master file
     * (again), or, if that file was a CellML file, to a new SED-ML file (e.g. "model.sedml" for "model.cellml"), which
     * becomes the master file. This is still the case after the contents of the OMEX file have been set (e.g. to the
     * contents returned by this method), as long as it still has the file that was the master file when the simulation
     * experiment description was created, and that new SED-ML file, if any, is then reused. The files that are not
     * child files, be it because they are not listed in the manifest of the OMEX file or because they were ignored when
     * it was loaded (e.g. "../file.txt"), are kept, unless they cannot be read. A child file that could not be read
     * when the OMEX file was loaded has no contents, so it is written as an empty file, unless its contents were set
     * since then. A child file that was missing from the OMEX file when it was loaded (e.g. because it is a remote
     * file) is still listed in the manifest, but no file is written for it, unless its contents were set since then. If
     * the OMEX file has no manifest, or one that cannot be read, then its contents are returned as is, unless some
     * child files were added to it, in which case a manifest is created for them. This method is only relevant for OMEX
     * files.
     *
     * @sa setChildFileContents()
     *
     * @param pDocument The @ref SedDocument object, if any.
     *
     * @return The contents, as an @ref UnsignedChars, if the file is an OMEX file and the simulation experiment
     * description, if any, was created from it and can be written to it (i.e. the OMEX file had a CellML or SED-ML
     * master file when the simulation experiment description was created and it still has that file), an empty
     * @ref UnsignedChars otherwise.
     */

    UnsignedChars omexContents(const SedDocumentPtr &pDocument = {}) const;

private:
    class Impl; /**< Forward declaration of the implementation class, @private. */

    explicit File(const std::string &pFileNameOrUrl, bool pRetrieveContents); /**< Constructor, @private. */

    Impl *pimpl(); /**< Private implementation pointer, @private. */
    const Impl *pimpl() const; /**< Constant private implementation pointer, @private. */
};

} // namespace libOpenCOR
