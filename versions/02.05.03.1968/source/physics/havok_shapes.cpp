/* ---------- headers */

/* Takes the place of hkShapeCollection.h of the SDK: before all other Havok headers. */
#include "cseries/cseries.h"
#include "physics/havok_shapes.h"
#include <hkbase/hkBase.h>
#include <hkmath2/hkMath.h>
#include <hkmath2/basetypes/hkGeometry.h>
#include <hkmath2/basetypes/hkSphere.h>
#include <hkcollide2/algorithms/util/hkAabbUtil.h>
#include <hkcollide2/shape/hkShape.h>
#include <hkcollide2/shape/hkShapeRayCastInput.h>
#include <hkcollide2/shape/hkShapeRayCastOutput.h>
#include <hkcollide2/shape/collection/hkShapeCollection.h>
#include <hkcollide2/shape/convex/hkConvexShape.h>
#include <hkcollide2/shape/mopp/hkMoppBvTreeShape.h>
#include <hkcollide2/shape/transform/hkTransformShape.h>
#include <hkutilities2/visualdebugger/display/hkDisplayConvex.h>
#include <hkutilities2/visualdebugger/viewer/hkShapeDisplayBuilder.h>

/* ---------- code */

void c_collision_geometry_shape::getAabb(hkTransform const &local_to_world, hkReal tolerance, hkAabb &out) const
{
	hkAabbUtil::calcAabb(local_to_world, m_half_extent, m_center, tolerance, out);
}
