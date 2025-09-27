#ifndef FITSTILE_H
#define FITSTILE_H

#include <QString>
#include <cmath>

extern "C" {
    #include <wcslib/wcs.h>
    #include <wcslib/wcshdr.h>
}

// Simple TAN projection WCS (from your WcsAstrometricStacker.h)
struct SimpleTANWCS {
    double crval1, crval2;  // Reference RA, Dec (degrees)
    double crpix1, crpix2;  // Reference pixels (1-indexed)
    double cd11, cd12, cd21, cd22;  // CD matrix (degrees/pixel)
    bool valid;
    
    SimpleTANWCS() : crval1(0), crval2(0), crpix1(0), crpix2(0),
                     cd11(0), cd12(0), cd21(0), cd22(0), valid(false) {}
    
    bool pixelToWorld(double px, double py, double& ra, double& dec) const {
        if (!valid) return false;
        
        // Convert to 0-indexed
        double dx = px - crpix1;
        double dy = py - crpix2;
        
        // Apply CD matrix
        double dra = cd11 * dx + cd12 * dy;
        double ddec = cd21 * dx + cd22 * dy;
        
        // Simple tangent plane (good for small fields)
        ra = crval1 + dra / std::cos(crval2 * M_PI / 180.0);
        dec = crval2 + ddec;
        
        return true;
    }
    
    bool worldToPixel(double ra, double dec, double& px, double& py) const {
        if (!valid) return false;
        
        // Inverse tangent plane
        double dra = (ra - crval1) * std::cos(crval2 * M_PI / 180.0);
        double ddec = dec - crval2;
        
        // Inverse CD matrix (assuming no rotation for simplicity)
        double det = cd11 * cd22 - cd12 * cd21;
        if (std::abs(det) < 1e-10) return false;
        
        double dx = (cd22 * dra - cd12 * ddec) / det;
        double dy = (-cd21 * dra + cd11 * ddec) / det;
        
        px = crpix1 + dx;
        py = crpix2 + dy;
        
        return true;
    }
    
    double getPixelScale() const {
        return std::sqrt(cd11*cd11 + cd21*cd21) * 3600.0; // arcsec/pixel
    }
};

struct FitsTile {
    QString filename;
    double ra;      // Right Ascension (center)
    double dec;     // Declination (center)
    double width;   // Field width in degrees
    double height;  // Field height in degrees
    int pixelWidth;
    int pixelHeight;
    QString filter; // Filter name (e.g., F435W, F606W)
    
    // Dual WCS support
    struct wcsprm *wcs;        // Full WCSlib structure
    SimpleTANWCS simpleTAN;    // Simplified TAN-only WCS
    bool useSimpleTAN;         // Which one to use
    
    FitsTile() : ra(0), dec(0), width(0), height(0), 
                 pixelWidth(0), pixelHeight(0), wcs(nullptr), useSimpleTAN(false) {}
    
    ~FitsTile() {
        if (wcs) {
            wcsfree(wcs);
            free(wcs);
        }
    }
    
    // Copy constructor
    FitsTile(const FitsTile& other) : filename(other.filename), 
        ra(other.ra), dec(other.dec), width(other.width), height(other.height),
        pixelWidth(other.pixelWidth), pixelHeight(other.pixelHeight), 
        filter(other.filter), simpleTAN(other.simpleTAN), 
        useSimpleTAN(other.useSimpleTAN), wcs(nullptr) {
        if (other.wcs) {
            wcs = (struct wcsprm*)malloc(sizeof(struct wcsprm));
            wcs->flag = -1;
            wcscopy(1, other.wcs, wcs);
        }
    }
    
    // Assignment operator
    FitsTile& operator=(const FitsTile& other) {
        if (this != &other) {
            filename = other.filename;
            ra = other.ra;
            dec = other.dec;
            width = other.width;
            height = other.height;
            pixelWidth = other.pixelWidth;
            pixelHeight = other.pixelHeight;
            filter = other.filter;
            simpleTAN = other.simpleTAN;
            useSimpleTAN = other.useSimpleTAN;
            
            if (wcs) {
                wcsfree(wcs);
                free(wcs);
                wcs = nullptr;
            }
            if (other.wcs) {
                wcs = (struct wcsprm*)malloc(sizeof(struct wcsprm));
                wcs->flag = -1;
                wcscopy(1, other.wcs, wcs);
            }
        }
        return *this;
    }
    
    // Helper to get corners using appropriate WCS
    bool getCorners(double corners[8]) const {
        double pixcrd[8] = {1, 1,  
                           (double)pixelWidth, 1,  
                           (double)pixelWidth, (double)pixelHeight,  
                           1, (double)pixelHeight};
        
        if (useSimpleTAN && simpleTAN.valid) {
            for (int i = 0; i < 4; i++) {
                if (!simpleTAN.pixelToWorld(pixcrd[i*2], pixcrd[i*2+1], 
                                           corners[i*2], corners[i*2+1])) {
                    return false;
                }
            }
            return true;
        } else if (wcs) {
            double imgcrd[8], phi[4], theta[4];
            int stat[4];
            return (wcsp2s(wcs, 4, 2, pixcrd, imgcrd, phi, theta, corners, stat) == 0);
        }
        return false;
    }
};

#endif // FITSTILE_H
