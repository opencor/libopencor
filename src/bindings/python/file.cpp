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

#include "stringcaster.h"

#include <libopencor>

#include <nanobind/stl/shared_ptr.h>
#include <nanobind/stl/vector.h>

namespace nb = nanobind;

void fileApi(nb::module_ &pModule)
{
    // File API.

    nb::class_<libOpenCOR::File, libOpenCOR::Logger> file {pModule, "File"};

    nb::enum_<libOpenCOR::File::Type>(file, "Type")
        .value("UnknownFile", libOpenCOR::File::Type::UNKNOWN_FILE)
        .value("CellmlFile", libOpenCOR::File::Type::CELLML_FILE)
        .value("SedmlFile", libOpenCOR::File::Type::SEDML_FILE)
        .value("OmexFile", libOpenCOR::File::Type::OMEX_FILE)
        .value("IrretrievableFile", libOpenCOR::File::Type::IRRETRIEVABLE_FILE);

    // Note: we release the GIL when creating a file, as well as when retrieving managed files, since it may take a
    //       while (e.g. when downloading a remote file) and since it allows other Python threads to create files
    //       concurrently.

    file.def(nb::new_(&libOpenCOR::File::create), "Create a File object.", nb::arg("file_name_or_url"), nb::arg("retrieve_contents") = true, nb::call_guard<nb::gil_scoped_release>())
        .def_prop_ro("type", &libOpenCOR::File::type, "Return the type.")
        .def_prop_ro("file_name", &libOpenCOR::File::fileName, "Return the file name.")
        .def_prop_ro("url", &libOpenCOR::File::url, "Return the URL.")
        .def_prop_ro("path", &libOpenCOR::File::path, "Return the path.")
        .def_prop_rw("contents", &libOpenCOR::File::contents, &libOpenCOR::File::setContents, "The contents.")
        .def_prop_ro("unresolved_references", &libOpenCOR::File::unresolvedReferences, "Return the unresolved references.")
        .def_prop_ro("master_file", &libOpenCOR::File::masterFile, "Return the master file.")
        .def_prop_ro("has_child_files", &libOpenCOR::File::hasChildFiles, "Return whether there are some child files.")
        .def_prop_ro("child_file_count", &libOpenCOR::File::childFileCount, "Return the number of child files.")
        .def_prop_ro("child_file_names", &libOpenCOR::File::childFileNames, "Return the child file names.")
        .def_prop_ro("child_files", &libOpenCOR::File::childFiles, "Return the child files.")
        .def("child_file", nb::overload_cast<size_t>(&libOpenCOR::File::childFile, nb::const_), "Return the child file at the given index.", nb::arg("index"))
        .def("child_file", nb::overload_cast<const std::string &>(&libOpenCOR::File::childFile, nb::const_), "Return the child file with the given file name.", nb::arg("file_name"))
        .def("set_child_file_contents", &libOpenCOR::File::setChildFileContents, "Set the contents of the child file with the given file name.", nb::arg("file_name"), nb::arg("contents"))
        .def("omex_contents", &libOpenCOR::File::omexContents, "Return the OMEX contents.", nb::arg("document").none() = nb::none())
        .def("__repr__", [](const libOpenCOR::File &pThis) {
            // Note: the file name or URL may not be valid UTF-8 (see stringcaster.h), in which case we escape its
            //       invalid bytes (e.g. 0xFF becomes "\xff"), so that the representation can always be printed.

            std::string loc {pThis.path().empty() ? pThis.url() : pThis.path()};
            std::string repr {"File(\"" + loc + "\")"};
            auto *res {PyUnicode_DecodeUTF8(repr.c_str(), static_cast<Py_ssize_t>(repr.size()), "backslashreplace")};

            if (res == nullptr) {
                throw nb::python_error();
            }

            return nb::steal<nb::str>(res);
        });

    // FileManager API.
    // Note: our file manager cannot be copied, so FileManager::instance() must return a reference to it rather than a
    //       copy of it, which is what nanobind does by default.

    nb::class_<libOpenCOR::FileManager> fileManager {pModule, "FileManager"};

    fileManager.def_static("instance", &libOpenCOR::FileManager::instance, "Return the file manager instance.", nb::rv_policy::reference)
        .def("manage", &libOpenCOR::FileManager::manage, "Manage the given file.", nb::arg("file"))
        .def("unmanage", &libOpenCOR::FileManager::unmanage, "Unmanage the given file.", nb::arg("file"))
        .def("reset", &libOpenCOR::FileManager::reset, "Reset the file manager.")
        .def_prop_ro("has_files", &libOpenCOR::FileManager::hasFiles, "Return whether there are some managed files.")
        .def_prop_ro("file_count", &libOpenCOR::FileManager::fileCount, "Return the number of managed files.")
        .def_prop_ro("files", &libOpenCOR::FileManager::files, "Return the managed files.", nb::call_guard<nb::gil_scoped_release>())
        .def("file", nb::overload_cast<size_t>(&libOpenCOR::FileManager::file, nb::const_), "Return the managed file at the given index.", nb::arg("index"), nb::call_guard<nb::gil_scoped_release>())
        .def("file", nb::overload_cast<const std::string &>(&libOpenCOR::FileManager::file, nb::const_), "Return the managed file with the given name or URL.", nb::arg("file_name_or_url"), nb::call_guard<nb::gil_scoped_release>())
        .def("__len__", &libOpenCOR::FileManager::fileCount)
        .def("__iter__", [](const libOpenCOR::FileManager &pThis) {
            return nb::iter(nb::cast(pThis.files()));
        });
}
