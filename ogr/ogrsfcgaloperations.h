/******************************************************************************
 *
 * Project:  OpenGIS Simple Features Reference Implementation
 * Purpose:  SFCGAL geometry operations.
 * Author:   Loic Bartoletti <loic dot bartoletti at oslandia dot com>
 *
 ******************************************************************************
 * Copyright (c) 2025-2026, Loic Bartoletti <loic dot bartoletti at oslandia dot com>
 *
 * SPDX-License-Identifier: MIT
 ****************************************************************************/

#ifndef OGRSFCGALOPERATIONS_H_INCLUDED
#define OGRSFCGALOPERATIONS_H_INCLUDED

//! @cond Doxygen_Suppress

#include <string>

#include "ogr_core.h"

class OGRGeometry;

namespace OGRSFCGAL
{
OGRBoolean IsValid(const OGRGeometry *poGeom, std::string *posReason);
double Distance(const OGRGeometry *poGeom, const OGRGeometry *poOtherGeom);
double Distance3D(const OGRGeometry *poGeom, const OGRGeometry *poOtherGeom);
OGRGeometry *ConvexHull(const OGRGeometry *poGeom);
OGRGeometry *Intersection(const OGRGeometry *poGeom,
                          const OGRGeometry *poOtherGeom);
OGRGeometry *Union(const OGRGeometry *poGeom, const OGRGeometry *poOtherGeom);
OGRGeometry *Difference(const OGRGeometry *poGeom,
                        const OGRGeometry *poOtherGeom);
OGRBoolean Crosses(const OGRGeometry *poGeom, const OGRGeometry *poOtherGeom);
}  // namespace OGRSFCGAL

//! @endcond

#endif /* OGRSFCGALOPERATIONS_H_INCLUDED */
