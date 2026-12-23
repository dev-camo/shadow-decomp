/* RenderWare images and rasters: setting one from the other, and finding the raster format that
 * suits an image, with the device's standard functions. */
#include "rw/rwcore.h"

RwImage *RwImageSetFromRaster(RwImage *image, RwRaster *raster) {
    if (RwEngineInstance->stdFunc[rwSTANDARDIMAGEGETRASTER](image, raster, 0)) {
        if (raster->privateFlags & rwRASTERGAMMACORRECTED) {
            image->flags |= rwIMAGEGAMMACORRECTED;
        }
        return image;
    }
    return NULL;
}

RwRaster *RwRasterSetFromImage(RwRaster *raster, RwImage *image) {
    if (RwEngineInstance->stdFunc[rwSTANDARDRASTERSETIMAGE](raster, image, 0)) {
        if (image->flags & rwIMAGEGAMMACORRECTED) {
            raster->privateFlags |= rwRASTERGAMMACORRECTED;
        }
        return raster;
    }
    return NULL;
}

RwImage *RwImageFindRasterFormat(RwImage *image, RwInt32 rasterType, RwInt32 *width,
                                 RwInt32 *height, RwInt32 *depth, RwInt32 *format) {
    RwRaster raster;

    if (!RwEngineInstance->stdFunc[rwSTANDARDIMAGEFINDRASTERFORMAT](&raster, image, rasterType)) {
        return NULL;
    }
    /* cppcheck-suppress uninitvar ; _rwDlImageFindRasterFormat fills raster before it returns
     * TRUE */
    *format = (raster.cFormat << 8) | raster.cType;
    *width = raster.width;
    *height = raster.height;
    *depth = raster.depth;
    return image;
}
