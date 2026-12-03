##########################################################################
# If not stated otherwise in this file or this component's Licenses.txt
# file the following copyright and licenses apply:
#
# Copyright 2016 RDK Management
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
##########################################################################
dnl                                               -*- Autoconf -*-
dnl Process this file with autoconf to produce a configure script.

AC_PREREQ([2.69])
AC_INIT([tdk-video], [1.0])
AC_CONFIG_SRCDIR([MediaPipelineTests_stub/src/MediaPipelineSuite.cpp])
AC_CONFIG_HEADERS([cfg/config.h])
AC_CONFIG_MACRO_DIRS([cfg])
AC_CONFIG_AUX_DIR([cfg])
AM_INIT_AUTOMAKE([foreign no-dist-gzip dist-bzip2 subdir-objects 1.9])
LT_INIT

dnl Checks for programs.
AC_PROG_CXX
AC_PROG_CC
AC_PROG_INSTALL
AC_PROG_LN_S
AC_PROG_CPP
AC_PROG_CXXCPP

dnl Use pretty build output with Automake >= 1.11.
m4_ifdef([AM_SILENT_RULES], [AM_SILENT_RULES([yes])],
  [AM_DEFAULT_VERBOSITY=1
   AC_SUBST([AM_DEFAULT_VERBOSITY])])

dnl Checks for dependencies and platform features.
AC_CHECK_HEADERS([limits.h memory.h stdlib.h string.h sys/socket.h unistd.h])
AC_TYPE_UINT8_T
AC_FUNC_MALLOC
AC_CHECK_FUNCS([memset strdup strerror])

COPTS="-DDEBUG_LEVEL_TRACE"
AM_CXXFLAGS="$AM_CXXFLAGS -DDEBUG_LEVEL_TRACE"
SUBDIR_DEFAULT=""
TDKGRAPHICS=false
HAVE_EGL=false

AC_ARG_ENABLE([defaultComponents],
  AS_HELP_STRING([--enable-defaultComponents], [build the video and graphics test suites]),
  [case "${enableval}" in
     yes) SUBDIR_DEFAULT="MediaPipelineTests_stub Graphics_TestApplications" ;;
     no) SUBDIR_DEFAULT="" ;;
     *) AC_MSG_ERROR([bad value ${enableval} for --enable-defaultComponents]) ;;
   esac],
  [AC_MSG_NOTICE([default test suites are not enabled])])

AC_ARG_ENABLE([npvsPackage],
  AS_HELP_STRING([--enable-npvsPackage], [build the video and graphics test suites]),
  [case "${enableval}" in
     yes) SUBDIR_DEFAULT="MediaPipelineTests_stub Graphics_TestApplications" ;;
     no) SUBDIR_DEFAULT="" ;;
     *) AC_MSG_ERROR([bad value ${enableval} for --enable-npvsPackage]) ;;
   esac],
  [])

AC_ARG_ENABLE([graphicstestapps],
  AS_HELP_STRING([--enable-graphicstestapps], [build graphics test applications]),
  [case "${enableval}" in
     yes) SUBDIR_DEFAULT="${SUBDIR_DEFAULT} Graphics_TestApplications" ;;
     no) ;;
     *) AC_MSG_ERROR([bad value ${enableval} for --enable-graphicstestapps]) ;;
   esac],
  [])

AC_ARG_ENABLE([tdkgraphics],
  AS_HELP_STRING([--enable-tdkgraphics], [link against TDK graphics libraries]),
  [case "${enableval}" in
     yes) TDKGRAPHICS=true ;;
     no) TDKGRAPHICS=false ;;
     *) AC_MSG_ERROR([bad value ${enableval} for --enable-tdkgraphics]) ;;
   esac],
  [AC_MSG_NOTICE([TDK graphics libraries are not enabled])])

AM_CONDITIONAL([TDKGRAPHICS], [test "x$TDKGRAPHICS" = "xtrue"])
AM_CONDITIONAL([HAVE_EGL], [test "x$HAVE_EGL" = "xtrue"])

AC_ARG_ENABLE([firebolt-native],
         AS_HELP_STRING([--enable-firebolt-native],[enable firebolt-native live API tests (default is no)]),
         [
           case "${enableval}" in
                  yes) firebolt_native=true
                    SUBDIR_DEFAULT="${SUBDIR_DEFAULT} Firebolt_Native " ;;
             no) firebolt_native=false ;;
            *) AC_MSG_ERROR([bad value ${enableval} for --enable-firebolt-native ]) ;;
             esac
            ],
           [echo "firebolt-native is not enabled"])
AM_CONDITIONAL([FIREBOLT_NATIVE], [test x$firebolt_native = xtrue])

AC_ARG_ENABLE([trace],
  AS_HELP_STRING([--enable-trace], [enable trace logging]),
  [case "${enableval}" in
     yes) COPTS="$COPTS -DDEBUG_LEVEL_TRACE" ;;
     no) AC_MSG_ERROR([trace logging cannot be disabled]) ;;
     *) AC_MSG_ERROR([bad value ${enableval} for --enable-trace]) ;;
   esac],
  [])

AC_ARG_ENABLE([log],
  AS_HELP_STRING([--enable-log], [enable log-level logging]),
  [case "${enableval}" in
     yes) COPTS="$COPTS -DDEBUG_LEVEL_LOG" ;;
     no) AC_MSG_ERROR([log-level logging cannot be disabled]) ;;
     *) AC_MSG_ERROR([bad value ${enableval} for --enable-log]) ;;
   esac],
  [])

AC_ARG_ENABLE([errorlog],
  AS_HELP_STRING([--enable-errorlog], [enable error-level logging]),
  [case "${enableval}" in
     yes) COPTS="$COPTS -DDEBUG_LEVEL_ERROR" ;;
     no) AC_MSG_ERROR([error-level logging cannot be disabled]) ;;
     *) AC_MSG_ERROR([bad value ${enableval} for --enable-errorlog]) ;;
   esac],
  [])

AC_SUBST([COPTS])
AC_SUBST([SUBDIR_DEFAULT])
AC_SUBST([TDKGRAPHICS])
AC_SUBST([HAVE_EGL])

AC_CONFIG_FILES([Makefile
  cfg/Makefile
  MediaPipelineTests_stub/Makefile
  Firebolt_Native/Makefile
  Graphics_TestApplications/Makefile])
AC_OUTPUT
