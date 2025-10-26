# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "C:/Dev/OptionsTrading/EarningsBot/build/release/_deps/ryml-src"
  "C:/Dev/OptionsTrading/EarningsBot/build/release/_deps/ryml-build"
  "C:/Dev/OptionsTrading/EarningsBot/build/release/_deps/ryml-subbuild/ryml-populate-prefix"
  "C:/Dev/OptionsTrading/EarningsBot/build/release/_deps/ryml-subbuild/ryml-populate-prefix/tmp"
  "C:/Dev/OptionsTrading/EarningsBot/build/release/_deps/ryml-subbuild/ryml-populate-prefix/src/ryml-populate-stamp"
  "C:/Dev/OptionsTrading/EarningsBot/build/release/_deps/ryml-subbuild/ryml-populate-prefix/src"
  "C:/Dev/OptionsTrading/EarningsBot/build/release/_deps/ryml-subbuild/ryml-populate-prefix/src/ryml-populate-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "C:/Dev/OptionsTrading/EarningsBot/build/release/_deps/ryml-subbuild/ryml-populate-prefix/src/ryml-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "C:/Dev/OptionsTrading/EarningsBot/build/release/_deps/ryml-subbuild/ryml-populate-prefix/src/ryml-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()
