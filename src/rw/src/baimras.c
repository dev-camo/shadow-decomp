/* RenderWare images and rasters: setting one from the other, and finding the raster format that
 * suits an image, with the device's standard functions. */
#include "rw/rwcore.h"

RwImage *fn_804899A8(RwImage *image, RwRaster *raster) {
    if (lbl_805F15B4->stdFunc[rwSTANDARDIMAGEGETRASTER](image, raster, 0)) {
        if (raster->privateFlags & rwRASTERGAMMACORRECTED) {
            image->flags |= rwIMAGEGAMMACORRECTED;
        }
        return image;
    }
    return NULL;
}

RwRaster *fn_80489A1C(RwRaster *raster, RwImage *image) {
    if (lbl_805F15B4->stdFunc[rwSTANDARDRASTERSETIMAGE](raster, image, 0)) {
        if (image->flags & rwIMAGEGAMMACORRECTED) {
            raster->privateFlags |= rwRASTERGAMMACORRECTED;
        }
        return raster;
    }
    return NULL;
}

RwImage *fn_80489A90(RwImage *image, RwInt32 rasterType, RwInt32 *width, RwInt32 *height,
                     RwInt32 *depth, RwInt32 *format) {
    RwRaster raster;

    if (!lbl_805F15B4->stdFunc[rwSTANDARDIMAGEFINDRASTERFORMAT](&raster, image, rasterType)) {
        return NULL;
    }
    /* cppcheck-suppress uninitvar ; fn_80493888 fills raster before it returns TRUE */
    *format = (raster.cFormat << 8) | raster.cType;
    *width = raster.width;
    *height = raster.height;
    *depth = raster.depth;
    return image;
}
