`cacert.pem` is Mozilla's list of trusted certificate authorities (CAs), as converted to the PEM format by the curl project (see <https://curl.se/docs/caextract.html>). It is subject to the terms of the [Mozilla Public License 2.0](https://mozilla.org/MPL/2.0/).

Its certificates (but not its comments) are embedded in libOpenCOR (see `src/cacertificates.in.h`), so that the certificate of a server can be checked even on a system that has no trusted certificates of its own (e.g. a minimal container).

The list changes a few times a year, so it should be updated from time to time (e.g. whenever libcurl gets upgraded). To do so, run the following commands from this directory (the last one checks the SHA-256 value of the downloaded file):

```sh
curl -O https://curl.se/ca/cacert.pem
curl https://curl.se/ca/cacert.pem.sha256 | shasum -a 256 -c
```
