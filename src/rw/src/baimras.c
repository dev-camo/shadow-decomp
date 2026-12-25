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

RwImage *RwImageFindRasterFormat(RwImage *ipImage, RwInt32 nRasterType, RwInt32 *npWidth,
                                 RwInt32 *npHeight, RwInt32 *npDepth, RwInt32 *npFormat) {
    RwRaster rRaster;

    if (!RwEngineInstance->stdFunc[rwSTANDARDIMAGEFINDRASTERFORMAT](&rRaster, ipImage,
                                                                    nRasterType)) {
        return NULL;
    }
    /* cppcheck-suppress uninitvar ; _rwDlImageFindRasterFormat fills rRaster before it returns
     * TRUE */
    *npFormat = (rRaster.cFormat << 8) | rRaster.cType;
    *npWidth = rRaster.width;
    *npHeight = rRaster.height;
    *npDepth = rRaster.depth;
    return ipImage;
}
