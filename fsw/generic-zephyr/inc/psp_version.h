/*
 * Copyright (c) 2026 Space Cubics
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Version identifiers for the cFE Platform Support Package (PSP)
 *
 * See @ref cfsversions for the version and build number format.
 */

#ifndef PSP_VERSION_H
#define PSP_VERSION_H

/* Development build macro definitions */
#define CFE_PSP_IMPL_BUILD_NUMBER   1
#define CFE_PSP_IMPL_BUILD_BASELINE "v7.0.1"
#define CFE_PSP_BUILD_DEV_CYCLE     "v7.0.1" /**< Release name for the current development cycle */
#define CFE_PSP_BUILD_CODENAME      "Draco"  /**< Code name for the current build */

/* Version macros, see @ref cfsversions for definitions */
#define CFE_PSP_IMPL_MAJOR_VERSION 7 /**< Major version number */
#define CFE_PSP_IMPL_MINOR_VERSION 0 /**< Minor version number */
#define CFE_PSP_IMPL_REVISION      1 /**< Revision number, 0 indicates a development version */

/** Last official release */
#define CFE_PSP_LAST_OFFICIAL "v7.0.1"

/**
 * @brief Mission revision
 *
 * Values 1-254 are reserved for mission use to denote patches and
 * customizations. 0 and 0xFF are reserved for cFS open-source development
 * use (pending resolution of nasa/cFS#440).
 */
#define CFE_PSP_IMPL_MISSION_REV 0xFF

/* Helpers to turn an integer into a string */
#define CFE_PSP_IMPL_STR_HELPER(x) #x
#define CFE_PSP_IMPL_STR(x)        CFE_PSP_IMPL_STR_HELPER(x)

/**
 * @brief Development build version number
 *
 * Baseline git tag + number of commits since the baseline. See
 * @ref cfsversions for the format differences between development and
 * release versions.
 */
#define CFE_PSP_IMPL_VERSION CFE_PSP_IMPL_BUILD_BASELINE "+dev" CFE_PSP_IMPL_STR(CFE_PSP_IMPL_BUILD_NUMBER)

/** Maximum length of a version string */
#define CFE_PSP_CFG_MAX_VERSION_STR_LEN 256

#endif
