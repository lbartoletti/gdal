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

#include "cpl_port.h"
#include "ogrsfcgaloperations.h"

#include <cstring>
#include <memory>
#include <string>

#include "cpl_conv.h"
#include "cpl_error.h"
#include "cpl_string.h"
#include "ogr_geometry.h"
#include "ogr_sfcgal.h"
#include "ogr_libs.h"
#include "ogr_spatialref.h"

#ifndef SFCGAL_MAKE_VERSION
#define SFCGAL_MAKE_VERSION(major, minor, patch)                               \
    ((major) * 10000 + (minor) * 100 + (patch))
#endif
#ifndef SFCGAL_VERSION_NUM
#define SFCGAL_VERSION_NUM                                                     \
    SFCGAL_MAKE_VERSION(SFCGAL_VERSION_MAJOR, SFCGAL_VERSION_MINOR,            \
                        SFCGAL_VERSION_PATCH)
#endif

/************************************************************************/
/*                         OGRexportToSFCGAL()                          */
/************************************************************************/

//! @cond Doxygen_Suppress
sfcgal_geometry_t *
OGRGeometry::OGRexportToSFCGAL(UNUSED_IF_NO_SFCGAL const OGRGeometry *poGeom)
{
#ifdef HAVE_SFCGAL

    sfcgal_init();
#if SFCGAL_VERSION_NUM >= SFCGAL_MAKE_VERSION(1, 5, 2)

    const auto exportToSFCGALViaWKB =
        [](const OGRGeometry *geom) -> sfcgal_geometry_t *
    {
        if (!geom)
            return nullptr;

        // Get WKB size and allocate buffer
        size_t nSize = geom->WkbSize();
        unsigned char *pabyWkb = static_cast<unsigned char *>(CPLMalloc(nSize));

        // Set export options with NDR byte order
        OGRwkbExportOptions oOptions;
        oOptions.eByteOrder = wkbNDR;
        // and ISO to avoid wkb25DBit for Z geometries
        oOptions.eWkbVariant = wkbVariantIso;

        // Export to WKB
        sfcgal_geometry_t *sfcgalGeom = nullptr;
        if (geom->exportToWkb(pabyWkb, &oOptions) == OGRERR_NONE)
        {
            sfcgalGeom = sfcgal_io_read_wkb(
                reinterpret_cast<const char *>(pabyWkb), nSize);
        }

        CPLFree(pabyWkb);
        return sfcgalGeom;
    };

    // Handle special cases
    if (EQUAL(poGeom->getGeometryName(), "LINEARRING"))
    {
        std::unique_ptr<OGRLineString> poLS(
            OGRCurve::CastToLineString(poGeom->clone()->toCurve()));
        return exportToSFCGALViaWKB(poLS.get());
    }
    else if (EQUAL(poGeom->getGeometryName(), "CIRCULARSTRING") ||
             EQUAL(poGeom->getGeometryName(), "COMPOUNDCURVE"))
    {
        std::unique_ptr<OGRLineString> poLS(
            OGRGeometryFactory::forceToLineString(poGeom->clone())
                ->toLineString());
        return exportToSFCGALViaWKB(poLS.get());
    }
    else if (EQUAL(poGeom->getGeometryName(), "CURVEPOLYGON"))
    {
        std::unique_ptr<OGRPolygon> poPolygon(
            OGRGeometryFactory::forceToPolygon(
                poGeom->clone()->toCurvePolygon())
                ->toPolygon());
        return exportToSFCGALViaWKB(poPolygon.get());
    }
    else
    {
        // Default case - direct export
        return exportToSFCGALViaWKB(poGeom);
    }
#else
    char *buffer = nullptr;

    // special cases - LinearRing, Circular String, Compound Curve, Curve
    // Polygon

    if (EQUAL(poGeom->getGeometryName(), "LINEARRING"))
    {
        // cast it to LineString and get the WKT
        std::unique_ptr<OGRLineString> poLS(
            OGRCurve::CastToLineString(poGeom->clone()->toCurve()));
        if (poLS->exportToWkt(&buffer) == OGRERR_NONE)
        {
            sfcgal_geometry_t *_geometry =
                sfcgal_io_read_wkt(buffer, strlen(buffer));
            CPLFree(buffer);
            return _geometry;
        }
        else
        {
            CPLFree(buffer);
            return nullptr;
        }
    }
    else if (EQUAL(poGeom->getGeometryName(), "CIRCULARSTRING") ||
             EQUAL(poGeom->getGeometryName(), "COMPOUNDCURVE"))
    {
        // convert it to LineString and get the WKT
        std::unique_ptr<OGRLineString> poLS(
            OGRGeometryFactory::forceToLineString(poGeom->clone())
                ->toLineString());
        if (poLS->exportToWkt(&buffer) == OGRERR_NONE)
        {
            sfcgal_geometry_t *_geometry =
                sfcgal_io_read_wkt(buffer, strlen(buffer));
            CPLFree(buffer);
            return _geometry;
        }
        else
        {
            CPLFree(buffer);
            return nullptr;
        }
    }
    else if (EQUAL(poGeom->getGeometryName(), "CURVEPOLYGON"))
    {
        // convert it to Polygon and get the WKT
        std::unique_ptr<OGRPolygon> poPolygon(
            OGRGeometryFactory::forceToPolygon(
                poGeom->clone()->toCurvePolygon())
                ->toPolygon());
        if (poPolygon->exportToWkt(&buffer) == OGRERR_NONE)
        {
            sfcgal_geometry_t *_geometry =
                sfcgal_io_read_wkt(buffer, strlen(buffer));
            CPLFree(buffer);
            return _geometry;
        }
        else
        {
            CPLFree(buffer);
            return nullptr;
        }
    }
    else if (poGeom->exportToWkt(&buffer) == OGRERR_NONE)
    {
        sfcgal_geometry_t *_geometry =
            sfcgal_io_read_wkt(buffer, strlen(buffer));
        CPLFree(buffer);
        return _geometry;
    }
    else
    {
        CPLFree(buffer);
        return nullptr;
    }
#endif
#else
    CPLError(CE_Failure, CPLE_NotSupported, "SFCGAL support not enabled.");
    return nullptr;
#endif
}

//! @endcond

/************************************************************************/
/*                         SFCGALexportToOGR()                          */
/************************************************************************/

//! @cond Doxygen_Suppress
OGRGeometry *OGRGeometry::SFCGALexportToOGR(
    UNUSED_IF_NO_SFCGAL const sfcgal_geometry_t *geometry)
{
#ifdef HAVE_SFCGAL
    if (geometry == nullptr)
        return nullptr;

    sfcgal_init();
    char *pabySFCGAL = nullptr;
    size_t nLength = 0;
#if SFCGAL_VERSION_NUM >= SFCGAL_MAKE_VERSION(1, 5, 2)

    sfcgal_geometry_as_wkb(geometry, &pabySFCGAL, &nLength);

    if (pabySFCGAL == nullptr || nLength == 0)
        return nullptr;

    OGRGeometry *poGeom = nullptr;
    OGRErr eErr = OGRGeometryFactory::createFromWkb(
        reinterpret_cast<unsigned char *>(pabySFCGAL), nullptr, &poGeom,
        nLength);

    free(pabySFCGAL);

    if (eErr == OGRERR_NONE)
    {
        return poGeom;
    }
    else
    {
        return nullptr;
    }
#else
    sfcgal_geometry_as_text_decim(geometry, 19, &pabySFCGAL, &nLength);
    char *pszWKT = static_cast<char *>(CPLMalloc(nLength + 1));
    memcpy(pszWKT, pabySFCGAL, nLength);
    pszWKT[nLength] = 0;
    free(pabySFCGAL);

    sfcgal_geometry_type_t geom_type = sfcgal_geometry_type_id(geometry);

    OGRGeometry *poGeom = nullptr;
    if (geom_type == SFCGAL_TYPE_POINT)
    {
        poGeom = new OGRPoint();
    }
    else if (geom_type == SFCGAL_TYPE_LINESTRING)
    {
        poGeom = new OGRLineString();
    }
    else if (geom_type == SFCGAL_TYPE_POLYGON)
    {
        poGeom = new OGRPolygon();
    }
    else if (geom_type == SFCGAL_TYPE_MULTIPOINT)
    {
        poGeom = new OGRMultiPoint();
    }
    else if (geom_type == SFCGAL_TYPE_MULTILINESTRING)
    {
        poGeom = new OGRMultiLineString();
    }
    else if (geom_type == SFCGAL_TYPE_MULTIPOLYGON)
    {
        poGeom = new OGRMultiPolygon();
    }
    else if (geom_type == SFCGAL_TYPE_GEOMETRYCOLLECTION)
    {
        poGeom = new OGRGeometryCollection();
    }
    else if (geom_type == SFCGAL_TYPE_TRIANGLE)
    {
        poGeom = new OGRTriangle();
    }
    else if (geom_type == SFCGAL_TYPE_POLYHEDRALSURFACE)
    {
        poGeom = new OGRPolyhedralSurface();
    }
    else if (geom_type == SFCGAL_TYPE_TRIANGULATEDSURFACE)
    {
        poGeom = new OGRTriangulatedSurface();
    }
    else
    {
        CPLFree(pszWKT);
        return nullptr;
    }

    const char *pszWKTTmp = pszWKT;
    if (poGeom->importFromWkt(&pszWKTTmp) == OGRERR_NONE)
    {
        CPLFree(pszWKT);
        return poGeom;
    }
    else
    {
        delete poGeom;
        CPLFree(pszWKT);
        return nullptr;
    }
#endif
#else
    CPLError(CE_Failure, CPLE_NotSupported, "SFCGAL support not enabled.");
    return nullptr;
#endif
}

//! @endcond

/************************************************************************/
/*                              IsValid()                               */
/************************************************************************/

OGRBoolean OGRSFCGAL::IsValid(UNUSED_IF_NO_SFCGAL const OGRGeometry *poGeom,
                              UNUSED_IF_NO_SFCGAL std::string *posReason)
{
#ifndef HAVE_SFCGAL
    CPLError(CE_Failure, CPLE_NotSupported, "SFCGAL support not enabled.");
    return FALSE;
#else
    sfcgal_init();
    sfcgal_geometry_t *poThis = OGRGeometry::OGRexportToSFCGAL(poGeom);
    if (poThis == nullptr)
    {
        CPLError(CE_Failure, CPLE_IllegalArg,
                 "SFCGAL geometry returned is NULL");
        return FALSE;
    }

    const int res = sfcgal_geometry_is_valid(poThis);
    if (res != 1 && posReason)
    {
        char *pszReason = nullptr;
        sfcgal_geometry_is_valid_detail(poThis, &pszReason, nullptr);
        if (pszReason)
        {
            *posReason = pszReason;
            free(pszReason);
        }
        else
            *posReason = "unknown reason";
    }
    sfcgal_geometry_delete(poThis);
    return res == 1;
#endif
}

/************************************************************************/
/*                              Distance()                              */
/************************************************************************/

double OGRSFCGAL::Distance(UNUSED_IF_NO_SFCGAL const OGRGeometry *poGeom,
                           UNUSED_IF_NO_SFCGAL const OGRGeometry *poOtherGeom)
{
#ifndef HAVE_SFCGAL

    CPLError(CE_Failure, CPLE_NotSupported, "SFCGAL support not enabled.");
    return -1.0;

#else

    sfcgal_geometry_t *poThis = OGRGeometry::OGRexportToSFCGAL(poGeom);
    if (poThis == nullptr)
        return -1.0;

    sfcgal_geometry_t *poOther = OGRGeometry::OGRexportToSFCGAL(poOtherGeom);
    if (poOther == nullptr)
    {
        sfcgal_geometry_delete(poThis);
        return -1.0;
    }

    const double dfDistance = sfcgal_geometry_distance(poThis, poOther);

    sfcgal_geometry_delete(poThis);
    sfcgal_geometry_delete(poOther);

    return dfDistance > 0.0 ? dfDistance : -1.0;

#endif
}

/************************************************************************/
/*                             Distance3D()                             */
/************************************************************************/

double OGRSFCGAL::Distance3D(UNUSED_IF_NO_SFCGAL const OGRGeometry *poGeom,
                             UNUSED_IF_NO_SFCGAL const OGRGeometry *poOtherGeom)
{
#ifndef HAVE_SFCGAL

    CPLError(CE_Failure, CPLE_NotSupported, "SFCGAL support not enabled.");
    return -1.0;

#else

    sfcgal_init();
    sfcgal_geometry_t *poThis = OGRGeometry::OGRexportToSFCGAL(poGeom);
    if (poThis == nullptr)
        return -1.0;

    sfcgal_geometry_t *poOther = OGRGeometry::OGRexportToSFCGAL(poOtherGeom);
    if (poOther == nullptr)
    {
        sfcgal_geometry_delete(poThis);
        return -1.0;
    }

    const double dfDistance = sfcgal_geometry_distance_3d(poThis, poOther);

    sfcgal_geometry_delete(poThis);
    sfcgal_geometry_delete(poOther);

    return dfDistance > 0 ? dfDistance : -1.0;

#endif
}

/************************************************************************/
/*                             ConvexHull()                             */
/************************************************************************/

OGRGeometry *
OGRSFCGAL::ConvexHull(UNUSED_IF_NO_SFCGAL const OGRGeometry *poGeom)
{
#ifndef HAVE_SFCGAL

    CPLError(CE_Failure, CPLE_NotSupported, "SFCGAL support not enabled.");
    return nullptr;

#else

    sfcgal_geometry_t *poThis = OGRGeometry::OGRexportToSFCGAL(poGeom);
    if (poThis == nullptr)
        return nullptr;

    sfcgal_geometry_t *poRes = sfcgal_geometry_convexhull_3d(poThis);
    OGRGeometry *h_prodGeom = OGRGeometry::SFCGALexportToOGR(poRes);
    if (h_prodGeom)
        h_prodGeom->assignSpatialReference(poGeom->getSpatialReference());

    sfcgal_geometry_delete(poThis);
    sfcgal_geometry_delete(poRes);

    return h_prodGeom;

#endif
}

/************************************************************************/
/*                            Intersection()                            */
/************************************************************************/

OGRGeometry *
OGRSFCGAL::Intersection(UNUSED_IF_NO_SFCGAL const OGRGeometry *poGeom,
                        UNUSED_IF_NO_SFCGAL const OGRGeometry *poOtherGeom)
{
#ifndef HAVE_SFCGAL

    CPLError(CE_Failure, CPLE_NotSupported, "SFCGAL support not enabled.");
    return nullptr;

#else

    sfcgal_geometry_t *poThis = OGRGeometry::OGRexportToSFCGAL(poGeom);
    if (poThis == nullptr)
        return nullptr;

    sfcgal_geometry_t *poOther = OGRGeometry::OGRexportToSFCGAL(poOtherGeom);
    if (poOther == nullptr)
    {
        sfcgal_geometry_delete(poThis);
        return nullptr;
    }

    sfcgal_geometry_t *poRes = sfcgal_geometry_intersection_3d(poThis, poOther);
    OGRGeometry *h_prodGeom = OGRGeometry::SFCGALexportToOGR(poRes);
    if (h_prodGeom != nullptr && poGeom->getSpatialReference() != nullptr &&
        poOtherGeom->getSpatialReference() != nullptr &&
        poOtherGeom->getSpatialReference()->IsSame(
            poGeom->getSpatialReference()))
        h_prodGeom->assignSpatialReference(poGeom->getSpatialReference());

    sfcgal_geometry_delete(poThis);
    sfcgal_geometry_delete(poOther);
    sfcgal_geometry_delete(poRes);

    return h_prodGeom;

#endif
}

/************************************************************************/
/*                               Union()                                */
/************************************************************************/

OGRGeometry *
OGRSFCGAL::Union(UNUSED_IF_NO_SFCGAL const OGRGeometry *poGeom,
                 UNUSED_IF_NO_SFCGAL const OGRGeometry *poOtherGeom)
{
#ifndef HAVE_SFCGAL

    CPLError(CE_Failure, CPLE_NotSupported, "SFCGAL support not enabled.");
    return nullptr;

#else

    sfcgal_geometry_t *poThis = OGRGeometry::OGRexportToSFCGAL(poGeom);
    if (poThis == nullptr)
        return nullptr;

    sfcgal_geometry_t *poOther = OGRGeometry::OGRexportToSFCGAL(poOtherGeom);
    if (poOther == nullptr)
    {
        sfcgal_geometry_delete(poThis);
        return nullptr;
    }

    sfcgal_geometry_t *poRes = sfcgal_geometry_union_3d(poThis, poOther);
    OGRGeometry *h_prodGeom = OGRGeometry::SFCGALexportToOGR(poRes);
    if (h_prodGeom != nullptr && poGeom->getSpatialReference() != nullptr &&
        poOtherGeom->getSpatialReference() != nullptr &&
        poOtherGeom->getSpatialReference()->IsSame(
            poGeom->getSpatialReference()))
        h_prodGeom->assignSpatialReference(poGeom->getSpatialReference());

    sfcgal_geometry_delete(poThis);
    sfcgal_geometry_delete(poOther);
    sfcgal_geometry_delete(poRes);

    return h_prodGeom;

#endif
}

/************************************************************************/
/*                             Difference()                             */
/************************************************************************/

OGRGeometry *
OGRSFCGAL::Difference(UNUSED_IF_NO_SFCGAL const OGRGeometry *poGeom,
                      UNUSED_IF_NO_SFCGAL const OGRGeometry *poOtherGeom)
{
#ifndef HAVE_SFCGAL

    CPLError(CE_Failure, CPLE_NotSupported, "SFCGAL support not enabled.");
    return nullptr;

#else

    sfcgal_geometry_t *poThis = OGRGeometry::OGRexportToSFCGAL(poGeom);
    if (poThis == nullptr)
        return nullptr;

    sfcgal_geometry_t *poOther = OGRGeometry::OGRexportToSFCGAL(poOtherGeom);
    if (poOther == nullptr)
    {
        sfcgal_geometry_delete(poThis);
        return nullptr;
    }

    sfcgal_geometry_t *poRes = sfcgal_geometry_difference_3d(poThis, poOther);
    OGRGeometry *h_prodGeom = OGRGeometry::SFCGALexportToOGR(poRes);
    if (h_prodGeom != nullptr && poGeom->getSpatialReference() != nullptr &&
        poOtherGeom->getSpatialReference() != nullptr &&
        poOtherGeom->getSpatialReference()->IsSame(
            poGeom->getSpatialReference()))
        h_prodGeom->assignSpatialReference(poGeom->getSpatialReference());

    sfcgal_geometry_delete(poThis);
    sfcgal_geometry_delete(poOther);
    sfcgal_geometry_delete(poRes);

    return h_prodGeom;

#endif
}

/************************************************************************/
/*                              Crosses()                               */
/************************************************************************/

OGRBoolean
OGRSFCGAL::Crosses(UNUSED_IF_NO_SFCGAL const OGRGeometry *poGeom,
                   UNUSED_IF_NO_SFCGAL const OGRGeometry *poOtherGeom)
{
#ifndef HAVE_SFCGAL

    CPLError(CE_Failure, CPLE_NotSupported, "SFCGAL support not enabled.");
    return FALSE;

#else

    sfcgal_geometry_t *poThis = OGRGeometry::OGRexportToSFCGAL(poGeom);
    if (poThis == nullptr)
        return FALSE;

    sfcgal_geometry_t *poOther = OGRGeometry::OGRexportToSFCGAL(poOtherGeom);
    if (poOther == nullptr)
    {
        sfcgal_geometry_delete(poThis);
        return FALSE;
    }

    int res = sfcgal_geometry_intersects_3d(poThis, poOther);

    sfcgal_geometry_delete(poThis);
    sfcgal_geometry_delete(poOther);

    return (res == 1) ? TRUE : FALSE;

#endif
}
